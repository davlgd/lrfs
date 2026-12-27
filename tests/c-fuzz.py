"""Random tests of 04-c/c.c, always the same ones for a given seed.

Usage: c-fuzz.py C REFERENCE LIBRARY-ARGUMENTS... -- SOURCE...
C is the compiler built by the chain, REFERENCE is c.c compiled by gcc.
1. Random programs, with all integer types, structs, bit-fields, functions and
   statements: the results must be those of gcc, line by line.
2. Damages the sources at random: C and REFERENCE must accept and refuse the same
   programs, with the same program and the same messages.
"""
import concurrent.futures, os, random, re, subprocess, sys, tempfile

at = sys.argv.index('--')
C, REFERENCE, LIBRARY, SOURCES = sys.argv[1], sys.argv[2], sys.argv[3:at], sys.argv[at + 1:]
PROGRAMS, DAMAGES = int(os.environ.get('PROGRAMS', 120)), int(os.environ.get('DAMAGES', 1500))
TYPES = ['char', 'signed char', 'unsigned char', 'short', 'unsigned short', 'int', 'unsigned int',
         'long', 'unsigned long', 'long long', 'unsigned long long']
SIZES = dict(zip(TYPES, (8, 8, 8, 16, 16, 32, 32, 64, 64, 64, 64)))
EDGES = [0, 1, 2, 3, 7, 127, 128, 255, 256, 32767, 32768, 65535, 65536, 2**31 - 1, 2**31, 2**32 - 1, 2**32, 2**63 - 1]


class Program:
    def __init__(self, rng):
        self.rng, self.lines, self.count, self.depth = rng, [], 0, 0
        self.variables = [(f'v{i}', t) for i, t in enumerate(TYPES)]
        self.functions = [(f'f{i}', rng.choice(TYPES), [rng.choice(TYPES) for _ in range(rng.randrange(1, 5))])
                          for i in range(4)]
        self.structs = [self.struct(i) for i in range(4)]
        self.locals = []

    def struct(self, index):
        rng, members, text = self.rng, [], ''
        union = rng.random() < 0.25
        for i in range(rng.randrange(1, 9)):
            t = rng.choice(TYPES + ['double', 'float', 'long double', 'struct small'])
            if t in SIZES and rng.random() < 0.6:
                width = rng.randrange(1, SIZES[t] + 1)
                text += f' {t} m{i} : {width};'
                members.append((f'm{i}', t, width))
            elif rng.random() < 0.2:
                text += f' {t} m{i}[{rng.randrange(1, 4)}];'
            else:
                text += f' {t} m{i};'
                if t in SIZES: members.append((f'm{i}', t, 0))
        return f'{"union" if union else "struct"} s{index} {{{text} char end; }}', members

    def number(self):
        rng = self.rng
        n = rng.choice(EDGES) if rng.random() < 0.6 else rng.getrandbits(rng.choice((3, 8, 16, 31, 40, 63)))
        text = rng.choice((str, hex))(n) + rng.choice(('', '', '', 'u', 'L', 'UL', 'LL'))
        return f'(-{text})' if rng.random() < 0.3 else text

    def leaf(self):
        rng = self.rng
        kind = rng.randrange(10)
        if kind < 3: return self.number()
        if kind < 5:
            s = rng.randrange(4)
            if self.structs[s][1]:
                name, t, width = rng.choice(self.structs[s][1])
                # gcc computes on more than 32 bits with the exact width of the member
                cast = f'({t})' if width > 32 else ''
                return cast + rng.choice((f'x{s}.{name}', f'(&x{s})->{name}'))
        if kind == 5: return f'array[{rng.choice(("1", "v0 & 3", "v6 % 4"))}]'
        if kind == 6: return f'*(pointer + {rng.randrange(4)})'
        return rng.choice(self.variables + self.locals)[0]

    def expression(self, depth):
        rng = self.rng
        if depth == 0 or rng.random() < 0.08: return self.leaf()
        def sub(): return f'({self.expression(depth - 1)})'
        kind = rng.randrange(18)
        if kind < 7: return f'{sub()} {rng.choice(("+", "-", "*", "&", "|", "^"))} {sub()}'
        if kind < 9: return f'{sub()} {rng.choice(("<", ">", "<=", ">=", "==", "!="))} {sub()}'
        if kind == 9: return f'{sub()} {rng.choice("/%")} (({sub()} & 0xffff) + 1)'
        if kind == 10: return f'{sub()} {rng.choice(("<<", ">>"))} ({sub()} & 31)'
        if kind == 11: return rng.choice('-~!') + sub()
        if kind == 12: return f'({rng.choice(TYPES)}){sub()}'
        if kind == 13: return f'{sub()} {rng.choice(("&&", "||"))} {sub()}'
        if kind == 14: return f'{sub()} ? {sub()} : {sub()}'
        if kind == 15:
            if self.depth: return sub()
            name, _, parameters = rng.choice(self.functions)
            return f'{name}({", ".join(sub() for _ in parameters)})'
        # through long: a real number too big for the type is not defined
        if kind == 16: return f'({rng.choice(TYPES)})(long)(({rng.choice(("double", "float", "long double"))})(short){sub()} / 4)'
        return f'({sub()}, {sub()})'

    def target(self):
        rng = self.rng
        # functions change nothing outside: calls can come in any order in an expression
        if self.depth: return rng.choice(self.locals)[0]
        if rng.random() < 0.35:
            s = rng.randrange(4)
            if self.structs[s][1]: return f'x{s}.{rng.choice(self.structs[s][1])[0]}'
        if rng.random() < 0.2: return f'array[{rng.randrange(4)}]'
        return rng.choice(self.variables + self.locals)[0]

    def statement(self, depth, indent):
        rng, pad = self.rng, '  ' * indent
        kind = rng.randrange(14)
        if depth == 0 or kind < 4: return f'{pad}{self.target()} = {self.expression(3)};\n'
        if kind < 7:
            op = rng.choice(('+', '-', '*', '&', '|', '^', '<<', '>>', '/', '%'))
            value = self.expression(2)
            if op in '/%': value = f'(({value}) & 0x7fff) + 1'
            # a shift by too much is not defined, and small types are at least int
            if op in ('<<', '>>'): value = f'({value}) & 31'
            return f'{pad}{self.target()} {op}= {value};\n'
        if kind < 9:
            t = self.target()
            change = rng.choice((f"{t}++", f"++{t}", f"{t}--", f"--{t}", f"{t} = {self.expression(2)}"))
            return pad + self.show(rng.choice(('', '', '(-1) < ')) + f'({change})')
        block = lambda: ''.join(self.statement(depth - 1, indent + 1) for _ in range(rng.randrange(1, 4)))
        if kind == 9: return f'{pad}if ({self.expression(3)}) {{\n{block()}{pad}}} else {{\n{block()}{pad}}}\n'
        if kind == 10:
            i = f'i{self.count}'; self.count += 1
            return f'{pad}{{ int {i}; for ({i} = 0; {i} < {rng.randrange(1, 6)}; {i}++) {{\n{block()}{pad}  if ({self.expression(1)}) continue;\n{block()}{pad}}} }}\n'
        if kind == 11:
            cases = rng.sample([0, 1, 2, 3, 5, 9, -1, -7, 200, 2**31 - 1], 4)
            text = ''.join(f'{pad}case {n}:\n{block()}' + rng.choice(('', f'{pad}  break;\n')) for n in cases)
            return f'{pad}switch ((int)({self.expression(2)}) % 10) {{\n{text}{pad}default:\n{block()}{pad}}}\n'
        if kind == 12 and not self.depth:
            s = rng.randrange(4)
            return f'{pad}{{ {self.structs[s][0].split(" {")[0]} old = x{s}, *p = &old; {self.target()} = {self.expression(1)}; x{s} = *p; }}\n'
        return f'{pad}{self.show(self.expression(4))}'

    def show(self, expression):
        self.count += 1
        if self.depth: return f'sum += {expression};\n'
        return f'show({self.count}, {expression});\n'

    def text(self):
        rng = self.rng
        out = '''int printf(const char *, ...);
static void show(int line, unsigned long v) { printf("%d %lx\\n", line, v); }
static void dump(int line, void *p, int n) { unsigned char *b = p; printf("%d:", line); while (n--) printf(" %x", *b++); printf("\\n"); }
static void clear(void *p, int n) { char *b = p; while (n--) *b++ = 0; }
struct small { char a; short b; };
'''
        out += ''.join(f'{t} {n} = {self.number()};\n' for n, t in self.variables)
        out += ''.join(f'{text};\n' for text, _ in self.structs)
        for i, (text, _) in enumerate(self.structs): out += f'{text.split(" {")[0]} x{i};\n'
        t = rng.choice(TYPES)
        out += f'{t} array[4] = {{ {self.number()}, {self.number()}, {self.number()} }}; {t} *pointer = array;\n'
        self.depth = 1
        for name, result, parameters in self.functions:
            self.locals = [(f'a{i}', t) for i, t in enumerate(parameters)]
            out += f'static {result} {name}({", ".join(f"{t} {n}" for n, t in self.locals)})\n{{\n  long sum = 0;\n'
            out += ''.join(self.statement(1, 1) for _ in range(3)) + f'  return ({self.expression(3)}) + sum;\n}}\n'
        self.depth, self.locals = 0, []
        out += 'int main(void)\n{\n'
        for i, t in enumerate(TYPES[:8]):
            out += f'  {t} w{i} = {self.number()};\n'
            self.locals.append((f'w{i}', t))
        out += ''.join(f'  clear(&x{i}, sizeof x{i}); show({i}, sizeof x{i} * 100 + sizeof(struct {{ char c; {s[0].split(" {")[0]} x; }}));\n'
                       for i, s in enumerate(self.structs))
        for i, (_, members) in enumerate(self.structs):
            for name, _, _ in members: out += f'  x{i}.{name} = {self.number()}; dump({i}, &x{i}, sizeof x{i});\n'
        out += ''.join(self.statement(3, 1) for _ in range(25))
        out += ''.join(f'  show(0, {n});\n' for n, _ in self.variables + self.locals)
        return out + '  return 0;\n}\n'


def run(command):
    done = subprocess.run(command, capture_output=True, timeout=60)
    return done.returncode, done.stdout, done.stderr


def test_program(case):
    seed, folder = case
    source, base = f'{folder}/p{seed}.c', f'{folder}/p{seed}'
    text = Program(random.Random(seed)).text()
    open(source, 'w').write(text)
    for compiler, output in (C, 'ours'), (REFERENCE, 'again'):
        done = run([compiler, '-o', f'{base}.{output}'] + LIBRARY + [source])
        if done[0]: return seed, done[2].decode()
    if open(f'{base}.ours', 'rb').read() != open(f'{base}.again', 'rb').read(): return seed, 'the two c differ'
    done = run(['gcc', '-w', '-O1', '-fwrapv', '-fno-strict-aliasing', '-o', f'{base}.theirs', source])
    if done[0]: return seed, 'gcc: ' + done[2].decode()
    ours, theirs = run([f'{base}.ours']), run([f'{base}.theirs'])
    for f in (source, *(f'{base}.{n}' for n in ('ours', 'again', 'theirs'))): os.remove(f)
    if ours == theirs: return None
    lines = zip(ours[1].splitlines(), theirs[1].splitlines())
    return seed, ours[0], theirs[0], next((pair for pair in lines if pair[0] != pair[1]), 'length')


WORDS = ('long char void enum if else while return break continue struct union int unsigned short double static '
         'extern typedef switch case default for do goto sizeof a x 0 1 2 7 0x10 1.5 "s" \'c\' ( ) [ ] { } ; , . -> = '
         '== != < > <= >= << >> + - * / % & && | || ^ ! ~ ? : ... # ## \n#define \n#if \n#endif \n#else ++ += \\').split(' ')


def damage(rng, text):
    parts = re.findall(rb'\w+|\s+|[^\w\s]', text)
    for _ in range(rng.choice((1, 1, 1, 2, 5))):
        at, kind = rng.randrange(len(parts)), rng.randrange(6)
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
    source, results = f'{folder}/d{index}.c', []
    open(source, 'wb').write(text)
    for compiler, name in (C, 'ours'), (REFERENCE, 'theirs'):
        output = f'{folder}/d{index}.{name}'
        done = run([compiler, '-o', output, '-D', 'FROM_COMMAND=3', '-D', 'COMMAND_TEXT=xy==12'] + LIBRARY + [source])
        data = open(output, 'rb').read() if os.path.exists(output) else None
        if data is not None: os.remove(output)
        assert (done[0] == 0) == (data is not None) and done[0] in (0, 1), (done, text[:300])
        results.append((done, data))
    return results[0][0][0], None if results[0] == results[1] else (text, results[0][0], results[1][0])


def main():
    rng = random.Random(1)
    first = int(os.environ.get('SEED', 1))
    with tempfile.TemporaryDirectory() as folder, concurrent.futures.ThreadPoolExecutor(2) as pool:
        bad = [r for r in pool.map(test_program, [(first + i, folder) for i in range(PROGRAMS)]) if r]
        print(f'{PROGRAMS} random programs: {len(bad)} differences with gcc')
        for b in bad[:5]: print('seed', *b)
        texts = [open(s, 'rb').read() for s in SOURCES]
        cases = [(i, damage(rng, rng.choice(texts)), folder) for i in range(DAMAGES)]
        results = list(pool.map(test_damage, cases))
    wrong = [r for _, r in results if r]
    accepted = sum(status == 0 for status, _ in results)
    print(f'{DAMAGES} damaged programs ({accepted} still valid): {len(wrong)} differences between the two c')
    for w in wrong[:3]: print(w)
    # when none is valid, only the refusals were compared
    sys.exit(bool(bad or wrong or DAMAGES and not accepted))


if __name__ == '__main__':
    if len(sys.argv) > 2 and os.environ.get('SHOW'): print(Program(random.Random(int(os.environ['SHOW']))).text())
    else: main()
