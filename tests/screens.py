from unicorn import Uc,UC_ARCH_ARM,UC_MODE_THUMB
from unicorn.arm_const import *
from pathlib import Path
sym={l.split()[2]:int(l.split()[0],16) for l in Path('screen.sym').read_text().splitlines() if len(l.split())==3}
u=Uc(UC_ARCH_ARM,UC_MODE_THUMB)
base=0x14000000
u.mem_map(base,0x400000)
u.mem_write(base,Path('p2.bin').read_bytes())
frame=0x14200000
def put(k,v):u.mem_write(sym[k] if type(k)==str else k,(v&0xffffffff).to_bytes(4,'little'))
def render(name):
 u.mem_write(frame-16,b'X'*8224)
 u.reg_write(UC_ARM_REG_SP,0x143ff000);u.reg_write(UC_ARM_REG_LR,0x14300001)
 u.reg_write(UC_ARM_REG_R0,frame)
 u.emu_start(sym['f317_menu']|1,0x14300000,count=2000000)
 assert u.reg_read(UC_ARM_REG_PC)==0x14300000
 assert u.reg_read(UC_ARM_REG_R0)==1
 assert u.mem_read(frame-16,16)==u.mem_read(frame+8192,16)==b'X'*16
 d=bytes(u.mem_read(frame,8192));assert set(d)=={0,127},name
 Path(name+'.lcd').write_bytes(d)
put('gamestate',1);p=0x14100000;put('wbs',p)
put(p+8,0);put(p+12,1)
for k,v in [('cnt_kills',100),('cnt_items',75),('cnt_secret',25),('cnt_time',157),('sp_state',10)]:put(k,v)
render('results')
put('state',1)
for i in range(9):
 put(p+12,i);render('map'+str(i+1))
put('gamestate',2);put('finalestage',1);render('ending')
put('gamestate',3);render('title')
put('gamestate',0);put('paused',1);render('pause')
u.mem_write(sym['eic_read'],bytes.fromhex('04207047')) # simulated USB present
put('menuactive',1)
for n in ['MainDef','SoundDef','EpiDef','NewDef','OptionsDef','ReadDef1','ReadDef2','SaveDef','LoadDef']:
 put('currentMenu',sym[n]);render(n)
u.mem_write(sym['eic_read'],bytes.fromhex('00207047'))
u.ctl_remove_cache(sym['eic_read'],sym['eic_read']+4)
put('currentMenu',sym['MainDef']);render('battery')
assert Path('battery.lcd').read_bytes()!=Path('MainDef.lcd').read_bytes()
print('23 frames OK')


