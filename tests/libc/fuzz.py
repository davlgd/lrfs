"""Random tests of our tcc, always the same ones for a given seed.

Usage: fuzz.py TOOLS, where TOOLS is the /tools directory that 06-tools/build made. Each program
is compiled by tcc and by gcc, and must print the same thing. Half of them are also made of two
objects, one by each compiler, so that both must agree on how to call a function.

The programs are about values that change type: integers and reals of all kinds, constant or
not, in arguments, results, indexes, shifts, assignments, bit-fields and conditions. What the
C language leaves undefined is avoided. For this, each expression comes with the range of its
value: a real is only converted to a type that can hold it.

PROGRAMS and SEED choose how many programs, and the first one. SHOW=N prints program N.
"""
import concurrent.futures, os, random, subprocess, sys, tempfile

INTEGERS = {'char': (8, 1), 'signed char': (8, 1), 'unsigned char': (8, 0), 'short': (16, 1),
            'unsigned short': (16, 0), '_Bool': (1, 0), 'int': (32, 1), 'unsigned': (32, 0),
            'long': (64, 1), 'unsigned long': (64, 0), 'long long': (64, 1), 'unsigned long long': (64, 0)}
REALS = ['float', 'double', 'long double']
RANKS = ['int', 'unsigned', 'long', 'unsigned long', 'long long', 'unsigned long long'] + REALS
RANGES = {t: (-(1 << n - 1), (1 << n - 1) - 1) if signed else (0, (1 << n) - 1) for t, (n, signed) in INTEGERS.items()}
EDGES = [0, 1, 2, 7, 127, 128, 255, 256, 32767, 32768, 65535, 65536, 2**31 - 1, 2**31, 2**32 - 1, 2**32, 2**53 + 1, 2**63 - 1]
LARGE = 1e25                            # reals stay below: a float can hold it

COMMON = '''int printf(const char *, ...);
extern unsigned long seen;
void show(int line, unsigned long value);
void show_real(int line, long double value);
unsigned long real(long double value);
long where(void);
unsigned long several(const char *kinds, ...);
'''
SUPPORT = '''#include <stdarg.h>
unsigned long seen;
void show(int line, unsigned long value) { printf("%d %lx %lx\\n", line, value, seen); }
unsigned long real(long double value)
{
  union { long double value; struct { unsigned long low; unsigned short high; } bits; } u;
  u.value = value;
  if (value == 0) return 0;     /* gcc gives -0 for 0.0 - integer */
  return u.bits.low * 3 + u.bits.high;
}
void show_real(int line, long double value) { show(line, real(value)); }
long where(void) { char here; return (long)&here; }
'''


def fits(t, low, high):
    """Whether a real in this range can become a t."""
    if t in REALS or t == '_Bool': return True
    margin = max(abs(low), abs(high)) * 1e-6 + 0.1
    return low > RANGES[t][0] - 1 + margin and high < RANGES[t][1] + 1 - margin


class E:
    """An expression: its text, its type, and the range of its value."""
    def __init__(self, text, type, low=None, high=None):
        self.text, self.type = text, type
        if low is None: low, high = RANGES[type]
        self.low, self.high = low, high

    def to(self, t):
        """The range once converted to t."""
        low, high = self.low, self.high
        if t in REALS: return float(low) - abs(low) * 1e-6, float(high) + abs(high) * 1e-6
        if t == '_Bool': return 0, 1
        if self.type in REALS: low, high = int(low) - 1, int(high) + 1
        return (low, high) if RANGES[t][0] <= low and high <= RANGES[t][1] else RANGES[t]


def promoted(t):
    return 'int' if t in INTEGERS and INTEGERS[t][0] < 32 else t


def usual(a, b):
    """The type in which a and b are computed."""
    a, b = sorted((promoted(a), promoted(b)), key=RANKS.index)
    return 'unsigned long long' if (a, b) == ('unsigned long', 'long long') else b


class Program:
    def __init__(self, seed):
        self.rng = rng = random.Random(seed)
        self.mixed = seed % 2 == 0      # half by gcc, half by tcc
        self.count, self.inside, self.constant, self.temporaries = 0, False, False, []
        self.integers = [(f'i{i}', t) for i, t in enumerate(INTEGERS)]
        self.reals = [(f'r{i}', t, 10.0 ** rng.choice((0, 1, 2, 4, 9, 18))) for i, t in enumerate(REALS * 2)]
        self.structs = [self.struct(i) for i in range(5)]
        self.parameters = []
        self.functions = []
        self.bodies = [self.function(i) for i in range(9)]

    # ---- Types and functions ----
    def struct(self, index):
        """Members as (name, type, width of a bit-field or 0)."""
        rng = self.rng
        kinds = rng.choice((list(INTEGERS), REALS[:2], list(INTEGERS) + REALS))
        while True:
            members, text, size = [], '', 0
            for i in range(rng.choice((1, 1, 2, 2, 3, 4, 6, 9))):
                t = rng.choice(kinds)
                width = rng.randrange(1, INTEGERS[t][0] + 1) if t in INTEGERS and rng.random() < 0.4 else 0
                text += f' {t} m{i}{f" : {width}" if width else ""};'
                size += width / 8 or (16 if t == 'long double' else 4 if t == 'float' else INTEGERS.get(t, (64,))[0] / 8)
                members.append((f'm{i}', t, width))
            # tcc and gcc do not pass a small structure with integers and reals in the same way
            if not self.mixed or size > 16 or len({m[1] in REALS for m in members}) == 1 and text.count('long double') < 2:
                break
        return f'struct s{index} {{{text} }}', members

    def function(self, index):
        """The text of a function, added to the ones that expressions can call."""
        rng, name = self.rng, f'f{index}'
        types = [t for t in INTEGERS] + REALS * 3
        parameters = []
        for i in range(rng.choice((0, 1, 2, 3, 5, 7, 8, 10, 14))):
            t = rng.choice(types) if rng.random() < 0.85 else f'struct s{rng.randrange(5)}'
            parameters.append((f'p{i}', t))
        old = rng.random() < 0.2 and parameters
        result = rng.choice(types) if rng.random() < 0.8 else f'struct s{rng.randrange(5)}'
        self.inside, self.parameters, self.temporaries = True, parameters, []
        body = f'  seen += {self.checksum(parameters)};\n'
        if result.startswith('struct'):
            m, t, width = rng.choice(self.structs[int(result[-1])][1])
            value = self.convertible(t, 2, width)
            low, high = 0, 0
            body = f'  {result} r = {self.structure(result)};\n  r.{m} = {value.text};\n' + body + '  return r;\n'
        else:
            value = self.convertible(result, 3)
            low, high = value.to(result)
            body += f'  return {value.text};\n'
        body = self.declarations() + body
        self.inside, self.parameters = False, []
        declared = ', '.join(f'{t} {n}' for n, t in parameters) or 'void'
        if old:
            head = f'{result} {name}({", ".join(n for n, _ in parameters)}) {" ".join(f"{t} {n};" for n, t in parameters)}'
            prototype = f'{result} {name}();'
        else:
            head, prototype = f'{result} {name}({declared})', f'{result} {name}({declared});'
        self.functions.append((name, result, [t for _, t in parameters], old, low, high, prototype))
        return f'{head}\n{{\n{body}}}\n'

    def checksum(self, values):
        """Of variables, or of members when they are structures."""
        terms, factor = ['1'], 3
        for name, t in values:
            for path, kind in ([(name, t)] if t[:6] != 'struct' else
                               [(f'{name}.{m}', k) for m, k, _ in self.structs[int(t[-1])][1]]):
                terms.append(f'real({path}) * {factor}UL' if kind in REALS else f'(unsigned long){path} * {factor}UL')
                factor = factor * 5 % 1000003
        return ' + '.join(terms)

    # ---- Expressions ----
    def temporary(self, t, value):
        name = f't{self.count}'
        self.count += 1
        self.temporaries.append(f'{t} {name} = {value};')
        return name

    def declarations(self):
        text = ''.join(f' {t}' for t in self.temporaries)
        self.temporaries = []
        return text and f' {text}\n'

    def number(self):
        rng = self.rng
        n = rng.choice(EDGES) if rng.random() < 0.5 else rng.getrandbits(rng.choice((3, 8, 16, 31, 40, 63)))
        suffix = rng.choice(('', '', '', 'U', 'L', 'UL', 'LL'))
        types = {'': ('int', 'long'), 'U': ('unsigned', 'unsigned long'), 'L': ('long',), 'UL': ('unsigned long',), 'LL': ('long long',)}[suffix]
        t = next(t for t in types if n <= RANGES[t][1])
        if rng.random() < 0.3:
            low = RANGES[t][1] + 1 - n if not INTEGERS[t][1] and n else -n
            return E(f'(-{n}{suffix})', t, low, low)
        return E(f'{n}{suffix}', t, n, n)

    def real_number(self):
        rng = self.rng
        value = rng.randrange(0, 1 << rng.choice((3, 8, 20))) / rng.choice((1, 2, 8))
        if rng.random() < 0.1: value = float(rng.getrandbits(20) << 40)
        suffix = rng.choice(('f', '', 'L'))
        sign = rng.choice((1, 1, -1))
        return E(f'({"-" if sign < 0 else ""}{value!r}{suffix})', REALS[('f', '', 'L').index(suffix)], sign * value, sign * value)

    def leaf(self):
        rng = self.rng
        if self.constant or rng.random() < 0.2: return self.number()
        own = [p for p in self.parameters if p[1] in INTEGERS]
        if own and rng.random() < 0.6: return E(*rng.choice(own))
        kind = rng.randrange(7)
        if kind < 2:
            s = rng.randrange(5)
            members = [m for m in self.structs[s][1] if m[1] in INTEGERS]
            if members:
                name, t, width = rng.choice(members)
                path = rng.choice((f'x{s}.{name}', f'(&x{s})->{name}'))
                if not width or t == '_Bool': return E(path, t)
                # gcc keeps the exact width of a member that is not promoted to int
                if INTEGERS[t][0] == 64: return E(f'({t}){path}', t, *self.width_range(t, width))
                low, high = self.width_range(t, width)
                return E(path, 'int' if high < 2**31 else t, low, high)
        if kind == 2: return E(f'array[{self.index(8)}]', 'long')
        if kind == 3: return E(f'pointer[(long){self.index(8)} - 4]', 'long')
        if kind == 4: return E(f'bytes[{self.index(8)}]', 'signed char')
        return E(*rng.choice(self.integers))

    def width_range(self, t, width):
        return (-(1 << width - 1), (1 << width - 1) - 1) if INTEGERS[t][1] else (0, (1 << width) - 1)

    def index(self, count):
        """Below count, often after a conversion that drops what is above."""
        rng = self.rng
        low = f'({rng.choice(self.integers)[0]} & {count - 1})'
        t = rng.choice(['unsigned char', 'unsigned short', 'unsigned', 'int', 'short', 'signed char', 'char', 'long'])
        above = f'((long){rng.choice(self.integers)[0]} << {INTEGERS[t][0] % 64 or 63})'
        if rng.random() < 0.3: return low
        if t == 'long': return f'({rng.choice(("long", "unsigned long"))}){low}'
        return f'({t})({low} + {above})'

    def sub(self, depth): return self.integer(depth - 1) if self.rng.random() < 0.8 else self.real(depth - 1)

    def condition(self, depth):
        """Something compared, or not, with 0."""
        rng = self.rng
        kind = rng.randrange(9)
        if self.constant: kind = kind % 5
        if kind < 3:
            # tcc refuses a comparison of reals in the value of a static variable, with a message
            a, b = (self.integer(depth - 1) if self.constant else self.sub(depth) for _ in 'ab')
            return E(f'({a.text} {rng.choice(("<", ">", "<=", ">=", "==", "!="))} {b.text})', 'int', 0, 1)
        if kind == 3: return E(f'(!{self.sub(depth).text})', 'int', 0, 1)
        if kind == 4: return self.integer(depth - 1)
        if kind < 7:
            return E(f'({self.condition(depth - 1).text} {rng.choice(("&&", "||"))} {self.condition(depth - 1).text})', 'int', 0, 1)
        if kind == 7:
            name = rng.choice(('nan0', 'nan1', 'nan2'))
            if rng.random() < 0.3: return E(rng.choice((f'(!{name})', f'({name} && {self.leaf().text})', f'({name} ? 1 : 0)')), 'int', 0, 1)
            return E(f'({name} {rng.choice(("<", ">", "<=", ">=", "==", "!="))} {self.sub(depth).text})', 'int', 0, 1)
        return E(rng.choice((f'(&array[{self.index(8)}] {rng.choice(("<", "==", "!=", ">="))} pointer)', '(!pointer)',
                             f'(pointer && {self.leaf().text})', f'(pointer - {self.index(4)} != array)')), 'int', 0, 1)

    def integer(self, depth):
        rng = self.rng
        if depth <= 0 or rng.random() < 0.05: return self.leaf()
        kind = rng.randrange(24)
        if self.constant and kind >= 16: kind -= 10
        if kind < 5:
            op, a, b = rng.choice('+-*&|^'), self.integer(depth - 1), self.integer(depth - 1)
            t = usual(a.type, b.type)
            (a0, a1), (b0, b1) = a.to(t), b.to(t)
            low, high = RANGES[t]
            if op == '+': low, high = a0 + b0, a1 + b1
            elif op == '-': low, high = a0 - b1, a1 - b0
            elif op == '*': low, high = (f(x * y for x in (a0, a1) for y in (b0, b1)) for f in (min, max))
            elif op == '&' and a0 >= 0 and b0 >= 0: low, high = 0, min(a1, b1)
            if low < RANGES[t][0] or high > RANGES[t][1]: low, high = RANGES[t]
            return E(f'({a.text} {op} {b.text})', t, low, high)
        if kind < 8: return self.condition(depth)
        if kind == 8:
            a, b = self.integer(depth - 1), self.integer(depth - 1)
            return E(f'({a.text} {rng.choice("/%")} (({b.text} & {rng.choice((15, 255, 65535))}) + 1))', usual(a.type, usual(b.type, 'int')))
        if kind == 9:
            a, b = self.integer(depth - 1), self.integer(depth - 1)
            t = promoted(a.type)
            bits = INTEGERS[t][0]
            if self.constant or rng.random() < 0.7: b = f'({b.text} & {bits - 1})'
            else: b = self.index(bits)
            return E(f'({a.text} {rng.choice(("<<", ">>"))} {b})', t)
        if kind == 10:
            a = self.integer(depth - 1)
            return E(f'({rng.choice("-~+")}{a.text})', promoted(a.type))
        if kind < 13:
            a, t = self.integer(depth - 1), rng.choice(list(INTEGERS))
            return E(f'({t}){a.text}', t, *a.to(t))
        if kind < 15: return self.cast(self.real(depth - 1), depth)
        if kind == 15:
            c, a, b = self.condition(depth - 1), self.integer(depth - 1), self.integer(depth - 1)
            t = usual(a.type, b.type)
            (a0, a1), (b0, b1) = a.to(t), b.to(t)
            return E(f'({c.text} ? {a.text} : {b.text})', t, min(a0, b0), max(a1, b1))
        if kind == 16:
            a = self.integer(depth - 1)
            return E(f'({self.sub(depth).text}, {a.text})', a.type, a.low, a.high)
        if kind < 19:
            call = self.call(list(INTEGERS), depth)
            return call or self.leaf()
        if kind == 19:                  # the value of an assignment has the type of its left side
            t = rng.choice(list(INTEGERS))
            value = self.convertible(t, depth - 1)
            return E(f'({self.temporary(t, 1)} = {value.text})', t, *value.to(t))
        if kind == 20: return self.modified(rng.choice(list(INTEGERS)), depth - 1)
        if kind == 21:
            t = rng.choice(list(INTEGERS))
            name = self.temporary(t, self.number().text)
            if t == '_Bool': return E(rng.choice((f'(++{name})', f'({name}++)')), t)
            return E(rng.choice((f'(++{name})', f'({name}++)', f'(--{name})', f'({name}--)')), t)
        if kind == 22:                  # a member of a copy
            s = rng.randrange(5)
            members = [m for m in self.structs[s][1] if m[1] in INTEGERS]
            if not members: return self.leaf()
            name, t, width = rng.choice(members)
            path = f'{self.temporary(f"struct s{s}", f"x{s}")}.{name}'
            value = self.convertible(t, depth - 1, width)
            text = f'({path} {rng.choice(("=", "=", "+=", "-=", "^="))} {value.text})' if value.type in INTEGERS else f'({path} = {value.text})'
            if rng.random() < 0.2 and t != '_Bool': text = rng.choice((f'(++{path})', f'({path}--)'))
            return E(f'({t}){text}', t)
        return E(f'((int)sizeof(+{self.sub(depth).text}))', 'int', 0, 100)

    def modified(self, t, depth):
        """A variable of type t, changed by an operator; the types of the two sides differ."""
        rng = self.rng
        start = self.number()
        name = self.temporary(t, start.text)
        kind = rng.randrange(4)
        if kind == 0: return E(f'({name} {rng.choice(("<<=", ">>="))} ({self.integer(depth).text} & {INTEGERS[promoted(t)][0] - 1}))', t)
        if kind == 1: return E(f'({name} {rng.choice(("/=", "%="))} (({self.integer(depth).text} & 255) + 1))', t)
        value = self.sub(depth + 1)
        if value.type in INTEGERS: return E(f'({name} {rng.choice(("+=", "-=", "*=", "&=", "|=", "^="))} {value.text})', t)
        low, high = start.to(t)
        if fits(t, low + value.low, high + value.high): return E(f'({name} += {value.text})', t)
        if fits(t, low - value.high, high - value.low): return E(f'({name} -= {value.text})', t)
        if fits(t, *sorted((low * 0.5, high * 0.5))): return E(f'({name} *= {rng.choice(("0.5", "0.5f", "0.5L"))})', t)
        return E(f'({name} = {self.integer(depth).text})', t)

    def cast(self, value, depth):
        types = [t for t in INTEGERS if fits(t, value.low, value.high)]
        if not types: return self.integer(depth - 1)
        t = self.rng.choice(types)
        return E(f'({t}){value.text}', t, *value.to(t))

    def real(self, depth):
        rng = self.rng
        if depth <= 0 or rng.random() < 0.1:
            own = [p for p in self.parameters if p[1] in REALS]
            if self.constant or rng.random() < 0.3: return self.real_number()
            if own and rng.random() < 0.6:
                name, t = rng.choice(own)
                # arguments can be anything
                return E(f'({name} > -1000 && {name} < 1000 ? {name} : 5)', t, -1000, 1000)
            name, t, limit = rng.choice(self.reals)
            return E(name, t, -limit, limit)
        kind = rng.randrange(14)
        if self.constant: kind = kind % 10
        if kind < 4:
            op, a, b = rng.choice('+-*'), self.real(depth - 1), self.sub(depth)
            t = usual(a.type, b.type)
            (a0, a1), (b0, b1) = a.to(t), b.to(t)
            if op == '+': low, high = a0 + b0, a1 + b1
            elif op == '-': low, high = a0 - b1, a1 - b0
            else: low, high = (f(x * y for x in (a0, a1) for y in (b0, b1)) for f in (min, max))
            if max(-low, high) > LARGE: return a
            return E(f'({a.text} {op} {b.text})', t, low, high)
        if kind < 7:
            a, t = self.integer(depth - 1), rng.choice(REALS)
            return E(f'({t}){a.text}', t, *a.to(t))
        if kind == 7:
            a, t = self.real(depth - 1), rng.choice(REALS)
            return E(f'({t}){a.text}', t, *a.to(t))
        if kind == 8:
            c, a, b = self.condition(depth - 1), self.real(depth - 1), self.sub(depth)
            if rng.random() < 0.5: a, b = b, a
            t = usual(a.type, b.type)
            (a0, a1), (b0, b1) = a.to(t), b.to(t)
            return E(f'({c.text} ? {a.text} : {b.text})', t, min(a0, b0), max(a1, b1))
        if kind == 9:
            a, n = self.real(depth - 1), rng.choice((2, 4, 8, 256))
            return E(f'({a.text} / {n}{rng.choice(("", ".0", ".0f", ".0L"))})' if rng.random() < 0.5 else f'(-{a.text})',
                     a.type, min(a.low, -a.high), max(a.high, -a.low)) if a.type == 'long double' else E(f'(-{a.text})', a.type, -a.high, -a.low)
        if kind < 12: return self.call(REALS, depth) or self.real(depth - 1)
        if kind == 12:
            t = rng.choice(REALS)
            value = self.sub(depth)
            return E(f'({self.temporary(t, 1)} = {value.text})', t, *value.to(t))
        t, value = rng.choice(REALS), self.sub(depth)
        low, high = value.to('long double')
        if max(-low, high) > LARGE: return self.real(depth - 1)
        return E(f'({self.temporary(t, "3.5")} {rng.choice(("+=", "-="))} {value.text})', t, low - high - 9 if low > 0 else low - abs(high) - 9, abs(low) + abs(high) + 9)

    def convertible(self, t, depth, width=0):
        """Any value that can become a t, or a bit-field of this width."""
        value = self.sub(depth + 1) if t in INTEGERS or self.rng.random() < 0.4 else self.real(depth)
        low, high = self.width_range(t, width) if width else (value.low, value.high)
        if value.type in REALS and not (fits(t, value.low, value.high) and low <= value.low and value.high <= high):
            return self.integer(depth)
        return value

    def structure(self, t, depth=0):
        """The text of a value of this type."""
        rng, s = self.rng, t[-1]
        own = [n for n, kind in self.parameters if kind == t]
        if own and rng.random() < 0.6: return rng.choice(own)
        if depth > 0:
            kind = rng.randrange(5)
            if kind == 0: return f'({self.condition(depth - 1).text} ? x{s} : y{s})'
            if kind == 1: return f'({self.temporary(t, f"x{s}")} = y{s})'
            if kind == 2:
                call = self.call([t], depth)
                if call: return call.text
        return rng.choice((f'x{s}', f'y{s}', f'(*(&x{s}))'))

    def call(self, results, depth):
        rng = self.rng
        if rng.random() < 0.15 and 'unsigned long' in results: return self.several(depth)
        choice = [f for f in self.functions if f[1] in results]
        if not choice or self.count > 4000: return None
        name, result, parameters, old, low, high, _ = rng.choice(choice)
        arguments = []
        for t in parameters:
            if t.startswith('struct'): arguments.append(self.structure(t, depth - 1))
            else:
                value = self.convertible(t, min(depth - 1, 2))
                arguments.append(f'({t}){value.text}' if old else value.text)
        name = rng.choice((name, name, name, f'(*{name})', f'(&{name})'))
        text = f'{name}({", ".join(arguments)})'
        if result.startswith('struct'): return E(text, 'int')
        if self.inside or rng.random() < 0.9: return E(text, result, low, high)
        return E(f'({text})', result, low, high)

    def several(self, depth):
        rng, kinds, arguments = self.rng, '', []
        for _ in range(rng.choice((1, 2, 4, 7, 8, 11))):
            if rng.random() < 0.15:
                s = rng.randrange(5)
                if sum(16 if m[1] == 'long double' else 8 for m in self.structs[s][1] if not m[2]) > 32:
                    kinds += str(s)
                    arguments.append(self.structure(f'struct s{s}', depth - 1))
                    continue
            value = self.sub(min(depth, 3))
            kinds += {'int': 'i', 'unsigned': 'u', 'long': 'l', 'unsigned long': 'l', 'long long': 'l', 'unsigned long long': 'l',
                      'float': 'd', 'double': 'd', 'long double': 'L'}[promoted(value.type)]
            arguments.append(value.text)
        return E(f'several("{kinds}", {", ".join(arguments)})', 'unsigned long')

    # ---- Statements ----
    def show(self, value):
        self.count += 1
        return f'{"show_real" if value.type in REALS else "show"}({self.count}, {value.text});'

    def assignment(self):
        rng = self.rng
        if rng.random() < 0.25:
            name, t, limit = rng.choice(self.reals)
            for _ in range(5):
                value = self.sub(3)
                low, high = value.to(t)
                if max(-low, high) <= limit: return f'{name} = {value.text}; {self.show(E(name, t))}' if t in INTEGERS else f'{name} = {value.text}; {self.show(E(name, t, 0, 0))}'
            return f'{name} {rng.choice(("*= -0.5", "/= 2", "/= -4.0L", "*= 1.0f"))}; {self.show(E(name, t, 0, 0))}'
        t, width = None, 0
        if rng.random() < 0.5:
            s = rng.randrange(5)
            members = [m for m in self.structs[s][1] if m[1] in INTEGERS]
            if members:
                name, t, width = rng.choice(members)
                name = rng.choice((f'x{s}.{name}', f'(&x{s})->{name}'))
        if not t: name, t = rng.choice(self.integers + [(f'array[{self.index(8)}]', 'long'), (f'bytes[{self.index(8)}]', 'signed char')])
        # nothing on the right may change what the index on the left reads: it cannot
        kind = rng.randrange(5)
        if kind == 0 and t != '_Bool': return f'{name}{rng.choice(("++", "--"))}; {self.show(E(name, t))}'
        if kind == 1: return f'{name} {rng.choice(("+=", "-=", "*=", "&=", "|=", "^="))} {self.integer(2).text}; {self.show(E(name, t))}'
        if kind == 2 and '.' not in name and '>' not in name:
            return f'{name} {rng.choice(("<<=", ">>="))} ({self.integer(2).text} & 7); {self.show(E(name, t))}'
        return f'{name} = {self.convertible(t, 3, width).text}; {self.show(E(name, t))}'

    def constants(self):
        """The same constant for a static variable, a local one, and as an argument."""
        rng = self.rng
        self.constant = True
        t = rng.choice(list(INTEGERS) + REALS)
        value = self.convertible(t, 3)
        size = self.integer(2).text
        self.constant = False
        real = t in REALS
        return (f'static {t} fixed = {value.text}; {t} local = {value.text}; char room[({size} & 15) + 1]; '
                f'{self.show(E("fixed", t, 0, 0))} {self.show(E("local", t, 0, 0))} {self.show(E(f"({t}){value.text}", t, 0, 0))} '
                f'{self.show(E("sizeof room", "int"))}')

    def statement(self):
        rng = self.rng
        kind = rng.randrange(20)
        if kind < 4: text = self.assignment()
        elif kind < 8: text = self.show(self.integer(4))
        elif kind < 11: text = self.show(self.real(4))
        elif kind == 11: text = self.constants()
        elif kind == 12: text = f'if ({self.condition(3).text}) {self.show(self.integer(2))} else {self.show(self.real(2))}'
        elif kind == 13:
            t = rng.choice([t for t in INTEGERS if t != '_Bool'])
            cases = ' '.join(f'case {n}: {self.show(self.integer(1))}{rng.choice(("", " break;"))}' for n in rng.sample(range(8), 4))
            text = f'switch (({t}){self.integer(3).text} & 7) {{ {cases} default: {self.show(self.integer(1))} }}'
        elif kind == 14:
            text = f'int turn; for (turn = 0; turn < 3 && {self.condition(2).text}; turn++) {self.show(self.integer(3))}'
        elif kind == 15:
            s = rng.randrange(5)
            name = self.temporary(f'struct s{s}', self.structure(f'struct s{s}', 3))
            text = self.show(E(self.checksum([(name, f'struct s{s}')]), 'unsigned long'))
        elif kind == 16:
            s = rng.randrange(5)
            text = f'x{s} = {self.structure(f"struct s{s}", 3)}; {self.show(E(self.checksum([(f"x{s}", f"struct s{s}")]), "unsigned long"))}'
        else:
            call = self.call(rng.choice((list(INTEGERS), REALS)), 4)
            text = self.show(call) if call else ';'
        return f'  {{{self.declarations().rstrip()} {text} }}\n'

    def text(self):
        rng = self.rng
        self.inside = False
        out = COMMON + ''.join(f'{text};\n' for text, _ in self.structs)
        out += ''.join(f'extern struct s{i} x{i}, y{i};\n' for i in range(5))
        out += ''.join(f'extern {t} {n};\n' for n, t in self.integers) + ''.join(f'extern {t} {n};\n' for n, t, _ in self.reals)
        out += 'extern long array[8], *pointer;\nextern signed char bytes[8];\nextern float nan0;\nextern double nan1;\nextern long double nan2;\n'
        out += ''.join(f[6] + '\n' for f in self.functions)
        out += '#if PART != 2\n' + SUPPORT
        out += 'unsigned long several(const char *kinds, ...)\n{\n  unsigned long sum = 0, factor = 3;\n  va_list list;\n  va_start(list, kinds);\n'
        out += '  for (; *kinds; kinds++, factor *= 5) switch (*kinds) {\n    case \'i\': sum += va_arg(list, int) * factor; break;\n'
        out += '    case \'u\': sum += va_arg(list, unsigned) * factor; break;\n    case \'l\': sum += va_arg(list, long) * factor; break;\n'
        out += '    case \'d\': sum += real(va_arg(list, double)) * factor; break;\n    case \'L\': sum += real(va_arg(list, long double)) * factor; break;\n'
        for i in range(5): out += f"    case '{i}': {{ struct s{i} s = va_arg(list, struct s{i}); sum += ({self.checksum([('s', f'struct s{i}')])}) * factor; break; }}\n"
        out += '  }\n  va_end(list);\n  seen += sum;\n  return sum;\n}\n'
        out += ''.join(self.bodies)
        out += '#endif\n#if PART != 1\n'
        for n, t in self.integers: out += f'{t} {n} = {self.number().text};\n'
        for n, t, limit in self.reals: out += f'{t} {n} = {rng.choice((0, 0.5, -0.25, 0.75, -1)) * limit!r};\n'
        for i in range(5): out += f'struct s{i} x{i}, y{i};\n'
        out += f'long array[8] = {{ {", ".join(self.number().text for _ in range(8))} }}, *pointer = array + 4;\n'
        out += f'signed char bytes[8] = {{ {", ".join(self.number().text for _ in range(8))} }};\nfloat nan0;\ndouble nan1;\nlong double nan2;\n'
        lines = []
        for i, (_, members) in enumerate(self.structs):
            for x in 'xy':
                lines += [f'  {x}{i}.{m} = {self.real_number().text if t in REALS else self.number().text};\n' for m, t, _ in members]
        # four functions: a wrong place of the stack in one of them does not hide the others
        for i in range(4):
            out += f'static void test{i}(void)\n{{\n  long guard = 12345, place = where();\n' + ''.join(self.statement() for _ in range(9))
            out += '  if (guard != 12345) printf("damaged\\n");\n#ifndef __GNUC__\n  if (where() != place) printf("the stack has moved\\n");\n#endif\n}\n'
        out += 'int main(void)\n{\n  nan0 = nan1 = nan2 = (i0 - i0) / 0.0;\n' + ''.join(lines)
        out += '  test0(); test1(); test2(); test3();\n  printf("end\\n");\n  return 0;\n}\n#endif\n'
        return out


def run(command):
    done = subprocess.run(command, capture_output=True, timeout=60)
    return done.returncode, done.stdout, done.stderr.decode(errors='replace')


def test(case):
    seed, folder, tools = case
    program = Program(seed)
    base = f'{folder}/{seed}'
    text = program.text()
    open(f'{base}.c', 'w').write(text)
    return compare(base, tools, program.mixed)


GCC = ['gcc', '-w', '-std=gnu89', '-fwrapv', '-fno-strict-aliasing', '-ffp-contract=off', '-fno-pie', '-fno-stack-protector']


def compare(base, tools, mixed):
    """The first difference in what the program BASE.c prints, or None. Removes the files."""
    tcc = [f'{tools}/bin/tcc', f'-B{tools}/lib/tcc', '-nostdinc', f'-I{tools}/lib/tcc/include', f'-I{tools}/include', '-w']
    first = [f'{tools}/lib/{n}' for n in ('crt1.o', 'crti.o')]
    last = [f'{tools}/lib/{n}' for n in ('libc.a', 'crtn.o')]
    commands = [GCC + ['-no-pie', '-o', f'{base}.gcc', f'{base}.c'],
                tcc + ['-nostdlib', '-o', f'{base}.tcc'] + first + [f'{base}.c'] + last]
    names = ['tcc']
    if mixed:
        for part in '12':
            commands += [GCC + ['-O1', '-c', f'-DPART={part}', '-o', f'{base}.g{part}.o', f'{base}.c'],
                         tcc + ['-c', f'-DPART={part}', '-o', f'{base}.t{part}.o', f'{base}.c']]
        for a, b in 'gt', 'tg':
            names.append(a + b)
            commands.append(['gcc', '-no-pie', '-static', '-nostdlib', '-o', f'{base}.{a}{b}'] + first +
                            [f'{base}.{a}1.o', f'{base}.{b}2.o'] + last + ['-lgcc'])
    problem = None
    for command in commands:
        done = run(command)
        if done[0]:
            problem = ' '.join(command[:1]) + ': ' + done[2][:300]
            break
    if not problem:
        wanted = run([f'{base}.gcc'])
        for name in names:
            found = run([f'{base}.{name}'])
            if found != wanted:
                pairs = zip(found[1].decode().splitlines(), wanted[1].decode().splitlines())
                problem = f'{name}: status {found[0]}, gcc {wanted[0]}; ' + str(next((p for p in pairs if p[0] != p[1]), 'length'))
                break
    for name in ['c', 'gcc', 'tcc', 'gt', 'tg', 'g1.o', 'g2.o', 't1.o', 't2.o']:
        if os.path.exists(f'{base}.{name}'): os.remove(f'{base}.{name}')
    return problem


def main():
    tools = os.path.abspath(sys.argv[1])
    first, programs = int(os.environ.get('SEED', 1)), int(os.environ.get('PROGRAMS', 200))
    with tempfile.TemporaryDirectory() as folder, concurrent.futures.ThreadPoolExecutor(2) as pool:
        cases = [(first + i, folder, tools) for i in range(programs)]
        bad = [(case[0], result) for case, result in zip(cases, pool.map(test, cases)) if result]
    print(f'{programs} random programs: {len(bad)} differences with gcc')
    for seed, problem in bad[:int(os.environ.get('LINES', 5))]: print(f'seed {seed}: {problem}')
    sys.exit(bool(bad))


if __name__ == '__main__':
    if os.environ.get('SHOW'): print(Program(int(os.environ['SHOW'])).text())
    else: main()
