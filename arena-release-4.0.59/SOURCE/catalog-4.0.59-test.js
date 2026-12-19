const fs=require('fs'),vm=require('vm'),assert=require('assert'),path=require('path');
const theme=path.resolve(__dirname,'../payload/default/themes/01');
class El{
 constructor(tag='div'){this.tag=tag;this.children=[];this.style={};this.dataset={};this.hidden=false;this.textContent='';this.value='';this.className='';this.attrs={};this.classList={add(){},remove(){},contains(){return false},toggle(){}};this.scrollTop=0;}
 get firstChild(){return this.children[0]||null;}
 appendChild(x){this.children.push(x);return x;} append(...xs){this.children.push(...xs);} replaceChildren(...xs){this.children=xs;}removeChild(x){this.children.splice(this.children.indexOf(x),1);}
 querySelector(sel){return this.querySelectorAll(sel)[0]||null;}
 querySelectorAll(sel){const all=this.children.flatMap(c=>[c,...c.querySelectorAll(sel==='button'?'*':sel)]);return sel==='button'?this.children.flatMap(c=>[...(c.tag==='button'?[c]:[]),...c.querySelectorAll('button')]):sel[0]==='.'?all.filter(x=>x.className.split(' ').includes(sel.slice(1))):sel==='*'?all:[];}
 setAttribute(k,v){this.attrs[k]=v;}getAttribute(k){return this.attrs[k];}addEventListener(){}
 click(){if(this.onclick)this.onclick();}
}
function setup(){
 const names=['Игры По Сети','OnLinE Игры','Интернет','⚡ Выбор / Интернета (RED ROOM)','Internet Selection'];
 const map=new Map();const get=id=>{if(!map.has(id)){if(id==='a419GHubNotice'||id==='a59HomeChoices')return c.document.body.children.find(x=>x.id===id)||null;map.set(id,new El());}return map.get(id);};
 const calls=[];const b={getNumSheets:names.length,getSheetName:i=>names[i],getMachineDesc:'PC',getMachineLoc:'Red',isPageShaded:false,setSheetActive:(i,on)=>calls.push(['native',i,on]),doShellExec:x=>calls.push(['action',x]),catalog:i=>calls.push(['catalog',i]),launch:(e,i)=>calls.push(['launch',e,i])};
 const home=['gta-manual','gta-personal','gta-quick','cs2-manual','cs2-personal'].map(cmd=>{let e=new El('button');e.setAttribute('onclick',"return gameAction('"+cmd+"',this)");e.onclick=()=>calls.push(['home',cmd]);return e;});
 let time=0,seq=0,timers=new Map();
 const setTimeout=(fn,ms=0)=>{const id=++seq;timers.set(id,{fn,at:time+ms});return id;};
 const clearTimeout=id=>timers.delete(id);
 function tick(ms){let end=time+ms;for(;;){const next=[...timers.entries()].filter(([id,t])=>t.at<=end).sort((a,b)=>a[1].at-b[1].at)[0];if(!next)break;timers.delete(next[0]);time=next[1].at;next[1].fn();}time=end;}
 const c={console,document:{getElementById:get,createElement:t=>new El(t),querySelectorAll:s=>s==='#cards button'?home:[],addEventListener(){},body:new El(),documentElement:{clientWidth:1920,clientHeight:1080}},arenaBridge:b,external:b,performance:{now:()=>10000},setTimeout,clearTimeout,setInterval(){},alert:msg=>{throw Error(msg)},addEventListener(){}};
 c.window=c;c.calls=calls;c.get=get;vm.createContext(c);
 vm.runInContext(fs.readFileSync(path.join(theme,'a30.js'),'utf8'),c);
 const js=fs.readFileSync(path.join(theme,'a31-catalog.js'),'utf8').replace(' function launchItem(id){',' window._test={searchChanged,render,launchItem,choose,topStartProbe,artKey,items:()=>items,active:()=>active,awaiting:()=>awaiting};function launchItem(id){');
 vm.runInContext(js,c);
 function txt(e){return [e.textContent,...e.children.map(txt)].join(' ');}
 return {c,get,calls,tick,txt};
}
function labels(get){return get('a31Tabs').children.map(b=>b.textContent);}
function actions(get){return get('a43Preview').querySelectorAll('button');}
function label(b){return b.children[1]?.children[0]?.textContent||'';}
let {c,get,calls,tick,txt}=setup();
c.sections('all');
assert.deepStrictEqual(labels(get),['Все разделы','Игры по сети','Онлайн-игры','Интернет']);
assert.equal(get('a51Sections').children.length,3);
assert.equal(get('a51Sections').hidden,false);
assert.equal(get('a51Library').hidden,true);
assert.equal(get('a51Scope').textContent,'По всем разделам');
assert(!calls.length);
get('a51Sections').children[1].onclick();
assert.deepStrictEqual(calls.at(-1),['catalog',1]);
c.Arena31Message({catalog:true,epoch:90,items:[{id:7,name:'Grand Theft Auto V',group:'По сети',club:true},{id:8,name:'Steam',group:'Онлайн',club:false},{id:9,name:'FACEIT AC',group:'Онлайн',club:false},{id:10,name:'Выбор интернета',group:'',club:false}]});
assert.equal(get('a51Library').hidden,false);
assert.equal(get('a31Grid').children.length,3);
assert.equal(get('a31Title').textContent,'Онлайн-игры');
assert.equal(get('a51Scope').textContent,'В этом разделе');
const game=c._test.items().find(x=>x.id===7);c._test.choose(game);
assert.deepStrictEqual(actions(get).map(label),['Клубный аккаунт','Свой Steam']);
assert(!txt(get('a43Preview')).includes('Быстрый запуск'));
actions(get)[0].onclick();
assert.deepStrictEqual(calls.at(-1),['launch',90,7]);
c.Arena31Message({launched:true});tick(710);
assert.deepStrictEqual(calls.at(-1),['catalog',1]);
c.Arena31Message({catalog:true,epoch:91,items:[{id:7,name:'Grand Theft Auto V',group:'По сети',club:true},{id:8,name:'Steam',group:'Онлайн',club:false},{id:9,name:'FACEIT AC',group:'Онлайн',club:false}]});
c._test.choose(c._test.items().find(x=>x.id===8));
assert.deepStrictEqual(actions(get).map(label),['Запустить']);
c._test.choose(c._test.items().find(x=>x.id===7));actions(get)[1].onclick();
assert.deepStrictEqual(calls.at(-1),['home','gta-personal']);assert(get('arena31Catalog').hidden);
console.log('Overview cards, provider exclusion, existing account commands and app labels PASS');
({c,get,calls,tick,txt}=setup());c.sections('all');
get('a31Search').value='Steam';c._test.searchChanged();tick(250);
assert.deepStrictEqual(calls.at(-1),['catalog',0]);
c.Arena31Message({catalog:true,epoch:100,items:[{id:1,name:'CS2',group:'Игры',club:false}]});tick(650);
assert.deepStrictEqual(calls.at(-1),['catalog',1]);
c.Arena31Message({catalog:true,epoch:101,items:[{id:7,name:'Steam',group:'Онлайн',club:false},{id:8,name:'Выбор интернета',group:'',club:false}]});tick(650);
assert.deepStrictEqual(calls.at(-1),['catalog',2]);
c.Arena31Message({catalog:true,epoch:102,items:[{id:1,name:'Firefox',group:'Интернет',club:false}]});tick(650);
assert.equal(get('a31Grid').children.length,1);assert.equal(get('a31Grid').children[0].title,'Steam');
assert.equal(get('a31Note').textContent,'Найдено: 1');
assert.deepStrictEqual(actions(get).map(label),['Запустить']);
actions(get)[0].onclick();tick(650);
assert.deepStrictEqual(calls.at(-1),['catalog',1]);
c.Arena31Message({catalog:true,epoch:999,items:[{id:7,name:'Steam',group:'Онлайн',club:false}]});tick(650);
assert.deepStrictEqual(calls.at(-1),['launch',999,7]);
c.Arena31Message({launched:true});
assert(!c._test.awaiting());
actions(get)[0].onclick();tick(650);
assert.deepStrictEqual(calls.at(-1),['catalog',1]);
// Changed shortcut or stale list cannot start a different shortcut.
c.Arena31Message({catalog:true,epoch:1000,items:[{id:7,name:'Different program',group:'Онлайн',club:false}]});tick(650);
assert.deepStrictEqual(calls.at(-1),['catalog',1]);
assert(!c._test.awaiting());
get('a31Search').value='';c._test.searchChanged();
assert.equal(get('a51Sections').hidden,false);
assert.deepStrictEqual(calls.filter(x=>x[0]==='catalog').map(x=>x[1]),[0,1,2,1,1]);
console.log('Global search uses all normal sheets, fresh native epoch, rejects changed shortcuts PASS');
// Ensure all referenced category images exist and no quick buttons were added to catalog.
if(process.env.ARENA_CI_SOURCE_ONLY!=='1')for(const name of ['a46-cs16-hero.jpg','a48-valorant-hero.jpg','a48-firefox-hero.jpg','a47-rdr2-hero.jpg','a48-steam-hero.jpg','a45-generic-0.jpg'])assert(fs.existsSync(path.join(theme,name)),name);
const html=fs.readFileSync(path.join(theme,'a30.html'),'utf8');
assert(html.includes("gameAction('gta-quick',this)"));assert(html.includes('a31-catalog.js?v=4059'));assert(html.includes('a43-library.css?v=4045'));
console.log('Category art, versioned UI and unchanged home quick launch PASS');
({c,get,calls,tick,txt}=setup());
c.ArenaTopNav('all');
assert.equal(get('a52NavAll').className,'selected');assert.equal(get('a51Sections').children.length,3);
c.ArenaTopNav('home');
assert.equal(get('a52NavHome').className,'selected');assert.equal(get('arena31Catalog').hidden,true);
c.ArenaTopNav('online');
assert.deepStrictEqual(calls.at(-1),['catalog',1]);assert.equal(get('a52NavOnline').className,'selected');
c.Arena31Message({catalog:true,epoch:888,items:[{id:21,name:'Steam',group:'Онлайн',club:false}]});
c.ArenaTopNav('network');
assert.equal(get('arenaNetworkNav').className,'selected');assert.equal(get('networkPanel').style.display,'block');
c.closePanel();assert.equal(get('a52NavOnline').className,'selected');
c.ArenaTopNav('home');assert.equal(get('a52NavHome').className,'selected');
console.log('Top nav opens all sections, online, home, network and restores active tab PASS');

({c,get,calls,tick,txt}=setup());c.sections('all');get('a51Sections').children[0].onclick();
const extra=[
{id:1,name:'Left 4 Dead',group:'По сети',club:true},
{id:2,name:'Left 4 Dead 2',group:'По сети',club:true},
{id:3,name:'Back 4 blood',group:'По сети',club:true},
{id:4,name:'Counter Strike 1.6',group:'По сети',club:false},
{id:5,name:'Red Dead Redemption 2',group:'По сети',club:true},
{id:6,name:'Mafia',group:'По сети',club:true},
{id:7,name:'Roblox',group:'Онлайн',club:false},
{id:8,name:'War Face',group:'Онлайн',club:false},
{id:9,name:'Discord',group:'Онлайн',club:false},
{id:10,name:'Unknown Steam game',group:'Steam',club:true},
{id:11,name:'Left 4 Dead 2 (Свой Steam)',group:'По сети',club:false},
{id:12,name:'VALORANT',group:'Онлайн',club:false},
{id:13,name:'TeamSpeak 3',group:'Онлайн',club:false},
{id:14,name:'Blur',group:'По сети',club:false},
{id:15,name:'Counter-Strike: Source',group:'По сети',club:false},
{id:16,name:'Counter-Strike 2',group:'По сети',club:false},
{id:17,name:'Left 4 Dead 2',group:'По сети',club:false}
];
c.Arena31Message({catalog:true,epoch:43,items:extra});
for(const id of [1,2,3,5,6,10,11]){
 c._test.choose(c._test.items().find(x=>x.id===id));
 assert.deepStrictEqual(actions(get).map(label),['Клубный аккаунт','Свой Steam'],'id='+id);
 assert(!actions(get)[0].disabled);assert(!actions(get)[1].disabled);
}
for(const id of [4,14,15,16]){
 c._test.choose(c._test.items().find(x=>x.id===id));assert.deepStrictEqual(actions(get).map(label),['Играть'],'ordinary '+id);assert(!actions(get)[0].disabled);assert(!txt(get('a43Preview')).includes('Клубный аккаунт не настроен'));
}
c._test.choose(c._test.items().find(x=>x.id===17));assert.deepStrictEqual(actions(get).map(label),['Играть','Клубный аккаунт']);
for(const id of [7,8,12]){
 c._test.choose(c._test.items().find(x=>x.id===id));assert.deepStrictEqual(actions(get).map(label),['Играть']);
}
for(const id of [9,13]){
 c._test.choose(c._test.items().find(x=>x.id===id));assert.deepStrictEqual(actions(get).map(label),['Запустить']);
}
c._test.choose(c._test.items().find(x=>x.id===11));actions(get)[0].onclick();
assert.deepStrictEqual(calls.at(-1),['launch',43,2]);
c.Arena31Message({launched:true});tick(710);c.Arena31Message({catalog:true,epoch:44,items:extra});
c._test.choose(c._test.items().find(x=>x.id===3));actions(get)[1].onclick();
assert.deepStrictEqual(calls.at(-1),['action','arena2:steam']);assert(get('arena31Catalog').hidden);
console.log('Extended Steam game account choices, paired native license, ordinary local shortcuts, ordinary apps and safe personal Steam action PASS');

({c,get,calls,tick,txt}=setup());c.sections('all');
const post=get('a51Sections').children;
assert.equal(post.length,3);
assert.deepStrictEqual(post.map(node=>node.children[0].children[0].src),['a45-cs16-cover.jpg','a48-valorant-cover.jpg','a48-firefox-hero.jpg']);
assert(post.every(node=>node.children[0].style.backgroundImage===undefined));
assert(post[0].className.includes('a45-poster-network'));
assert(post[1].children[1].children[0].className.includes('a45-icon-online'));
const css=fs.readFileSync(path.join(theme,'a43-library.css'),'utf8');
assert(css.includes('.a51-sectionArt:before{content:none}'));
assert(css.includes('object-fit:cover;object-position:center 36%'));
assert(css.includes('position:absolute;inset:0;display:block;width:100%;height:100%'));
console.log('Approved original poster art, full-height overlay, no duplicated background, preserved category behavior PASS');
// Verify actual direct launch to the selected authorized native shortcut, not Steam or a home tile.
({c,get,calls,tick,txt}=setup());c.sections('all');get('a51Sections').children[0].onclick();
const ordinary=[{id:19,name:'Counter-Strike 1.6',group:'По сети',club:false},{id:20,name:'Blur',group:'По сети',club:false},{id:21,name:'Counter-Strike 2',group:'По сети',club:false}];
c.Arena31Message({catalog:true,epoch:56,items:ordinary});for(const id of [19,20,21]){c._test.choose(c._test.items().find(x=>x.id===id));assert.deepStrictEqual(actions(get).map(label),['Играть']);actions(get)[0].onclick();assert.deepStrictEqual(calls.at(-1),['launch',56,id]);c.Arena31Message({launched:true});tick(710);c.Arena31Message({catalog:true,epoch:56,items:ordinary});}assert(!calls.some(x=>x[0]==='action'||x[0]==='home'));console.log('RED ROOM: CS 1.6, Blur and CS2 ordinary shortcuts launch directly, even if a home tile exists PASS');
// A personally configured Steam sibling remains an explicit choice and uses its own native shortcut.
({c,get,calls,tick,txt}=setup());c.sections('all');get('a51Sections').children[0].onclick();c.Arena31Message({catalog:true,epoch:57,items:[{id:30,name:'Left 4 Dead 2',group:'По сети',club:true},{id:31,name:'Left 4 Dead 2 (Свой Steam)',group:'По сети',club:false}]});c._test.choose(c._test.items().find(x=>x.id===31));assert.deepStrictEqual(actions(get).map(label),['Клубный аккаунт','Свой Steam']);actions(get)[1].onclick();assert.deepStrictEqual(calls.at(-1),['launch',57,31]);console.log('Explicit personal Steam sibling preserves both options and starts the configured shortcut PASS');

// Homepage actions must never navigate; only native profile IDs can be launched.
function homeSetup(keys){const t=setup();t.get('arena31Catalog').hidden=true;t.c.Arena55KnownGame=k=>keys.includes(k);return t;}
function scan(c,tick,sets){for(let i=0;i<sets.length;i++){tick(650);c.Arena31Message({catalog:true,epoch:10+i,items:sets[i]});}}
function notice(get){return get('a419GHubNotice').querySelector('.a419-gh-detail').textContent;}
({c,get,calls,tick,txt}=homeSetup(['roblox','l4d','pubg']));
let caps;c.Arena57ProfileUpdate=p=>caps=p;
c.Arena55OpenGame('roblox','Roblox','play');
const roblox={id:7,name:'Roblox Player',group:'Онлайн',club:false}, l4d={id:3,name:'Left 4 Dead',group:'Сеть',club:true};
scan(c,tick,[[l4d],[roblox],[]]);
assert(caps.roblox.direct&&caps.l4d.club&&caps.l4d.personal);
assert(get('arena31Catalog').hidden);tick(650);assert.deepStrictEqual(calls.at(-1),['catalog',1]);
c.Arena31Message({catalog:true,epoch:41,items:[roblox]});tick(650);
assert.deepStrictEqual(calls.at(-1),['launch',41,7]);c.Arena31Message({launched:true});assert(get('arena31Catalog').hidden);
c.Arena55OpenGame('l4d','Left 4 Dead','club');tick(650);
assert.deepStrictEqual(calls.at(-1),['catalog',0]); // cache, one fresh native query
c.Arena31Message({catalog:true,epoch:42,items:[l4d]});tick(650);
assert.deepStrictEqual(calls.at(-1),['launch',42,3]);c.Arena31Message({launched:true});assert(get('arena31Catalog').hidden);
c.Arena55OpenGame('l4d','Left 4 Dead','play');tick(650);c.Arena31Message({catalog:true,epoch:43,items:[l4d]});tick(650);assert.deepStrictEqual(calls.at(-1),['launch',43,3]);c.Arena31Message({launched:true});
c.Arena55OpenGame('l4d','Left 4 Dead','personal');tick(650);c.Arena31Message({catalog:true,epoch:44,items:[l4d]});tick(650);assert.deepStrictEqual(calls.at(-1),['action','arena2:steam']);assert(get('arena31Catalog').hidden);
console.log('TOP4: Roblox direct, L4D club/play and personal Steam without library; verified cached native shortcut PASS');

({c,get,calls,tick,txt}=homeSetup(['l4d']));
c.Arena55OpenGame('l4d','Left 4 Dead','club');scan(c,tick,[[{id:5,name:'Left 4 Dead',club:false}],[],[]]);
assert(!calls.some(x=>x[0]==='launch'));assert(notice(get).includes('не настроен'));assert(get('arena31Catalog').hidden);
({c,get,calls,tick,txt}=homeSetup(['roblox']));
c.Arena55OpenGame('roblox','Roblox','play');scan(c,tick,[[],[],[]]);
assert(notice(get).includes('нет разрешённого ярлыка'));assert(get('arena31Catalog').hidden);
({c,get,calls,tick,txt}=homeSetup(['roblox']));c.Arena55OpenGame('roblox','Roblox','play');scan(c,tick,[[],[roblox],[]]);tick(650);
c.Arena31Message({catalog:true,epoch:99,items:[{...roblox,name:'Another game'}]});tick(650);
assert(!calls.some(x=>x[0]==='launch'));assert(notice(get).includes('изменился'));
({c,get,calls,tick,txt}=homeSetup(['roblox']));c.Arena55OpenGame('roblox','Roblox','play');scan(c,tick,[[],[roblox],[]]);tick(650);c.Arena31Message({catalog:true,epoch:100,items:[roblox]});c.shaded=true;tick(650);assert(!calls.some(x=>x[0]==='launch'));
({c,get,calls,tick,txt}=homeSetup(['roblox']));c.Arena55OpenGame('roblox','Roblox','play');scan(c,tick,[[],[roblox],[]]);tick(650);c.Arena31Message({catalog:true,epoch:101,items:[roblox]});tick(650);c.Arena31Message({launched:false});assert(notice(get).includes('отклонил'));
({c,get,calls,tick,txt}=homeSetup(['roblox']));c.Arena55OpenGame('roblox','Roblox','play');tick(3650);assert(notice(get).includes('не ответил'));assert(get('arena31Catalog').hidden);
console.log('Home: absent licence/shortcut, changed native ID, lock, native rejection and timeout PASS');

({c,get,calls,tick,txt}=homeSetup(['l4d','pubg','roblox']));let scanned;
c.Arena57ProfileUpdate=p=>scanned=p;c._test.topStartProbe();tick(650);
assert.deepStrictEqual(calls.at(-1),['catalog',0]);
c.Arena31Message({catalog:true,epoch:41,items:[{id:5,name:'Left 4 Dead',club:false}]});tick(650);
c.Arena31Message({catalog:true,epoch:42,items:[{id:6,name:'PUBG',club:true},roblox]});tick(650);
c.Arena31Message({catalog:true,epoch:43,native:true});
assert(scanned.l4d.direct&&!scanned.l4d.club&&scanned.pubg.club&&scanned.pubg.personal);
assert(!calls.some(x=>x[0]==='launch'));
c.Arena55OpenGame('roblox','Roblox','play');tick(650);assert.deepStrictEqual(calls.at(-1),['catalog',1]);c.Arena31Message({catalog:true,epoch:44,items:[roblox]});tick(650);assert.deepStrictEqual(calls.at(-1),['launch',44,7]);
console.log('Background profile cache and single fresh verification PASS');

({c,get,calls,tick,txt}=homeSetup(['tanks']));
for(const [name,id] of Object.entries({'Counter-Strike 1.6':'cs16','Counter-Strike: Source':'cssource','Warface':'warface','Мир танков':'lesta','World of Tanks EU':'wot','Battlefield 6':'bf6','Warcraft III Reforged':'warcraft3','Overwatch 2':'overwatch','Diablo IV':'diablo4','StarCraft II':'starcraft2','PUBG Mobile':'pubgmobile','Minecraft Java':'minecraft','Call of Duty: Warzone':'cod','Fortnite':'fortnite'})){assert.equal(c._test.artKey({name}),id,name)}
const eu={id:1,name:'World of Tanks EU',club:false},ru={id:2,name:'Мир танков',club:false};
c.Arena55OpenGame('tanks','World of Tanks / Мир танков','play');scan(c,tick,[[eu,ru],[],[]]);
assert(get('arena31Catalog').hidden);const chooser=get('a59HomeChoices');assert(chooser&&!chooser.hidden);assert(!calls.some(x=>x[0]==='launch'));
assert(txt(chooser).includes('Мир танков'));chooser.querySelectorAll('.a59-choose-item')[1].onclick();tick(650);c.Arena31Message({catalog:true,epoch:55,items:[eu,ru]});tick(650);assert.deepStrictEqual(calls.at(-1),['launch',55,2]);assert(chooser.hidden&&get('arena31Catalog').hidden);
console.log('Ambiguous native shortcuts choose on homepage without opening catalogue PASS');
