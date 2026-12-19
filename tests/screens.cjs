const fs=require('fs'),path=require('path'),cp=require('child_process');
const base=path.resolve(__dirname,'..');
const bin=process.env.ARM_PREFIX||'arm-none-eabi-';
const temp=path.join(base,'build','tests');
fs.mkdirSync(temp,{recursive:true});
const jobs=path.join(base,'build','v3');
const folder=fs.readdirSync(jobs).filter(n=>n.startsWith('job-')).map(n=>path.join(jobs,n,'fpdoom','obj'))
 .filter(d=>fs.existsSync(path.join(d,'p2.bin'))).sort((a,b)=>fs.statSync(path.join(b,'p2.bin')).mtimeMs-fs.statSync(path.join(a,'p2.bin')).mtimeMs)[0];
if(!folder)throw Error('Run node build.cjs v3 first');
fs.copyFileSync(path.join(folder,'p2.bin'),path.join(temp,'p2.bin'));
fs.writeFileSync(path.join(temp,'screen.sym'),cp.execFileSync(bin+'nm',[path.join(folder,'p2.elf')]));
cp.execFileSync(process.env.PYTHON||'python',[path.join(__dirname,'screens.py')],{cwd:temp,stdio:'inherit'});
cp.execFileSync(process.env.PYTHON||'python',[path.join(__dirname,'power.py')],{cwd:temp,stdio:'inherit'});
cp.execFileSync(process.env.PYTHON||'python',[path.join(__dirname,'battery.py')],{cwd:temp,stdio:'inherit'});
