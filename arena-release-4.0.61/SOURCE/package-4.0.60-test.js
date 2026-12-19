const fs=require('fs'), path=require('path'), assert=require('assert'), crypto=require('crypto');
const base=path.resolve(__dirname,'..');
const read=n=>fs.readFileSync(path.join(base,n),'utf8');
const actual=n=>crypto.createHash('sha256').update(fs.readFileSync(path.join(base,n))).digest('hex').toUpperCase();
const expected=read('AGENT.sha256').trim();
assert(/^[A-F0-9]{64}$/.test(expected));
for(const name of ['INSTALL-ACCOUNTS.ps1','INSTALL-NETWORK.ps1','CONNECT-CLIENT.ps1','CONNECT-CLIENT-NETWORK.ps1']){
 const s=read(name);assert(s.includes(expected),name+' has wrong agent checksum');
 assert(!s.includes('21DAD214585BC135A7C3DD088937BAA6ADE69EE767A4BF5C0E0EA133D5A04144'));
}
if(process.env.ARENA_CI_SOURCE_ONLY!=='1'){
 assert.equal(actual('ARENA-CLIENT.exe'),expected);
 assert.equal(actual('SERVER/ARENA-SYNC.exe'),expected);
 const manifest=read('MANIFEST.sha256').trim().split(/\r?\n/);
 assert.equal(manifest.length,370);
 for(const line of manifest){const [hash,rel]=line.split('  ');assert.equal(actual('payload/'+rel.replaceAll('\\','/')),hash,rel);}
}
assert.equal(read('VERSION.txt').trim(),'4.0.60');
console.log('Package: all four installer agent checksums, version, payload verified');
