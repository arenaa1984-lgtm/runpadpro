// ARENA 4.0.52 NVIDIA regression: simulated 500 ms native bridge.
const fs=require('fs'),vm=require('vm'),assert=require('assert'),path=require('path');
const theme=path.resolve(__dirname,'../payload/default/themes/01');
class El{
 constructor(){this.children=[];this.style={};this.dataset={};this.hidden=false;this.className='';this.classList={add(){},remove(){},toggle(){}};}
 append(...xs){this.children.push(...xs);}appendChild(x){this.children.push(x);return x;}
 setAttribute(){} removeAttribute(){} addEventListener(){}
 querySelector(s){for(const x of this.children){if(x.className===s.slice(1))return x;const y=x.querySelector(s);if(y)return y;}return null;}
}
function setup(initial,result=true){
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
 bridge.nvidiaOpen=()=>{if(!accept(['nvidia']))return;if(result!==null)setTimeout(()=>c.ArenaNvidiaResult({nvidiaLaunch:true,launched:result}),10);};
 const c={console,document:{getElementById:get,createElement:()=>new El(),body,addEventListener(){}},arenaBridge:bridge,shaded:false,host:()=>true,ArenaProviderLabel:n=>/выбор интернета/i.test(String(n)),closePanel(){},home(){},OnPageShaded(){},setTimeout,clearTimeout,addEventListener:(name,fn)=>events[name]=fn};c.window=c;vm.createContext(c);
 vm.runInContext(fs.readFileSync(path.join(theme,'a31-catalog.js'),'utf8'),c);
 function start(){events.load();}
 return {c,get,calls,ignored,tick,start,replace:v=>{sheets=v;}};
}
const group=(name,...items)=>({name,items:items.map(([id,name])=>({id,name,group:''}))});


let x=setup([]);
x.c.Arena416Quick('nvidia');x.c.Arena416Quick('nvidia');x.tick(1500);
assert.deepStrictEqual(x.calls,[['nvidia']]);assert.equal(x.get('arenaNvidia').dataset.availability,'available');assert.equal(x.ignored.length,0);
console.log('Direct Windows launch needs no Runpad sheet or shortcut, native result confirms acceptance PASS');
x=setup([],false);x.c.Arena416Quick('nvidia');x.tick(1500);assert.deepStrictEqual(x.calls,[['nvidia']]);assert.equal(x.get('arenaNvidia').dataset.availability,'unavailable');
x.c.Arena416Quick('nvidia');x.tick(1500);assert.deepStrictEqual(x.calls,[['nvidia'],['nvidia']]);
console.log('Failure and repeat attempt use the native bridge, no false success PASS');
x=setup([],null);x.c.Arena416Quick('nvidia');x.tick(14000);assert.equal(x.get('arenaNvidia').dataset.availability,'unknown');
console.log('Missing native response times out without reporting success PASS');
x=setup([]);x.c.Arena416Quick('nvidia');x.c.shaded=true;x.tick(1500);assert.equal(x.calls.length,0);
console.log('No launch after desktop is shaded PASS');
x=setup([group('Программы',[2,'G Hub'])]);x.start();x.tick(1200);assert.equal(x.get('arenaGHub').dataset.availability,'available');
x.c.Arena416Quick('nvidia');x.tick(1500);assert.deepStrictEqual(x.calls.slice(-1),[['nvidia']]);assert.equal(x.get('arenaGHub').dataset.availability,'available');
x.c.Arena416Quick('ghub');x.tick(1500);assert.deepStrictEqual(x.calls.slice(-2),[['catalog',0],['launch',2,2]]);
assert.equal(x.ignored.length,0);console.log('Direct NVIDIA and existing G HUB remain independent PASS');
