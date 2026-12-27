"""Runs the commands of the Dockerfile without Docker, as root, in plain directories.

Usage: chroot.py DOCKERFILE SOURCES DIRECTORY STAGE...
Each stage is made in DIRECTORY/STAGE. The archives come from SOURCES, or are downloaded there,
and are always checked. The stage "sources" only gets those that the other ones need, or all of
them when it is alone. Only knows what our Dockerfile uses. The sandbox is poorer than Docker's:
/dev/null, and nothing else in /dev, no /proc, no /etc. With RICH=1, it has the parts of them that
could change the result, during the builds of steps 4 to 9.
"""
import fnmatch, hashlib, json, os, pathlib, shutil, subprocess, sys, time, urllib.request

dockerfile, sources, directory = map(pathlib.Path, sys.argv[1:4])
wanted = sys.argv[4:]
context = dockerfile.resolve().parent
sources, directory = sources.resolve(), directory.resolve()


def copy(source, target):
    """What COPY does: the content of a directory, or a file."""
    target.parent.mkdir(parents=True, exist_ok=True)
    if source.is_dir():
        subprocess.run(["cp", "-a", f"{source}/.", target / "."] if target.is_dir()
                       else ["cp", "-a", "-T", source, target], check=True)
    else:
        shutil.copy2(source, target)


def device(root, name, major, minor):
    file = root / "dev" / name
    file.parent.mkdir(exist_ok=True)
    if not file.exists():
        os.mknod(file, 0o20666, os.makedev(major, minor))
        os.chmod(file, 0o666)


def enrich(root):
    """What Docker has, and configure scripts may look at: devices, processor, network."""
    for name, major, minor in (("zero", 1, 5), ("full", 1, 7), ("random", 1, 8),
                               ("urandom", 1, 9), ("tty", 5, 0)):
        device(root, name, major, minor)
    for name in ("dev/fd/0", "dev/fd/1", "dev/fd/2", "dev/fd/3", "dev/stdin", "etc/hosts",
                 "etc/resolv.conf", "etc/hostname", "proc/version"):
        (root / name).parent.mkdir(parents=True, exist_ok=True)
        (root / name).write_text("127.0.0.1 localhost\n")
    (root / "proc/cpuinfo").write_text(
        "processor\t: 0\nvendor_id\t: GenuineIntel\ncpu family\t: 6\nmodel\t\t: 15\n")


def archive(url, checksum):
    file = sources / url.rsplit("/", 1)[1]
    if not file.exists():
        part = file.with_name(file.name + ".part")
        urllib.request.urlretrieve(url, part)
        part.rename(file)
    found = hashlib.sha256(file.read_bytes()).hexdigest()
    if found != checksum:
        sys.exit(f"{file}: sha256 is {found}, expected {checksum}")
    return file


def needed(lines):
    """What the wanted stages take from the stage "sources": all of it if there are none."""
    names, stage = [], None
    for words in map(str.split, lines):
        if words[:1] == ["FROM"]:
            stage = words[-1]
        elif words[:2] == ["COPY", "--from=sources"] and stage in wanted:
            names += words[2:-1]
    return names or ["*"]


root, active, cwd, cwds, known = None, False, None, {}, []
lines = dockerfile.read_text().splitlines()
archives = needed(lines)
for line in lines:
    words = line.split()
    if not words or line.startswith("#"):
        continue
    options = [word for word in words if word.startswith("--")]
    words = [word for word in words if not word.startswith("--")]
    if words[0] == "FROM":
        known.append(words[3])
        root, active = directory / words[3], words[3] in wanted
        cwd = cwds[words[3]] = cwds.get(words[1], pathlib.PurePosixPath("/"))
        if active:
            if words[1] == "scratch":
                root.mkdir(parents=True)
            else:
                subprocess.run(["cp", "-a", directory / words[1], root], check=True)
    elif not active:
        continue
    elif words[0] == "WORKDIR":
        cwd = cwds[root.name] = pathlib.PurePosixPath(words[1])
        (root / words[1][1:]).mkdir(parents=True, exist_ok=True)
    elif words[0] == "COPY":
        stage = [option[7:] for option in options if option.startswith("--from=")]
        base = directory / stage[0] if stage else context
        target = root / str(cwd / words[-1])[1:]
        if words[-1].endswith("/"):
            target.mkdir(parents=True, exist_ok=True)
        for source in words[1:-1]:
            source = source.lstrip("/")
            files = sorted(base.glob(source)) if "*" in source else [base / source]
            if not files:
                sys.exit(f"{source}: no such file")
            for file in files:
                copy(file, target)
    elif words[0] == "ADD":
        if any(fnmatch.fnmatch(words[2], name) for name in archives):
            copy(archive(words[1], options[0][len("--checksum=sha256:"):]), root / words[2][1:])
    elif words[0] == "RUN":
        command = json.loads(line[line.index("["):])
        device(root, "null", 1, 3)
        rich = "RICH" in os.environ and command[-1].endswith("/build")
        if rich:
            enrich(root)
        start = time.time()
        environment = {"PATH": "/usr/bin:/bin"}
        if "JOBS" in os.environ:
            environment["JOBS"] = os.environ["JOBS"]
        print("+", *command, flush=True)
        status = subprocess.run(command, env=environment, stdin=subprocess.DEVNULL,
                                preexec_fn=lambda: (os.chroot(root), os.chdir(cwd))).returncode
        if status:
            sys.exit(f"{command[0]}: status {status}")
        print(f"  {time.time() - start:.1f} s", flush=True)
        if rich:
            shutil.rmtree(root / "proc")
            for name in ("etc/hosts", "etc/resolv.conf", "etc/hostname"):
                (root / name).unlink()
    else:
        sys.exit(f"cannot do: {line}")

if set(wanted) - set(known):
    sys.exit(f"not in {dockerfile}: {' '.join(set(wanted) - set(known))}")
