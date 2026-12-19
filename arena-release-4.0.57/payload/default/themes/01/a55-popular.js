/* ARENA 4.0.57 — unified home ranking; profile-verified launch routes. */
(function(){
'use strict';
const games={"cs2":["Counter-Strike 2","a46-cs2-hero.jpg"],"pubg":["PUBG: Battlegrounds","a46-pubg-hero.jpg"],"gta":["GTA Online","a46-gta-hero.jpg"],"gta-enhanced":["GTA V Enhanced","a46-gta-enhanced-hero.jpg"],"rust":["Rust","a46-rust-hero.jpg"],"dota2":["Dota 2","a46-dota2-hero.jpg"],"valorant":["VALORANT","a48-valorant-hero.jpg"],"roblox":["Roblox","a48-roblox-hero.jpg"],"l4d":["Left 4 Dead","a47-l4d-hero.jpg"],"l4d2":["Left 4 Dead 2","a47-l4d2-hero.jpg"],"rdr2":["Red Dead Redemption 2","a47-rdr2-hero.jpg"],"mafia":["Mafia","a47-mafia-hero.jpg"],"mafia-de":["Mafia: Definitive Edition","a46-mafia-de-hero.jpg"],"back4blood":["Back 4 Blood","a46-back4blood-hero.jpg"],"blur":["Blur","a46-blur-hero.jpg"],"apex":["Apex Legends","a46-apex-hero.jpg"],"dayz":["DayZ","a46-dayz-hero.jpg"],"league":["League of Legends","a46-league-hero.jpg"],"r6":["Rainbow Six Siege","a46-r6-hero.jpg"],"deceased":["Dead by Daylight","a46-deceased-hero.jpg"],"payday2":["PAYDAY 2","a46-payday2-hero.jpg"],"dyinglight":["Dying Light","a46-dyinglight-hero.jpg"],"dyinglight2":["Dying Light 2","a46-dyinglight2-hero.jpg"],"tekken7":["Tekken 7","a46-tekken7-hero.jpg"],"tekken8":["Tekken 8","a46-tekken8-hero.jpg"],"mk11":["Mortal Kombat 11","a46-mk11-hero.jpg"],"mk1":["Mortal Kombat 1","a46-mk1-hero.jpg"],"efootball":["eFootball","a46-efootball-hero.jpg"],"nfsh":["Need for Speed Heat","a46-nfsh-hero.jpg"],"nfsu":["Need for Speed Unbound","a46-nfsu-hero.jpg"],"thefinals":["THE FINALS","a46-thefinals-hero.jpg"],"portal2":["Portal 2","a46-portal2-hero.jpg"],"garrysmod":["Garry's Mod","a46-garrysmod-hero.jpg"],"tf2":["Team Fortress 2","a46-tf2-hero.jpg"],"crossfire":["CrossFire","a48-crossfire-hero.jpg"],"wows":["World of Warships","a46-wows-hero.jpg"]};
const defaults=['cs2','pubg','gta','rust'];const originals=new Map(),created=new Map();
let cards=null,status=null,latest=null,currentIds='',online=false,timer=0,profile=null,profileSig='';
const known=k=>Object.prototype.hasOwnProperty.call(games,k);
window.Arena55KnownGame=known;
window.Arena55OriginalButton=(key,mode)=>{const card=originals.get(key);return card?Array.from(card.querySelectorAll('button')).find(b=>b.getAttribute('onclick')==="return gameAction('"+key+"-"+mode+"',this)")||null:null;};
function valid(s){return !!s&&s.days===7&&Number.isInteger(s.reporting)&&s.reporting>=0&&s.reporting<=256&&Number.isSafeInteger(s.updatedMs)&&Array.isArray(s.games)&&s.games.length<=100&&s.games.every(g=>g&&known(g.id)&&Number.isSafeInteger(g.seconds)&&g.seconds>=0&&g.seconds<=300000000&&(g.running===undefined||Number.isInteger(g.running)&&g.running>=0&&g.running<=256))&&new Set(s.games.map(g=>g.id)).size===s.games.length;}
function ranked(s){if(!valid(s))return [];return s.games.filter(g=>g.seconds>=30).slice().sort((a,b)=>b.seconds-a.seconds||a.id.localeCompare(b.id)).slice(0,4);}
function order(s){const top=ranked(s).map(g=>g.id);for(const k of defaults)if(top.length<4&&!top.includes(k))top.push(k);return top;}
function elem(tag,cls,text){let e=document.createElement(tag);if(cls)e.className=cls;if(text!==undefined)e.textContent=text;return e;}
function duration(sec){const mins=Math.max(1,Math.round(sec/60));const h=Math.floor(mins/60),m=mins%60;return h?h+' ч'+(m?' '+m+' мин':''):mins+' мин';}
function actionButton(key,mode,label,primary){const b=elem('button',primary?'a57-primary':'a57-secondary',label);b.type='button';b.title=label;b.onclick=()=>{if(!window.shaded&&window.Arena55OpenGame)window.Arena55OpenGame(key,games[key][0],mode);};return b;}
function newCard(key){
 const card=elem('div','game a57-card');card.id='card-popular-'+key;
 const meta=elem('div','a57-meta');meta.append(elem('span','a57-rank'),elem('span','a57-time'));
 const art=elem('div','a57-art');const img=elem('img');img.alt=games[key][0];img.src=games[key][1];img.draggable=false;art.appendChild(img);
 const title=elem('div','a57-title',games[key][0]);
 const actions=elem('div','a57-actions');card.append(meta,art,title,actions);created.set(key,card);return card;
}
function drawCard(key,g,i){
 const card=created.get(key)||newCard(key),rank=card.querySelector('.a57-rank'),time=card.querySelector('.a57-time');
 rank.textContent=g?'ТОП '+(i+1):'Рекомендуем';rank.className='a57-rank'+(g?' a57-ranked'+(i===0?' a57-first':''):'');
 time.textContent=g?duration(g.seconds):'Нет данных';
 const caps=profile&&profile[key],sig=JSON.stringify(caps||null);
 if(card._a57cap!==sig){
  const a=card.querySelector('.a57-actions');a.replaceChildren();
  a.appendChild(actionButton(key,'play','▶ Играть',true));
  const row=elem('div','a57-secondaryRow');
  if(caps&&caps.club)row.appendChild(actionButton(key,'club','Клубный аккаунт',false));
  if(caps&&caps.personal)row.appendChild(actionButton(key,'personal','Свой Steam',false));
  if(!row.children.length&&caps&&!caps.direct&&!caps.club)row.appendChild(elem('span','a57-info','Проверить ярлык'));
  a.appendChild(row);card._a57cap=sig;
 }
 return card;
}
function busy(){return !cards||window.shaded||cards.matches(':hover')||cards.contains(document.activeElement)||(document.getElementById('arena31Catalog')&&!document.getElementById('arena31Catalog').hidden)||(document.getElementById('modal')&&getComputedStyle(document.getElementById('modal')).display!=='none');}
function apply(){
 if(!cards||!status)return;const r=ranked(latest),ids=order(latest),sig=ids.join(',');
 status.textContent=latest?(online?'ПК с данными: '+latest.reporting+' · Сейчас в играх: '+latest.games.reduce((n,g)=>n+(g.running||0),0):'Нет связи · последний рейтинг'):(online?'Сбор статистики…':'Статистика пока недоступна');
 if(busy()){clearTimeout(timer);timer=setTimeout(apply,2000);return;}
 const nodes=ids.map((key,i)=>drawCard(key,r.find(g=>g.id===key),i));
 if(sig!==currentIds){cards.replaceChildren(...nodes);currentIds=sig;}
}
window.Arena55UpdateStats=(s,connected)=>{online=!!connected;if(valid(s)&&(!latest||s.updatedMs>=latest.updatedMs))latest=s;apply();};
window.Arena57ProfileUpdate=p=>{const sig=JSON.stringify(p||null);if(profileSig===sig)return;profileSig=sig;profile=p;apply();};
window.addEventListener('load',()=>{cards=document.getElementById('cards');status=document.getElementById('a55StatsStatus');if(!cards||!status)return;for(const k of defaults){const e=document.getElementById('card-'+k);if(e)originals.set(k,e);}if(originals.size!==4){cards=null;return;}cards.addEventListener('mouseleave',apply);apply();});
})();
