"""Random tests, always the same ones for a given seed.

Usage: fuzz.py CC REFERENCE SOURCE...
CC is the compiler of the chain, REFERENCE is cc.c compiled by gcc.
1. Damages the sources at random: both must accept and refuse the same programs,
   with the same output and the same messages.
2. Compiles random expressions: the results must be those of gcc. The casts are only
   for gcc, where small numbers and comparisons are int and not long: cc has none.
"""
import concurrent.futures, os, random, re, subprocess, sys, tempfile

CC, REFERENCE, SOURCES = sys.argv[1], sys.argv[2], sys.argv[3:]
WORDS = ('long char void enum if else while return break syscall main x a 0 1 2 7 '
         '0x10 010 "s" \'c\' \\ /* // -- ( ) [ ] { } ; , = == != < > <= >= << >> + - * / % & && | || ^ ! ~ #').split()


def compile_with(compiler, source, output):
    run = subprocess.run([compiler, output, source], capture_output=True, timeout=60)
    data = open(output, 'rb').read() if os.path.exists(output) else None
    return run.returncode, run.stderr, data


def damage(rng, text):
    parts = re.findall(rb'\w+|\s+|[^\w\s]', text)
    for _ in range(rng.choice((1, 1, 1, 2, 5))):
        at = rng.randrange(len(parts))
        kind = rng.randrange(6)
        if kind == 0: del parts[at]
        elif kind == 1: parts.insert(at, b' ' + rng.choice(WORDS).encode() + b' ')
        elif kind == 2: parts[at] = rng.choice(WORDS).encode()
        elif kind == 3: parts[at] = parts[rng.randrange(len(parts))]
        elif kind == 4: parts[at] = bytes([rng.randrange(256)])
        else: del parts[at:]
        if not parts: return b''
    return b''.join(parts)


def test_damage(case):
    index, text, folder = case
    source = f'{folder}/{index}.c'
    open(source, 'wb').write(text)
    ours = compile_with(CC, source, f'{folder}/{index}.ours')
    theirs = compile_with(REFERENCE, source, f'{folder}/{index}.theirs')
    return ours[0], None if ours == theirs else (text, ours[:2], theirs[:2])


def expression(rng, depth):
    if depth == 0 or rng.random() < 0.1:
        return '(long)' + rng.choice(('a', 'b', 'c', 'd', 'n[1]', 'n[b & 3]', 's[a & 3]', '*(n + 2)', str(rng.randrange(20)),
                           hex(rng.getrandbits(63)), str(rng.getrandbits(31))))
    def sub(): return '(long)(' + expression(rng, depth - 1) + ')'
    kind = rng.randrange(12)
    if kind == 0: return rng.choice('-!') + sub()
    if kind == 1: return f'{sub()} {rng.choice(("<<", ">>"))} ({sub()} & 63)'
    if kind == 2: return f'{sub()} {rng.choice("/%")} (({sub()} & 0xffff) + 1)'
    if kind == 3: return f'{sub()} {rng.choice(("&&", "||"))} {sub()}'
    if kind == 4: return f'low({sub()})'
    if kind == 5: return f'f({sub()}, {sub()})'
    if kind == 6: return ' '.join((expression(rng, 0), rng.choice('+-*'), expression(rng, 0),
                                   rng.choice(('+', '-', '*', '&', '|', '^', '<', '==')), expression(rng, 0)))
    return f'{sub()} {rng.choice(("+", "-", "*", "&", "|", "^", "<", ">", "<=", ">=", "==", "!="))} {sub()}'


def test_expressions(rng, folder, count):
    body = ''.join(f'  r[{i}] = {expression(rng, 4)};\n' for i in range(count))
    source = f'''#include <unistd.h>
long r[{count}]; long n[4]; char s[4];
long f(long x, long y) {{ return x - y * 3; }}
char low(long x) {{ return x; }}
long main(long argc, char **argv) {{
  long a = -3; long b = 0x123456789abcdef; long c = 17; char d = -100;
  n[0] = 1; n[1] = -5; n[2] = (long)1 << 62; n[3] = 99; s[0] = 200; s[1] = 3; s[3] = -1;
{body}  syscall(1, 1, r, {8 * count});
  return 0;
}}
'''
    open(f'{folder}/e.c', 'w').write(source)
    open(f'{folder}/plain.c', 'w').write(source.replace('(long)', ''))
    subprocess.run([CC, f'{folder}/ours', f'{folder}/plain.c'], check=True)
    subprocess.run(['gcc', '-w', '-O1', '-fwrapv', '-o', f'{folder}/theirs', f'{folder}/e.c'], check=True)
    ours, theirs = (subprocess.run([f'{folder}/{n}'], capture_output=True, check=True).stdout for n in ('ours', 'theirs'))
    lines = body.split('\n')
    bad = [lines[i] for i in range(count) if ours[8 * i:8 * i + 8] != theirs[8 * i:8 * i + 8]]
    assert len(ours) == len(theirs) == 8 * count and not bad, bad[:3]


def main():
    rng = random.Random(1)
    with tempfile.TemporaryDirectory() as folder:
        test_expressions(rng, folder, 1500)
        print('1500 random expressions: same results as gcc')
        texts = [open(s, 'rb').read() for s in SOURCES]
        cases = [(i, damage(rng, rng.choice(texts)), folder) for i in range(1200)]
        with concurrent.futures.ThreadPoolExecutor() as pool:
            results = list(pool.map(test_damage, cases))
    bad = [r for _, r in results if r]
    accepted = sum(status == 0 for status, _ in results)
    print(f'{len(cases)} damaged programs ({accepted} still valid): {len(bad)} differences')
    for text, ours, theirs in bad[:3]:
        print('ours', ours, 'reference', theirs)
        open('/tmp/bad.c', 'wb').write(text)
    sys.exit(bool(bad))


if __name__ == '__main__':
    main()
