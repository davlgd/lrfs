"""Checks that each tool stops with an error, and writes nothing, when it must.

Usage: refusals.py DIRECTORY REFERENCE
DIRECTORY holds the tools of the chain, REFERENCE is cc.c compiled by gcc.
"""
import os, subprocess, sys, tempfile

TOOLS, REFERENCE = sys.argv[1], sys.argv[2]
MB = 1 << 20
checks = 0


def run(tool, contents, output=None):
    """Returns the status, the messages, and the output file if there is one."""
    global checks
    checks += 1
    with tempfile.TemporaryDirectory() as tmp:
        paths = []
        for i, content in enumerate(contents):
            paths.append(f'{tmp}/{i}')
            if content is not None:  # None is a missing file
                open(paths[-1], 'wb').write(content)
        target = output or f'{tmp}/out'
        done = subprocess.run([tool, target] + paths, stderr=subprocess.PIPE, timeout=60)
        data = open(target, 'rb').read() if not output and os.path.exists(target) else None
        return done.returncode, done.stderr, data


def refused(tool, *contents, output=None):
    status, _, data = run(f'{TOOLS}/{tool}', contents, output)
    assert status > 0 and data is None, (tool, [c and c[:60] for c in contents], output, status)


def accepted(tool, expected, *contents):
    result = run(f'{TOOLS}/{tool}', contents)
    assert result == (0, b'', expected), (tool, [c[:60] for c in contents], result)


def cc(message, *contents, output=None):
    ours, reference = (run(tool, contents, output) for tool in (f'{TOOLS}/cc', REFERENCE))
    short = [c and c[:60] for c in contents]
    assert ours == reference, (short, ours[:2], reference[:2])
    if message is None:
        assert ours[0] == 0 and ours[2], (short, ours)
    else:
        assert ours[0] == 1 and ours[2] is None, (short, ours)
        assert ours[1].endswith(b': ' + message + b'\n'), (short, ours)


for tool, good in ('seed', b'41 42'), ('hex1', b'41 42'), ('asm', b'*4142'):
    accepted(tool, b'AB', good + b' # comment')
    refused(tool, good, output='/dev/full')
    refused(tool, good, output='/missing/out')
accepted('seed', b'AB', b'4 1,z4 2 4')  # what it ignores
assert run(f'{TOOLS}/seed', [None])[0] > 0

for text in (b'zz', b'4', b'4 1', b'41 4', b':a :a', b':a 41 :b :a', b'%b', b'41\0', b'41 \0 42',
             b'# \0\n42', b'#' * (MB // 4)):
    refused('hex1', text)
refused('hex1', None)
accepted('hex1', b'A', b'41 #' + b'#' * (MB // 4 - 6))

for text in (b'zz', b'*4', b'*4g', b'=a', b'=a 9', b'=a ZZ', b'=a 90 =a 90', b':a :a', b'%b', b'$', b'$-', b'$5x',
             b'$4294967296', b'$99999999999999999999', b'$-2147483649', b'.256', b'.-129', b'"abc', b'"a\nb"',
             b'*41\0', b'*41 \0 *42', b'# \0\n*42', b'', b'#' * (4 * MB),
             b'=a ' + b'90' * 2000 + b' ' + b'a ' * 2200):
    refused('asm', text)
refused('asm')
refused('asm', None)
refused('asm', b'*41', None)
refused('asm', b'*41\0', b'*42')
refused('asm', b'*40 #' + b'#' * (4 * MB) + b'\n', b'*41')
accepted('asm', b'\xff\x80\xff\xff\xff\xff\0\0\0\x80ABA', b'.255 .-128 $4294967295 ', b'$-2147483648 "AB" \'A')
accepted('asm', b'A', b'*41 #' + b'#' * (4 * MB - 7))

start = b'long main(long argc, char **argv) { '
main = start + b'return 0; }\n'
cc(None, main)
cc(b'usage: cc OUTPUT INPUT')
cc(b'usage: cc OUTPUT INPUT', main, main)
cc(b'cannot read the input', None)
cc(b'cannot write the output', main, output='/dev/full')
cc(b'cannot write the output', main, output='/missing/out')
for bad in (b'\0', b'\0 @', b'\1', b'\2', b'\3', b'\x7f', b'\t', b'\r', b'\x80', b'\xc3\xa9', b'//\0', b'"\0"',
            b"'\0'"):
    for text in (start + b'7; return ' + bad + b'; }', main + bad, bad + main):
        status = run(f'{TOOLS}/cc', [text])
        assert status == run(REFERENCE, [text]) and status[0] == 1 and status[2] is None, (bad, status)
cc(b'unknown escape', b'long x; // \\\n long y;\n' + main)
cc(None, main + b'//' + b'/' * (MB - 4 - len(main)))
cc(b'too big', main + b'//' + b'/' * (MB - 3 - len(main)))
cc(None, b'long ' + b'a' * 900000 + b';' + main)
cc(None, start + b'"' + b'a' * 900000 + b'"; }')
cc(None, start + b'char a;' * 50000 + b'}')  # many symbols
cc(None, main + b''.join(b'long v%d;' % i for i in range(20000)))
cc(None, start + b'1;' * 500000 + b'}')
cc(None, b'char a; ' + start + b'a' + b'<a' * 520000 + b'; }')  # the most code for each character
cc(None, start + b'return ' + b'!' * 20000 + b'1; }')
cc(None, start + b'return ' + b'(' * 20000 + b'1' + b')' * 20000 + b'; }')
print(f'tools: {checks} runs, all mistakes refused')
