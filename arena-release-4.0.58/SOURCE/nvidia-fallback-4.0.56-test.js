// ARENA 4.0.52 NVIDIA regression: simulated 500 ms native bridge.
const fs=require('fs'),vm=require('vm'),assert=require('assert'),path=require('path');
const theme=path.resolve(__dirname,'../payload/default/themes/01');
class El{
 constructor(){this.children=[];this.style={};this.dataset={};this.hidden=false;this.className='';this.classList={add(){},remove(){},toggle(){}};}
 append(...xs){this.children.push(...xs);}appendChild(x){this.children.push(x);return x;}
 setAttribute(){} removeAttribute(){} addEventListener(){}
 querySelector(s){for(const x of this.children){if(x.className===s.slice(1))return x;const y=x.querySelector(s);if(y)return y;}return null;}
}
function setup(initial){
 let time=1000,last=900,seq=0,epoch=0,sheets=initial,selected=[],timers=new Map(),calls=[],ignored=[],events={};
 const nodes=new Map(),body=new El();const originalAppend=body.append.bind(body);
 body.append=(...xs)=>{originalAppend(...xs);for(const x of xs)if(x.id)nodes.set(x.id,x);};
 const get=id=>nodes.get(id)||null;
 for(const id of ['arena31Catalog','arenaGHub','arenaNvidia','modal','cards'])nodes.set(id,new El());
 get('arena31Catalog').hidden=true;
 const setTimeout=(fn,ms=0)=>{let id=++seq;timers.set(id,{at:time+ms,fn});return id;};
 const clearTimeout=id=>timers.delete(id);
 function tick(ms){const end=time+ms;while(true){const n=[...timers.entries()].filter(([_,t])=>t.at<=end).sort((a,b)=>a[1].at-b[1].at)[0];if(!n)break;timers.delete(n[0]);time=n[1].at;n[1].fn();}time=end;}
 function accept(cmd){if(time-last<500){ignored.push(cmd);return false;}last=time;calls.push(cmd);return true;}
 const bridge={get getNumSheets(){return sheets.length;},getSheetName:i=>sheets[i]?.name||'',get isPageShaded(){return c.shaded;},
 catalog(i){if(!accept(['catalog',i]))return;selected=sheets[i].items;const e=++epoch;setTimeout(()=>c.Arena31Message({catalog:true,epoch:e,items:selected}),10);},
 launch(e,id){if(!accept(['launch',e,id]))return;assert.equal(e,epoch);assert(selected.some(x=>x.id===id));setTimeout(()=>c.Arena31Message({launched:true}),10);}};
 const c={console,document:{getElementById:get,createElement:()=>new El(),body,addEventListener(){}},arenaBridge:bridge,shaded:false,host:()=>true,ArenaProviderLabel:n=>/выбор интернета/i.test(String(n)),closePanel(){},home(){},OnPageShaded(){},setTimeout,clearTimeout,addEventListener:(name,fn)=>events[name]=fn};c.window=c;vm.createContext(c);
 vm.runInContext(fs.readFileSync(path.join(theme,'a31-catalog.js'),'utf8'),c);
 function start(){events.load();}
 return {c,get,calls,ignored,tick,start,replace:v=>{sheets=v;}};
}
const group=(name,...items)=>({name,items:items.map(([id,name])=>({id,name,group:''}))});

let x=setup([group('Программы',[1,'NVIDIA App'],[2,'NVIDIA GeForce Experience'],[3,'NVIDIA Installer']),group('Сервис',[7,'Панель управления NVIDIA.lnk'])]);
x.c.Arena416Quick('nvidia');x.tick(2100);
assert.deepStrictEqual(x.calls,[['catalog',0],['catalog',1],['launch',2,7]]);
assert.equal(x.get('arenaNvidia').dataset.availability,'available');
assert.equal(x.ignored.length,0);
console.log('NVIDIA: launch the actual Control Panel; never NVIDIA App, installer or GeForce Experience PASS');
x=setup([group('Программы',[1,'Steam'],[2,'NVIDIA App'])]);
x.c.Arena416Quick('nvidia');x.tick(1500);
assert.equal(x.get('arenaNvidia').dataset.availability,'unavailable');
assert(!x.calls.some(c=>c[0]==='launch'));
x.replace([group('Программы',[3,'NVIDIA Control Panel (x64).lnk'])]);
x.c.Arena416Quick('nvidia');x.tick(1500);
assert.deepStrictEqual(x.calls.slice(-2),[['catalog',0],['launch',2,3]]);
assert.equal(x.get('arenaNvidia').dataset.availability,'available');
console.log('NVIDIA: repeat detection on click, even if first attempt was unavailable PASS');
x=setup([group('Программы',[1,'G Hub'],[2,'nvcplui.exe'])]);
x.start();x.tick(1200);
assert.equal(x.get('arenaGHub').dataset.availability,'available');
x.c.Arena416Quick('nvidia');x.tick(1500);
assert.deepStrictEqual(x.calls.slice(-2),[['catalog',0],['launch',2,2]]);
assert.equal(x.get('arenaGHub').dataset.availability,'available');
x.c.Arena416Quick('ghub');x.tick(1500);
assert.deepStrictEqual(x.calls.slice(-2),[['catalog',0],['launch',3,1]]);
assert.equal(x.get('arenaNvidia').dataset.availability,'available');
assert.equal(x.ignored.length,0);
console.log('NVIDIA and G HUB have independent status, same rate-limited shortcut bridge PASS');
x=setup([group('Программы',[7,'NVIDIA Control Panel'])]);x.start();x.tick(300);
x.c.Arena416Quick('nvidia');x.tick(2500);assert.deepStrictEqual(x.calls.slice(-2),[['catalog',0],['launch',1,7]]);assert.equal(x.ignored.length,0);
console.log('NVIDIA click safely queues during background G HUB detection PASS');
x=setup([group('Программы',[7,'NVIDIA Control Panel'])]);x.c.Arena416Quick('nvidia');x.tick(700);x.c.shaded=true;x.tick(1000);assert(!x.calls.some(c=>c[0]==='launch'));
console.log('NVIDIA cannot launch while the desktop is blocked PASS');
x=setup([group('Программы',[7,'NVIDIA Control Panel'],[8,'Панель управления NVIDIA'])]);x.c.Arena416Quick('nvidia');x.tick(2000);assert(!x.calls.some(c=>c[0]==='launch'));assert.equal(x.get('arenaNvidia').dataset.availability,'unknown');
console.log('NVIDIA ambiguous authorized shortcut handled without launching wrong app PASS');
const html=fs.readFileSync(path.join(theme,'a30.html'),'utf8');
const dock=html.match(/<div id="dock"[^>]*>([\s\S]*?)<\/div>/)[1];
assert.equal((dock.match(/<button\b/g)||[]).length,7);
assert(dock.includes('Arena416Quick(\'nvidia\')')&&dock.includes('id="arenaGHub"')&&dock.includes('id="arenaMouseShortcut"'));
assert(html.includes('ARENA 4.0.56 <b>FULL</b>')&&html.includes('a31-catalog.js?v=4056')&&html.includes('a30-extra.css?v=4052'));
const css=fs.readFileSync(path.join(theme,'a30-extra.css'),'utf8');
assert(css.includes('grid-template-columns:repeat(7,minmax(0,1fr));width:min(52vw,920px)'));
console.log('NVIDIA: seven actual dock buttons, existing controls retained, version and cache-busting updated PASS');
