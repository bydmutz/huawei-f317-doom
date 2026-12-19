import sys,struct

from unicorn import *
from unicorn.arm_const import *
from pathlib import Path
sym={l.split()[2]:int(l.split()[0],16) for l in Path('harness.sym').read_text().splitlines() if len(l.split())==3}
s=0x20a00000
u=Uc(UC_ARCH_ARM,UC_MODE_THUMB)
u.mem_map(0x4000000,0x400000)
u.mem_write(0x4000000,Path('harness.bin').read_bytes())
u.mem_map(s,4096)
u.mem_map(0x360000,0x60000)
u.mem_write(0x360000,b'\xff'*0x60000)
rd=lambda a:int.from_bytes(u.mem_read(s+a,4),'little')
wr=lambda a,v:u.mem_write(s+a,v.to_bytes(4,'little'))
writes=0
cut=None
def hook(u,t,a,n,v,c):
 global writes
 if a==s+8:u.mem_write(s+0x40,bytes(60))
 if a!=s+4:return
 wr(16,1)
 cmd=rd(0x40)
 if cmd==5:wr(0x5c,2<<24);return
 if cmd==6:return
 p=rd(0x44)
 assert 0x360000<=p<0x3c0000
 writes+=1
 if writes==cut:u.emu_stop();return
 if cmd==32:
  assert p%4096==0
  u.mem_write(p,b'\xff'*4096);return
 assert cmd==2,cmd
 d=b''
 for j in range(2,12):
  f=u.mem_read(s+0x70+j,1)[0]
  if f&1:d+=bytes(u.mem_read(s+64+j*4,1+((f>>3)&3)))
 assert 0<len(d)<=32 and p%256+len(d)<=256
 assert u.mem_read(p,len(d))==b'\xff'*len(d)
 u.mem_write(p,d)
u.hook_add(UC_HOOK_MEM_WRITE,hook,begin=s,end=s+15)
buf=0x4100000
def call(name,n=0):
 u.reg_write(UC_ARM_REG_SP,0x43ff000);u.reg_write(UC_ARM_REG_LR,0x4300001)
 u.reg_write(UC_ARM_REG_R0,buf);u.reg_write(UC_ARM_REG_R1,n)
 u.emu_start(sym[name]|1,0x4300000,count=80000000)
 if writes!=cut:assert u.reg_read(UC_ARM_REG_PC)==0x4300000
 return u.reg_read(UC_ARM_REG_R0)
def save(d):
 u.mem_write(buf,d);return call('slot_write',len(d))
def data(j,n):
 a=bytearray([j])*n;a[40:43]=bytes([2,1,4]);a[-1]=29;return bytes(a)
def load(d):
 assert call('slot_read')==len(d) and u.mem_read(buf,len(d))==d
assert call('slot_read')==0
a,b,c=data(12,4709),data(42,8351),data(55,12345)
assert save(a);load(a)
for i in [1,2,5,42,265]:
 cut=writes+i;save(b);cut=None;load(a)
assert save(b);load(b)
assert save(c);load(c)
u.mem_write(0x360010,b'!')
load(b)
assert not save(data(4,0x2c001))
print('ARM OK: empty, 3 saves, 5 interrupted writes, CRC fallback, oversize rejection',writes)
