const fs=require('fs'),cp=require('child_process'),path=require('path');
const mode=process.argv[2]||'ram';
if(!['v2','v3','ram','v3-ram'].includes(mode))throw Error('Use ram, v2, v3 or v3-ram');
const prefix=process.env.ARM_PREFIX||'arm-none-eabi-';
const output=path.join(__dirname,'build',mode);
fs.mkdirSync(output,{recursive:true});
const dir=fs.mkdtempSync(path.join(output,'job-'));
fs.cpSync(path.join(__dirname,'src'),dir,{recursive:true});
if(mode!=='v3'){
 cp.execFileSync('git',['apply','--no-index','--whitespace=nowarn','--directory='+path.relative(__dirname,dir).replaceAll('\\','/'), 'variants/'+mode+'.patch'],{cwd:__dirname,stdio:'inherit'});
}
process.chdir(path.join(dir,'fpdoom'));
fs.mkdirSync('obj');
function run(name,args){cp.execFileSync(prefix+name,args,{stdio:'inherit'})}
let src='doomdef doomstat dstrings tables f_finale f_wipe d_main d_net d_items g_game m_menu m_misc m_argv m_bbox m_fixed m_swap m_cheat m_random am_map p_ceilng p_doors p_enemy p_floor p_inter p_lights p_map p_maputl p_plats p_pspr p_setup p_sight p_spec p_switch p_mobj p_telept p_tick p_saveg p_user r_bsp r_data r_draw r_main r_plane r_segs r_sky r_things w_wad wi_stuff v_video st_lib st_stuff hu_stuff hu_lib s_sound z_zone info sounds i_system i_sound i_net i_video'.split(' ');
let common='asmcode slot puff usbio common libc syscomm syscode keytrn scr_update doomasm'.split(' ');
if(!mode.startsWith('v3'))common=common.filter(n=>n!=='slot');
let names=['start1','entry','start2','entry2',...common,...src];
for(const n of names){
 const asm=/^(start[12]|asmcode|doomasm)$/.test(n),doom=src.includes(n);
 let file=(doom?'../doom_src/':'')+n+(asm?'.s':'.c'),o='obj/'+n+'.o';
 let flags=asm?[]:'-Os -fsigned-char -fno-short-enums -fno-PIE -ffreestanding -march=armv5te -mthumb -fno-strict-aliasing -fomit-frame-pointer -ffunction-sections -fdata-sections -isystem include -DTWO_STAGE=1 -std=gnu99 -w'.split(' ');
 if(doom||['keytrn','scr_update'].includes(n))flags.push('-DEMBEDDED=2','-DUSE_ASM','-I.');
 if(doom)flags.push('-DNORMALUNIX','-DLINUX','-DNORANGECHECKING');
 run('gcc',[...flags,'-c',file,'-o',o]);
}
function reloc(fn){
 const b=fs.readFileSync(fn),u=i=>b.readUInt32LE(i),h=i=>b.readUInt16LE(i),r=[];
 for(let i=0;i<h(48);i++){
  const a=u(32)+h(46)*i;
  if(![9,4].includes(u(a+4)))continue;
  for(let j=u(a+16);j<u(a+16)+u(a+20);j+=u(a+36)){
   if((u(j+4)&255)!==23)throw Error('Unexpected relocation '+u(j+4));
   r.push(u(j)-u(24));
  }
 }
 let bytes=[4,0],prev=0;
 for(const off of r.sort((a,b)=>a-b)){
  if(off<=prev||off%4||off>=4194304)throw Error('invalid offset');
  let d=(off-prev)/4;prev=off;
  while(d>=240){bytes.push(d&15);d>>>=4}
  bytes.push(d+16);
 }
 bytes.push(16);while(bytes.length%4)bytes.push(0);
 console.log(fn,r.length,'relocations');return Buffer.from(bytes);
}
let bin=[],rel=[];
for(let i of [1,2]){
 let name='obj/p'+i;
 let objs=['start'+i,i===1?'entry':'entry2',...common,...(i===2?src:[])].map(n=>'obj/'+n+'.o');
 run('gcc',['-pie','-nostdlib','-Wl,-T,sc6531e_fdl.ld','-Wl,--gc-sections','-Wl,-z,notext','-Wl,--defsym,IMAGE_START=0x14000000',...objs,'-o',name+'.elf']);
 run('objcopy',['-O','binary','-j','.text',name+'.elf',name+'.bin']);
 bin.push(fs.readFileSync(name+'.bin'));rel.push(reloc(name+'.elf'));
}

const b=Buffer.concat([bin[1],bin[0],...rel]);
const save=(file,data)=>{fs.writeFileSync(path.join(output,file),data);console.log(mode,file,data.length)};
save('core.bin',b);
if(mode.endsWith('ram'))process.exit(0);
if(b.length%4||b.length>0x4f000)throw Error('layout');
process.chdir(dir);

step('gcc','-c sdboot/start.s -o boot.o');
step('gcc','-march=armv5te -marm -Os -ffreestanding -fno-pie -Ifpdoom -isystem fpdoom/include -c loader.c -DCORE_WORDS='+b.length/4+' -o loader.o');
step('gcc','-nostdlib -Wl,-T,fpdoom/sc6531e_fdl1.ld -Wl,--gc-sections boot.o loader.o fpdoom/obj/asmcode.o -o boot.elf');
step('objcopy','-O binary -j .text boot.elf boot.bin');
const l=fs.readFileSync('boot.bin');console.log(l.length);
if(l.length>4096)throw Error('loader');
let out=Buffer.alloc(0x50000,255); l.copy(out);b.copy(out,4096);save('program.bin',out);

function step(n,s){run(n,s.split(' '))}
