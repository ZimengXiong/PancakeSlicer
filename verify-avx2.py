import os
import re
import subprocess
import sys

binary = sys.argv[1] if len(sys.argv) == 2 else './panasm-avx2'
os.environ['LC_ALL'] = 'C'


def objdump(*flags):
    return subprocess.check_output(['objdump', *flags, binary], text=True)


sections = objdump('-h').splitlines()
size = sum(int(line.split()[2], 16) for line, flags in zip(sections, sections[1:])
           if 'CODE' in flags and re.match(r'^\s*\d+\s', line))
forbidden = re.compile(r'\b(?:zmm\d+|[xy]mm(?:1[6-9]|2\d|3[01])|k[0-7]|k[a-z]+)\b|'
                       r'\{[kz]|evex|v(?:p?compress|permb|pmadd52|psh[lr]d)|\(bad\)|\.byte')
prefixes = {0x26, 0x2e, 0x36, 0x3e, 0x64, 0x65, 0x66, 0x67, 0xf0, 0xf2, 0xf3}
count = total = 0
for line in objdump('-d', '-w', '-z', '-M', 'intel').splitlines():
    if not re.match(r'^\s*[0-9a-f]+:', line):
        continue
    address, raw, instruction = line.split('\t', 2)
    data = bytes.fromhex(raw)
    opcode = next((b for b in data if b not in prefixes), None)
    if opcode in (None, 0x62) or forbidden.search(instruction.lower()):
        sys.exit(f'Unsupported instruction at {line.strip()}')
    total += len(data)
    count += 1

if not count or total != size:
    sys.exit(f'Incomplete disassembly ({total} of {size} code bytes)')
print(f'{count} instructions, {size} code bytes, no EVEX or AVX-512')
