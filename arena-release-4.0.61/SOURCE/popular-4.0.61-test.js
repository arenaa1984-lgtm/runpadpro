const fs=require('fs'),vm=require('vm'),assert=require('assert'),path=require('path');
const theme=path.resolve(__dirname,'../payload/default/themes/01');
class E{constructor(tag){this.tag=tag;this.id='';this.className='';this.children=[];this.hidden=true;this.attrs={};this.textContent='';this.parent=null;}appendChild(x){if(x.parent)x.remove();this.children.push(x);x.parent=this;return x;}append(...xs){xs.forEach(x=>this.appendChild(x))}replaceChildren(...xs){for(let x of this.children)x.parent=null;this.children=[];this.append(...xs)}remove(){if(this.parent)this.parent.children=this.parent.children.filter(x=>x!==this);this.parent=null;}querySelectorAll(q){let out=[];for(const x of this.children){if((q==='button'&&x.tag==='button')||(q[0]==='.'&&x.className.split(' ').includes(q.slice(1))))out.push(x);out.push(...x.querySelectorAll(q));}return out;}querySelector(q){return this.querySelectorAll(q)[0]||null}matches(){return false}contains(){return false}addEventListener(k,f){(this.events||(this.events={}))[k]=f;}getAttribute(n){return this.attrs[n]||null}}
const ids=new Map(),cards=new E('div'),status=new E('span');ids.set('cards',cards);ids.set('a55StatsStatus',status);
for(const k of ['cs2','pubg','gta','rust']){const card=new E('div');card.id='card-'+k;const b=new E('button');b.attrs.onclick="return gameAction('"+k+"-manual',this)";card.appendChild(b);cards.appendChild(card);ids.set(card.id,card)}
let now=0,seq=0;const timers=new Map(),events={};
const later=(f,ms=0)=>{let id=++seq;timers.set(id,{f,at:now+ms});return id};
function tick(ms){const end=now+ms;for(;;){const next=[...timers].filter(([id,t])=>t.at<=end).sort((a,b)=>a[1].at-b[1].at)[0];if(!next)break;timers.delete(next[0]);now=next[1].at;next[1].f();}now=end}
const c={console,document:{getElementById:k=>ids.get(k),createElement:t=>new E(t)},addEventListener:(k,f)=>{events[k]=f;if(k==='load')c.init=f},getComputedStyle:()=>({display:'none'}),setTimeout:later,clearTimeout:id=>timers.delete(id)};c.window=c;vm.createContext(c);vm.runInContext(fs.readFileSync(path.join(theme,'a55-popular.js'),'utf8'),c);c.init();
const stats={days:7,reporting:4,updatedMs:1,games:[{id:'valorant',seconds:600,running:1},{id:'l4d',seconds:1500,running:2},{id:'pubg',seconds:200,running:0}]};
c.Arena55UpdateStats(stats,true);
assert.deepEqual(cards.children.map(x=>x.id),['card-popular-l4d','card-popular-valorant','card-popular-pubg','card-popular-cs2']);
assert(c.Arena55OriginalButton('gta','manual'));
assert.equal(cards.children[0].querySelector('.a57-rank').textContent,'ТОП 1');
assert.equal(cards.children[0].querySelector('.a57-time').textContent,'25 мин');
assert.equal(cards.children[3].querySelector('.a57-rank').textContent,'Рекомендуем');
assert.equal(cards.children[3].querySelector('.a57-time').textContent,'Нет данных');
assert(status.textContent.includes('ПК с данными: 4')&&status.textContent.includes('Сейчас в играх: 3'));
assert(cards.children.every(x=>x.className==='game a57-card'&&x.children.length===4));
assert.equal(cards.children[0].querySelector('.a57-art').children[0].src,'a44-l4d-header.jpg');
let clicks=[];c.Arena55OpenGame=(k,t,m)=>clicks.push([k,m]);
c.Arena57ProfileUpdate({l4d:{direct:true,club:false,personal:false},pubg:{direct:false,club:true,personal:true},valorant:{direct:true,club:true,personal:false}});
const labels=x=>x.querySelectorAll('button').map(b=>b.textContent);
assert.deepEqual(labels(cards.children[0]),['▶ Играть']);
assert.deepEqual(labels(cards.children[1]),['▶ Играть','Клубный аккаунт']);
assert.deepEqual(labels(cards.children[2]),['▶ Играть','Клубный аккаунт','Свой Steam']);
cards.children[0].querySelector('button').onclick();
cards.children[2].querySelectorAll('button')[1].onclick();
cards.children[2].querySelectorAll('button')[2].onclick();
assert.deepEqual(clicks,[['l4d','play'],['pubg','club'],['pubg','personal']]);
c.shaded=true;cards.children[0].querySelector('button').onclick();assert.equal(clicks.length,3);c.shaded=false;
c.Arena55UpdateStats({days:7,reporting:4,updatedMs:2,games:[{id:'evil',seconds:999999}]},true);assert.equal(cards.children[0].id,'card-popular-l4d');
c.Arena55UpdateStats(null,false);assert.equal(cards.children[0].id,'card-popular-l4d');assert(status.textContent.includes('последний рейтинг'));
c.Arena55UpdateStats({days:7,reporting:0,updatedMs:3,games:[]},true);assert.deepEqual(cards.children.map(x=>x.id),['card-popular-cs2','card-popular-pubg','card-popular-gta','card-popular-rust']);
assert.equal(cards.children[0].querySelector('.a57-time').textContent,'Нет данных');
c.Arena55UpdateStats(stats,true);assert.equal(cards.children[0].id,'card-popular-cs2'); // reject older snapshot
if(process.env.ARENA_CI_SOURCE_ONLY!=='1'){
 const source=fs.readFileSync(path.join(theme,'a55-popular.js'),'utf8');
 const art=JSON.parse(source.match(/const games=(\{.*?\});/)[1]);
 for(const [k,v] of Object.entries(art)){if(v[1]){assert(/-(?:hero|header)\.jpg$/.test(v[1]));assert(fs.existsSync(path.join(theme,v[1])),k);}}
}
console.log('Real ranking, clearly marked fillers and offline state, uniform cards, existing home routes, actual profile buttons, lock, stale data and landscape art PASS');

c.Arena55UpdateStats({days:7,reporting:3,updatedMs:8,games:[{id:'bf6',seconds:5000,running:1},{id:'cs16',seconds:1000,running:1},{id:'warface',seconds:1200,running:0},{id:'diablo4',seconds:2400,running:1}]},true);
assert.deepEqual(cards.children.map(x=>x.id),['card-popular-bf6','card-popular-diablo4','card-popular-warface','card-popular-cs16']);
assert(cards.children[0].querySelector('.a58-neutralText'));assert(cards.children[3].querySelector('.a57-art').children[0].src.endsWith('-cs16-header.jpg'));
console.log('New games enter actual top four with original or neutral artwork and verified action layout PASS');

// A station can remain locked and hovered for hours; update the rankings anyway.
// The lock still prevents launch actions.
c.shaded=true;cards.matches=()=>true;cards.contains=()=>true;c.document.activeElement=cards.children[0].querySelector('button');
c.Arena55UpdateStats({days:7,reporting:25,updatedMs:9,games:[{id:'roblox',seconds:9000,running:3},{id:'pubg',seconds:7000,running:3},{id:'l4d',seconds:6000,running:5},{id:'cs2',seconds:5000,running:4}]},true);
assert.deepEqual(cards.children.map(x=>x.id),['card-popular-roblox','card-popular-pubg','card-popular-l4d','card-popular-cs2']);
assert.equal(cards.children[0].querySelector('.a57-time').textContent,'2 ч 30 мин');
assert(status.textContent.includes('ПК с данными: 25')&&status.textContent.includes('Сейчас в играх: 15'));
cards.children[0].querySelector('button').onclick();assert.equal(clicks.length,3);
c.shaded=false;
const next={days:7,reporting:25,updatedMs:10,games:[{id:'gta',seconds:10000,running:4},{id:'roblox',seconds:9500,running:3}]};
c.Arena55UpdateStats(next,true);assert.equal(cards.children[0].id,'card-popular-gta'); // parked cursor and focus never freeze
cards.events.pointerdown();
const after={days:7,reporting:25,updatedMs:11,games:[{id:'rust',seconds:11000,running:4},{id:'roblox',seconds:9500,running:3}]};
c.Arena55UpdateStats(after,true);assert.equal(cards.children[0].id,'card-popular-gta');tick(750);assert.equal(cards.children[0].id,'card-popular-gta');
events.pointerup();tick(180);assert.equal(cards.children[0].id,'card-popular-rust');
c.Arena59HomeBusy=()=>true;
c.Arena55UpdateStats({...next,updatedMs:12},true);assert.equal(cards.children[0].id,'card-popular-rust');c.Arena59HomeBusy=()=>false;tick(750);assert.equal(cards.children[0].id,'card-popular-gta');
c.shaded=true;c.Arena59HomeBusy=()=>true;c.Arena55UpdateStats({...after,updatedMs:13},true);assert.equal(cards.children[0].id,'card-popular-rust');
console.log('Live locked station and parked cursor/focus refresh, while pointer press and active launch are safe PASS');

// Locking during a press must not leave the board frozen after unlocking.
c.Arena59HomeBusy=()=>false;c.shaded=false;cards.events.pointerdown();c.shaded=true;c.Arena55UpdateStats({...next,updatedMs:14},true);
c.shaded=false;c.Arena55UpdateStats({...after,updatedMs:15},true);assert.equal(cards.children[0].id,'card-popular-rust');
console.log('Lock/unlock clears abandoned pointer gesture PASS');
