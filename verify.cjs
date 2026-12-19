const fs=require('fs'),path=require('path'),crypto=require('crypto'),assert=require('assert');
const [mode,original,readback,stage]=process.argv.slice(2);
if(!['v2','v3'].includes(mode)||!original)throw Error('node verify.cjs v2|v3 original.bin [readback.bin staged|boot|played|upgrade]');
const hash=b=>crypto.createHash('sha256').update(b).digest('hex');
const base=fs.readFileSync(original);
const file=f=>fs.readFileSync(path.join(__dirname,'build',mode,f));
assert.equal(base.length,0x400000,'Expected a 4 MiB original dump');
const upgrade=stage==='upgrade';
assert.equal(base.readUInt32LE(32),upgrade?0x310000:0x7eab4,'Unexpected entry');
assert.equal(hash(base.subarray(0x866cc,0x8671c)),'ec717d1c8779a5799cc9334aa9b83655b52013da35aa7cd50b4d11c29faaee36','Unknown keypad');
if(upgrade){
 assert(mode==='v3'&&readback,'Upgrade requires a v2, 3.1 or 3.2 backup and v3 readback');
 const previous=hash(base.subarray(0x310000,0x360000));
 assert(['24947c236530e4f159820ce05b16d928620f7dc001368726b9ea8d2d7e9a572c',
         '9a87f9f2e0c5d7a3e6c74cc45554189683fcb8d649f74ed5ad03cedcba702afe',
         '7ffaa1da1930f9f1857f4a725e2fe342121564e3ced21013282d118f21d9d759'].includes(previous),'Unknown previous program');
}else assert(base.subarray(0x310000,0x3c0000).every(v=>v===255),'Program or save space occupied');
const data=file('assets.bin'),program=file('program.bin');
assert.equal(data.length,0x1d0000);
assert.equal(program.length,0x50000);
assert.equal(hash(data),'c8274d11ea28af599dc409e6cc99ec7a287ebcf119d7275d8b3122a73f73200d');
assert.equal(hash(program),mode==='v2'?'24947c236530e4f159820ce05b16d928620f7dc001368726b9ea8d2d7e9a572c':'4cbe866fbceeac1d4122204fb11b40e04eeaa12c08f2bcfcb4dccb947cad45ca');
console.log('Known build and layout. Verify hardware separately.');
if(readback){
 if(upgrade)assert(base.subarray(0x120000,0x2f0000).equals(data),'Different game data');
 assert(['staged','boot','played','upgrade'].includes(stage));
 const actual=fs.readFileSync(readback);
 assert.equal(actual.length,base.length);
 data.copy(base,0x120000);program.copy(base,0x310000);
 if(stage!=='staged')base.writeUInt32LE(0x310000,32);
 if(stage==='played'&&mode==='v3'){
  assert(actual.subarray(0,0x360000).equals(base.subarray(0,0x360000)));
  assert(actual.subarray(0x3c0000).equals(base.subarray(0x3c0000)));
  console.log('Match outside save banks. Save contents not checked.');
 }else{
  assert(actual.equals(base),'Unexpected change in readback');
  console.log('Full 4 MiB match');
 }
}

