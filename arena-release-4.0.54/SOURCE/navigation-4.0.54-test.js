const fs=require('fs'),path=require('path'),vm=require('vm'),assert=require('assert');
const theme=path.resolve(__dirname,'../payload/default/themes/01');
const expected=['a52NavHome','a52NavAll','a52NavOnline','arenaNetworkNav'];
for(const [htmlFile,jsFile] of [['a30.html','a30.js'],['index.html','a22.js']]){
 const html=fs.readFileSync(path.join(theme,htmlFile),'utf8');
 const nav=html.match(/<div id="nav"[^>]*>([\s\S]*?)<\/div>/)[1];
 assert.deepEqual([...nav.matchAll(/<button[^>]*id="([^"]+)"/g)].map(x=>x[1]),expected);
 assert.equal((nav.match(/<svg\b/g)||[]).length,4);
 assert(!/Сервис|Инфо|a52NavPrograms|a52NavInfo/.test(nav));
 assert(html.includes('ARENA 4.0.54'));
 assert(html.includes(jsFile+'?v=4054'));
 assert(html.includes('id="infoPanel"'));assert(html.includes('id="networkPanel"'));assert(html.includes('id="dock"'));
 for(const k of ['home','all','online','network'])assert(nav.includes("ArenaTopNav('"+k+"')"));
 const js=fs.readFileSync(path.join(theme,jsFile),'utf8');
 const nodes=new Map(expected.map(id=>[id,{className:'',setAttribute(k,v){this[k]=v}}]));
 const c={document:{getElementById:id=>nodes.get(id)||null},window:{},console};vm.createContext(c);vm.runInContext(js,c);const calls=[];
 c.home=()=>{calls.push('home');c.ArenaTopBaseMark('home');return false};c.sections=k=>{calls.push(k);return false};c.network=()=>{calls.push('network');return false};
 ['home','all','online','network'].forEach((k,i)=>{assert.equal(c.ArenaTopNav(k),false);assert.deepEqual([...nodes.values()].map(n=>n.className),expected.map((_,j)=>i===j?'selected':''));});
 c.ArenaTopNav('programs');c.ArenaTopNav('info');assert.deepEqual(calls,['home','all','online','network']);c.shaded=true;c.ArenaTopNav('all');assert.deepEqual(calls,['home','all','online','network']);
 console.log(htmlFile+' — exactly four modern tabs, current state, all routes, retained right info and locked state PASS');
}
