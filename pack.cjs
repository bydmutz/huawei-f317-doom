const fs=require('fs'),path=require('path'),crypto=require('crypto'),z=require('zlib');
const mode=process.argv[2], file=process.argv[3]||path.join(__dirname,'assets','doom1.wad');
if(!['ram','v2','v3'].includes(mode))throw Error('node pack.cjs ram|v2|v3 [path/to/doom1.wad]');
const w=fs.readFileSync(file),out=path.join(__dirname,'build',mode);
if(crypto.createHash('sha256').update(w).digest('hex')!=='1d7d43be501e67d927e415e0b8f3e29c3bf33075e859721816f652a526cac771')throw Error('Expected original shareware DOOM1.WAD 1.9');
const core=fs.readFileSync(path.join(out,'core.bin'));
if(mode==='ram'){
 // Omit unused audio in the temporary RAM copy. Preserve original offsets.
 for(let i=0;i<w.readUInt32LE(4);i++){
  const p=w.readUInt32LE(8)+16*i,s=w.readUInt32LE(p),n=w.readUInt32LE(p+4);
  const lump=w.toString('ascii',p+8,p+16).split('\0')[0];
  if(/^(D_|DP|DS)/.test(lump)&&!/^DS(PISTOL|SHOTGN|ITEMUP|SWTCHN|DOROPN|PLPAIN|DORCLS|SWTCHX|SGCOCK|WPNUP|OOF|PUNCH|POSIT1|BAREXP)$/.test(lump))w.fill(0,s,s+n);
 }
}
function pack(){
let n=Math.ceil(w.length/16384),idx=Buffer.alloc(4*(n+2)),pos=idx.length,a=[idx];idx.writeUInt32LE(w.length);
for(let i=0;i<n;i++){
 let b=w.subarray(i*16384,(i+1)*16384),c=z.deflateRawSync(b,{level:9});
 if(!z.inflateRawSync(c).equals(b))throw Error();
 idx.writeUInt32LE(pos,4+i*4);a.push(c);pos+=c.length;
}
idx.writeUInt32LE(pos,4+n*4);console.log(pos);return Buffer.concat(a);
}
const data=pack();
if(mode==='ram'){
 if(core.length>0x290000||data.length>1469376)throw Error('RAM layout exceeded. Use Node 24.19.0');
 fs.writeFileSync(path.join(out,'demo.bin'),Buffer.concat([core,Buffer.alloc(0x290000-core.length),data]));
}else{
 if(data.length>1890029)throw Error('Archive too large. Use Node 24.19.0');
 const area=Buffer.alloc(0x1d0000,255);
 data.copy(area);fs.writeFileSync(path.join(out,'assets.bin'),area);
}
