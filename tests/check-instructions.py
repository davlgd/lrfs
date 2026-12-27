"""Checks x86.def against nasm: the name of each instruction is its nasm syntax.

Usage: check-instructions.py x86.def
In a name, _ is the first space; imm8, imm16, imm32, disp32 and abs stand for operands
that follow the instruction, and are not part of the bytes given by x86.def.
"""
import re, subprocess, sys, tempfile

JUMPS = r'call|j[a-z]+'
SAMPLE = {'imm8': (0x11, 1), 'imm16': (0x1122, 2), 'imm32': (0x11223344, 4),
          'disp32': (0x55667788, 4), 'abs': (0x55667788, 4)}


def expected(name):
    text = name.replace('_', ' ', 1) if name != 'syscall' else name
    if re.fullmatch(JUMPS, name):
        text = f'{name} {"" if name == "call" else "near "}$+0x1000'
        tail = 4
    else:
        tail = 0
        for word in re.findall(r'imm8|imm16|imm32|disp32|abs', name):
            value, size = SAMPLE[word]
            tail += size
            if word == 'imm8':
                new = f'byte {value}'
            else:
                new = f'dword {value}' if word == 'abs' else str(value)
            text = text.replace(word, new, 1)
        text = re.sub(r'\b(byte|word|dword|qword)\[', r'\1 [', text)
    return text, tail


def assemble(texts):
    with tempfile.TemporaryDirectory() as tmp:
        src, out, lst = (f'{tmp}/{n}' for n in ('a.nasm', 'a.bin', 'a.lst'))
        with open(src, 'w') as f:
            f.write('bits 64\ndefault abs\n')
            for i, text in enumerate(texts):
                f.write(f'l{i}: {text}\n')
            f.write('end:\n')
            f.write('section .table\n')
            for i in range(len(texts)):
                f.write(f'dd l{i}\n')
            f.write('dd end\n')
        subprocess.run(['nasm', '-f', 'bin', '-o', out, src], check=True)
        data = open(out, 'rb').read()
    n = len(texts) + 1
    table = data[-4 * n:]
    places = [int.from_bytes(table[4 * i:4 * i + 4], 'little') for i in range(n)]
    return [data[a:b] for a, b in zip(places, places[1:])]


def main():
    entries = []
    for line in open(sys.argv[1]):
        line = line.split('#')[0].split()
        if line:
            entries.append((line[0][1:], line[1].upper()))
    wanted = [expected(name) for name, _ in entries]
    bad = 0
    for (name, digits), (text, tail), code in zip(entries, wanted, assemble([t for t, _ in wanted])):
        right = (code[:-tail] if tail else code).hex().upper()
        if right != digits:
            bad += 1
            print(f'{name}: {digits} instead of {right} ({text})')
    print(f'{len(entries)} instructions checked, {bad} wrong')
    sys.exit(bad != 0)


if __name__ == '__main__':
    main()
