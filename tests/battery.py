from unicorn import *
from unicorn.arm_const import *
from pathlib import Path
s={x[2]:int(x[0],16) for l in Path('screen.sym').read_text().splitlines() if len(x:=l.split())==3}
u=Uc(UC_ARCH_ARM,UC_MODE_THUMB)
u.mem_map(0x14000000,0x400000)
u.mem_write(0x14000000,Path('p2.bin').read_bytes())
states={}
active=None
def hook(u,a,size,name):
    if name=='f317_send':
        if u.reg_read(UC_ARM_REG_R0): writes.append(u.reg_read(UC_ARM_REG_R1))
    else:u.reg_write(UC_ARM_REG_R0,states[name])
for k in ('f317_send','sys_timer_ms','sample_battery','eic_read'):
    a=s[k]
    u.mem_write(a,bytes.fromhex('7047'))
    u.hook_add(UC_HOOK_CODE,hook,k,begin=a,end=a)
for i,(usb,adc,n) in enumerate([(4,900,0),(0,861,0),(0,861,4),(0,858,4),(0,0,0),(0,910,5),(0,0,0),(0,700,1),(4,700,0)]):
    states.update(sys_timer_ms=i*1100,sample_battery=adc,eic_read=usb)
    writes=[]
    u.reg_write(UC_ARM_REG_SP,0x143ff000)
    u.reg_write(UC_ARM_REG_LR,0x14300001)
    u.emu_start(s['battery_tick']|1,0x14300000,count=50000)
    assert u.reg_read(UC_ARM_REG_PC)==0x14300000
    if writes:
        assert len(writes)==132
        active={k for k,v in enumerate(writes) if v}
    assert active==set([127,130,131,129,128][:n]),(i,active)
print('OK: USB, raw 861/858, invalid, full, empty, only battery segments')
