"""Check the SR1130C shutdown sequence in the compiled v3 binary."""
from pathlib import Path
from unicorn import Uc, UC_ARCH_ARM, UC_MODE_THUMB, UC_HOOK_CODE, UC_HOOK_MEM_WRITE
from unicorn.arm_const import UC_ARM_REG_SP, UC_ARM_REG_R0, UC_ARM_REG_R1

symbols = {s[2]: int(s[0], 16) for line in Path('screen.sym').read_text().splitlines()
           if len(s := line.split()) == 3}
image = Path('p2.bin').read_bytes()
base = 0x82001000

def trace(seed):
    cpu = Uc(UC_ARCH_ARM, UC_MODE_THUMB)
    cpu.mem_map(0x14000000, 0x400000)
    cpu.mem_write(0x14000000, image)
    cpu.mem_map(0x82000000, 0x3000)
    cpu.reg_write(UC_ARM_REG_SP, 0x143ff000)
    state, events = {}, []

    def intercept(u, pc, size, name):
        addr = u.reg_read(UC_ARM_REG_R0)
        if name == 'adi_read':
            u.reg_write(UC_ARM_REG_R0, state.get(addr, seed))
        elif name == 'adi_write':
            state[addr] = u.reg_read(UC_ARM_REG_R1)
            events.append((addr - base, state[addr]))
        else:
            events.append(('ms', addr))

    def store(u, kind, addr, size, value, data):
        assert size == 4
        events.append((addr - base, value))

    for name in ('adi_read', 'adi_write', 'sys_wait_ms'):
        addr = symbols[name]
        cpu.mem_write(addr, bytes.fromhex('7047'))  # bx lr
        cpu.hook_add(UC_HOOK_CODE, intercept, name, begin=addr, end=addr)
    cpu.hook_add(UC_HOOK_MEM_WRITE, store, begin=0x82000000, end=0x82002fff)
    cpu.emu_start(symbols['f317_cut_power'] | 1, 0xffffffff, count=1500)
    return events

for v in (0, 0xffff, 0x5555, 0xaaaa):
    expected = []
    for pair in [(0x180, v & ~16), (0x1a0, v | 16),
                 (0x180, v & ~0x8010), (0x1a0, v | 0x8010),
                 (0x2a0, v & ~16), (0x2a0, (v & ~16) | 32),
                 (0x2a4, v & ~64), (0x2a4, (v & ~64) | 128),
                 (0x2a0, (v & ~20) | 32), (0x2a0, (v & ~20) | 40),
                 (0x014, v & ~0x4000), (0x014, (v & ~0x4000) | 0x8000)]:
        expected.extend([pair, ('ms', 3)])
    expected.extend([(0x1a4, 0), (0x1a0, 16), (0x184, 31), (0x180, 0x7fef)])
    assert trace(v) == expected, hex(v)
print('SR1130C shutdown OK: 4 initial states, 28 events each')
