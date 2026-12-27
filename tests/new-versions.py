"""Lists the programs of the Dockerfile that have a newer version: python3 tests/new-versions.py

Prints nothing when there are none, else a title, an empty line, then a list in Markdown. Looks at
the directories where the archives come from, and stops with an error if it cannot read one. The
lines after "# FIXED" are left out. Also looks for official corrections, such as those of bash.
For Linux, only a new long-term series counts, such as 6.18: each one has a new version every week
or so, too often to follow.
"""
import functools, json, pathlib, re, sys, time, urllib.request

LINUX = "https://www.kernel.org/releases.json"


@functools.cache
def read(url):
    for wait in (5, 20, None):
        try:
            with urllib.request.urlopen(url, timeout=60) as page:
                return page.read().decode()
        except OSError as error:
            if wait is None:
                sys.exit(f"{url}: {error}")
            time.sleep(wait)


def numbers(version):
    return tuple(map(int, version.split(".")))


def rank(correction):
    return int(correction.rsplit("-", 1)[1])


def newest(name, directory, current):
    if name == "linux":
        found = [release["version"] for release in json.loads(read(LINUX))["releases"]
                 if release["moniker"] == "longterm"]
        found = [current if numbers(version)[:2] == numbers(current)[:2] else version
                 for version in found]
    else:                               # archives, or directories for GCC, without the trials
        found = re.findall(rf'href="{re.escape(name)}-([0-9]+(?:\.[0-9]+)+)(?:/|\.tar\.[a-z0-9]+)"',
                           read(directory))
    if not found:
        sys.exit(f"{directory}: no version of {name}")
    return max(found, key=numbers)


text = (pathlib.Path(__file__).resolve().parent.parent / "Dockerfile").read_text()
urls = re.findall(r"^ADD \S+ (\S+) \S+$", text.split("\n# FIXED", 1)[0], re.M)
if "\n# FIXED" not in text or not urls:
    sys.exit("Dockerfile: the versions are not there")
names, rows = [], []
for url in urls:
    directory, file = url.rsplit("/", 1)
    archive = re.fullmatch(r"(.+?)-([0-9.]+)\.tar\.[a-z0-9]+", file)
    if not archive:                     # a correction: with its program, below
        continue
    name, current = archive.groups()
    directory = directory.removesuffix(f"/{name}-{current}") + "/"
    # bash 5.3 with its first 20 corrections is bash 5.3.20.
    major, minor, included = (*numbers(current), 0)[:3]
    patches = f"{name}-{major}.{minor}-patches/"
    corrections = [other.rsplit("/", 1)[1] for other in urls if f"/{patches}" in other]
    last = max([included, *map(rank, corrections)])
    version = newest(name, directory, current)
    if name == "linux":
        directory = re.sub(r"/v[0-9]+\.x/$", f"/v{numbers(version)[0]}.x/", directory)
    if numbers(version) > (major, minor, last):
        names.append(f"{name} {version}")
        rows.append(f"- **{name} {version}** is available, instead of {current}: {directory}")
        continue
    if name == "linux" or f'href="{patches}"' not in read(directory):
        continue
    directory += patches
    found = set(re.findall(r'href="([a-z0-9]+-[0-9]+)"', read(directory)))
    if not found:
        sys.exit(f"{directory}: no correction")
    missing = sorted(file for file in found.difference(corrections) if rank(file) > included)
    if missing:
        names.append(f"{name} {current} with {missing[-1]}")
        rows.append(f"- **{', '.join(missing)}**: corrections of {name} {current}, {directory}")
if names:
    print("New versions: " + ", ".join(names), "", *rows, "",
          "The README tells how to change a version.", sep="\n")
