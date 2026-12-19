/* ARENA 4.0 — read-only local snapshot of authenticated LAN configuration. */
(function(){'use strict';
const neutral={title:'ARENA 5×5',subtitle:'ИГРАЙ В СВОЁМ РИТМЕ',price:'',hours:'',color:'blue',art:'a22-logo.jpg',room:'all',mode:'text'};
const builtins=['a37-green.jpg','a37-red.jpg','a37-blue.jpg','a40-room-green.jpg','a40-room-red.jpg','a40-room-blue.jpg','a22-logo.jpg'];
let anchor=null,settings=null,lastTick='',lastSeen=0,online=false,ready=false,viewKey='',current=[],idx=-1,next=0,delay=12000,fetching=false,hovered=false,fadeTimer=0;
// ARENA 4.0.44 — a loaded image is committed atomically; the last visible slide stays underneath.
let slideTicket=0,loadingSlide=false,cursor=-1,needsRetry=false,preloaded=null,lastCachedJson='',staging=null,paintedStage=null;
const cacheKey='arena44-advert-settings-v1';
const $=x=>document.getElementById(x),mono=()=>performance.now();
function now(){return anchor&&mono()-anchor.received<86400000?anchor.ms+mono()-anchor.received:null}
function localDate(t){return new Date(t+18000000)}
function room(){try{let l=String(window.arenaBridge.getMachineLoc||'')+' '+String(window.arenaBridge.getMachineDesc||'');if(/red|красн|\brr\b/i.test(l))return 'red';if(/blue|син|\bbr\b/i.test(l))return 'blue';if(/green|зел[её]н|\bgr\b/i.test(l))return 'green';if(/общ|main|standard|общий/i.test(l))return 'main'}catch(e){}return ''}
function artOK(s){return builtins.includes(s)||/^a40-[a-f0-9]{64}\.(?:jpg|gif)$/.test(s)}
function bannerOK(b){return b&&['green','red','blue'].includes(b.color)&&['text','image'].includes(b.mode)&&['all','green','red','blue','main'].includes(b.room)&&artOK(b.art)&&['title','subtitle','price','hours'].every(k=>typeof b[k]==='string'&&b[k].length<=100)}
function mins(s){if(typeof s!=='string'||!/^([01]\d|2[0-3]):[0-5]\d$/.test(s))return -1;return Number(s.slice(0,2))*60+Number(s.slice(3))}
function settingsOK(s){return s&&Number.isSafeInteger(s.revision)&&Number.isInteger(s.seconds)&&s.seconds>=5&&s.seconds<=120&&Array.isArray(s.periods)&&s.periods.length===3&&s.periods.every(p=>p&&mins(p.start)>=0&&Array.isArray(p.banners)&&p.banners.length<=12&&p.banners.every(bannerOK))&&new Set(s.periods.map(p=>mins(p.start))).size===3}
// Persist the validated advertising schedule (no account data, rules, credentials or clock state).
// The native WebView2 profile has a persistent per-user directory. Local files are already
// downloaded and hash-verified by the existing ARENA-CLIENT agent before it publishes settings.
function rememberAds(value){
 if(!settingsOK(value))return;
 settings=value;
 try{
  const json=JSON.stringify({revision:value.revision,seconds:value.seconds,periods:value.periods.map(p=>({start:p.start,banners:p.banners.map(b=>({title:b.title,subtitle:b.subtitle,price:b.price,hours:b.hours,color:b.color,art:b.art,room:b.room,mode:b.mode}))}))});
  if(json.length<=131072&&json!==lastCachedJson){window.localStorage.setItem(cacheKey,json);lastCachedJson=json;}
 }catch(e){} // storage unavailable: retain the valid schedule in memory
}
function restoreAds(){
 try{const json=window.localStorage.getItem(cacheKey);if(!json||json.length>131072)return;const value=JSON.parse(json);if(settingsOK(value)){settings=value;lastCachedJson=json;}}catch(e){}
}
function choose(t){
 if(!settings)return {key:'neutral',banners:[neutral],seconds:12};
 // Offline advertisement scheduling uses Windows' clock only when server time is unavailable.
 // The displayed server clock is intentionally NOT synchronized from this fallback.
 let d=localDate(t===null?Date.now():t),m=d.getUTCHours()*60+d.getUTCMinutes(),periods=settings.periods.slice().sort((a,b)=>mins(a.start)-mins(b.start)),p=periods.filter(x=>mins(x.start)<=m).pop()||periods[periods.length-1];
 let r=room(),a=p.banners.filter(b=>b.room==='all'||b.room===r);
 return {key:settings.revision+'|'+p.start+'|'+r+'|'+settings.seconds+'|'+JSON.stringify(a),banners:a.length?a:[neutral],seconds:settings.seconds}
}
function node(tag,cls,text){let e=document.createElement(tag);if(cls)e.className=cls;if(text!==undefined)e.textContent=text;return e}
// Preload the exact element that will be attached to the scene. Never replace the
// visible banner while the resource is still loading or decoding.
function loadArt(art){
 return new Promise(resolve=>{
  if(!artOK(art)){resolve(null);return;}
  const img=node('img');img.draggable=false;let done=false;
  const finish=ok=>{if(done)return;done=true;clearTimeout(timer);img.onload=null;img.onerror=null;resolve(ok&&img.naturalWidth>0?img:null)};
  const timer=setTimeout(()=>finish(false),8000);
  img.onerror=()=>finish(false);
  img.onload=()=>{if(!img.naturalWidth){finish(false);return;}if(typeof img.decode==='function'){try{img.decode().then(()=>finish(true),()=>finish(img.complete&&img.naturalWidth>0));}catch(e){finish(img.complete&&img.naturalWidth>0);}}else finish(true)};
  img.src=art;
 });
}
function queueArt(n){
 if(current.length<1)return;
 const b=current[((n%current.length)+current.length)%current.length];
 if(!preloaded||preloaded.art!==b.art)preloaded={art:b.art,promise:loadArt(b.art)};
}
function takeArt(art){
 const saved=preloaded;preloaded=null;
 return saved&&saved.art===art?saved.promise:loadArt(art);
}
function stage(b,img){
 const isGif=/\.gif$/i.test(b.art);
 const e=node('div','a37-stage a37-'+b.color+' a40-'+b.mode+(isGif?' a44-gif':''));
 const bg=node('div','a37-back');bg.setAttribute('aria-hidden','true');e.append(bg);
 let frame=node('div','a37-frame');img.alt=b.title;img.draggable=false;frame.append(img,node('div','a37-shine'));
 if(b.mode==='text'){let copy=node('div','a37-copy'),brand=node('div','a37-brand','ARENA ');brand.append(node('b','','5×5'));copy.append(brand,node('div','a37-room',b.title),node('div','a37-kicker',b.subtitle));if(b.price){let price=node('div','a37-price',b.price+' ');price.append(node('span','','₸'));copy.append(price)}if(b.hours)copy.append(node('div','a37-time',b.hours));e.append(copy)}e.append(frame);return e
}
// ARENA 4.0.45 — no opacity fade, scale animation or second blurred image.
// Keep the last actually displayed stage in place until a decoded new element
// has been attached and had time to settle in the WebView compositor.
function cancelStaging(){
 if(staging)staging.cancel();
}
function commitStage(b,img,ticket){
 const panel=$('slide0'),incoming=stage(b,img),previous=(paintedStage&&paintedStage.parentNode===panel)?paintedStage:panel.lastElementChild;
 clearTimeout(fadeTimer);
 for(const child of Array.from(panel.children))if(child!==previous)child.remove();
 if(previous){
  previous.classList.remove('a413-enter');previous.style.position='absolute';previous.style.inset='0';previous.style.zIndex='2';
  previous.setAttribute('aria-hidden','false');
 }
 incoming.classList.add('a45-pending');incoming.style.zIndex='1';incoming.setAttribute('aria-hidden','true');
 panel.append(incoming);panel.style.display='block';panel.style.opacity='1';panel.style.filter='';panel._anim=(panel._anim||0)+1;
 return new Promise(resolve=>{
  let done=false,settleTimer=0,watchdog=0;
  const finish=ok=>{
   if(done)return;done=true;clearTimeout(settleTimer);clearTimeout(watchdog);staging=null;
   if(!ok||ticket!==slideTicket||incoming.parentNode!==panel){
    if(incoming.parentNode===panel)incoming.remove();resolve(false);return;
   }
   // Both elements are attached. Switch stacking order without any transparent frame.
   incoming.classList.remove('a45-pending');incoming.style.zIndex='3';incoming.setAttribute('aria-hidden','false');
   if(previous){previous.style.zIndex='1';previous.setAttribute('aria-hidden','true');}
   paintedStage=incoming;
   if(previous)fadeTimer=setTimeout(()=>{if(previous.parentNode===panel&&paintedStage!==previous)previous.remove();},1100);
   resolve(true);
  };
  staging={cancel:()=>finish(false)};
  // Two animation frames and a short warm-up when visible; bounded fallback for hidden windows.
  if(typeof window.requestAnimationFrame==='function'&&!document.hidden){
   window.requestAnimationFrame(()=>{if(!done)window.requestAnimationFrame(()=>{if(!done)settleTimer=setTimeout(()=>finish(true),250);});});
   watchdog=setTimeout(()=>finish(true),700);
  }else settleTimer=setTimeout(()=>finish(true),250);
 });
}
function markDot(n){
 Array.from($('dots').children).forEach((b,j)=>{b.className=j===n?'current':'';b.setAttribute('aria-pressed',String(j===n))});
}
function display(n){
 if(!ready||!current.length)return false;
 const requested=((n%current.length)+current.length)%current.length,b=current[requested],ticket=++slideTicket;cancelStaging();
 cursor=requested;loadingSlide=true;needsRetry=false;
 takeArt(b.art).then(async img=>{
  if(ticket!==slideTicket)return;
  if(!img){
   // A missing/corrupt/slow resource must not replace a good visible banner.
   // If no dynamic banner has ever loaded, try the bundled neutral fallback.
   const visible=paintedStage||$('slide0').lastElementChild;
   if(!visible||!visible.classList.contains('a37-stage')){
    const safe=await loadArt(neutral.art);
    if(ticket!==slideTicket)return;
    if(safe){await commitStage(neutral,safe,ticket);if(ticket!==slideTicket)return;}
   }
   loadingSlide=false;needsRetry=true;next=mono()+Math.min(delay,5000);
   if(current.length>1)queueArt(requested+1);
   return;
  }
  const shown=await commitStage(b,img,ticket);if(!shown||ticket!==slideTicket)return;idx=requested;slide=idx;markDot(idx);
  loadingSlide=false;next=mono()+delay;
  if(current.length>1)queueArt(idx+1);
 });
 return false
}
function render(force){
 let v=choose(now());if(!force&&v.key===viewKey)return;
 viewKey=v.key;current=v.banners;delay=v.seconds*1000;cursor=-1;idx=-1;preloaded=null;
 let dots=$('dots');dots.replaceChildren();dots.hidden=current.length<=1;$('promo').classList.toggle('a413-single',current.length<=1);
 if(current.length>1)current.forEach((b,j)=>{let dot=node('button');dot.type='button';dot.title=b.title;dot.setAttribute('aria-label','Реклама '+(j+1)+' из '+current.length+': '+b.title);dot.onclick=()=>display(j);dots.append(dot)});
 display(0)
}
window.clock=function(){let t=now(),time=$('time'),date=$('date');if(!time||!date)return;if(t===null){time.textContent='--:--';date.textContent='Время сервера';time.title='Ожидаем синхронизацию с сервером ARENA';return}let d=localDate(t),m=['янв','фев','мар','апр','май','июн','июл','авг','сен','окт','ноя','дек'];time.textContent=two(d.getUTCHours())+':'+two(d.getUTCMinutes());date.textContent=d.getUTCDate()+' '+m[d.getUTCMonth()];time.title=online&&mono()-lastSeen<5000?'Время ARENA · UTC+5':'Время ARENA · автономный отсчёт'};
async function read(){
 if(fetching)return;fetching=true;let timeout;
 try{
  let text=await Promise.race([(async()=>{const res=await fetch('a40-live.json?v='+Math.floor(mono()),{cache:'no-store'});if(!res.ok)throw Error('snapshot unavailable');return await res.text()})(),new Promise((_,reject)=>{timeout=setTimeout(()=>reject(Error('snapshot timeout')),4000)})]);
  if(text.length>131072)return;let s=JSON.parse(text);if(typeof s.tick!=='string'||s.tick.length>80)return;
  // A first snapshot may be stale: use valid ads for offline fallback, but wait for
  // an advancing tick before trusting the clock, ISP, or online status.
  if(!lastTick){lastTick=s.tick;if(s.synced===true&&settingsOK(s.settings)){rememberAds(s.settings);render(false);}return}
  if(s.tick===lastTick)return;
  lastTick=s.tick;lastSeen=mono();updateISP(s.isp);online=s.online===true;
  if(typeof window.Arena55UpdateStats==='function')window.Arena55UpdateStats(s.stats,online);
  if(s.synced===true&&Number.isSafeInteger(s.nowMs)&&s.nowMs>1700000000000&&s.nowMs<4102444800000&&settingsOK(s.settings)){
   anchor={ms:s.nowMs,received:mono()};rememberAds(s.settings);renderRules(s.settings.rules,online);
  }else if(s.synced===false){
   anchor=null;renderRules(null,false);
   // Do not clear settings: keep showing the last validated, downloaded advertisements.
  }
  render(false);window.clock()
 }catch(e){}finally{clearTimeout(timeout);fetching=false}
}
function renderRules(value,connected){const text=$('a412RulesText'),status=$('a412RulesState');if(!text||!status)return;const valid=typeof value==='string'&&value.length<=16000&&value.trim().length>0;const content=valid?value:'Правила клуба пока не опубликованы.\nЗа информацией обратитесь к администратору.';if(text.textContent!==content)text.textContent=content;const state=valid?(connected?'Правила для посетителей ARENA 5×5':'Последняя полученная версия правил · нет связи с сервером'):(connected?'Ожидаем публикацию правил администратором':'Нет актуальных правил с сервера');if(status.textContent!==state)status.textContent=state;}
// ARENA 4.0.15: one heartbeat for advertising, clock and ISP. No AbortController needed by the bridge.
const states={kaz:['КАЗАХТЕЛЕКОМ','#57caff','Внешний IPv4: Казахтелеком'],fre:['FREEDOM','#63e49b','Внешний IPv4: Freedom'],checking:['ПРОВЕРКА…','#b0bacb','Проверяем интернет'],unknown:['НЕ ОПРЕДЕЛЁН','#ffcc66','Интернет доступен, провайдер не распознан'],unverified:['НЕТ ПРОВЕРКИ','#ff707c','Не удалось проверить внешнее соединение']};
function showISP(s){const btn=$('arenaIsp'),label=$('arenaIspLabel'),modal=$('arenaIspModal'),caption=$('arenaIspCaption'),detail=$('arenaIspDetail');if(!btn||!label)return;if(!Object.prototype.hasOwnProperty.call(states,s))s='unknown';const v=states[s];btn.dataset.state=s;btn.style.color=v[1];label.textContent=v[0];btn.title=v[2];btn.setAttribute('aria-label',btn.title);const known=s==='kaz'||s==='fre';if(caption)caption.textContent=known?'Сейчас подключён':s==='checking'?'Проверяем подключение':'Текущий провайдер';if(detail){detail.textContent=known?'● Подключение активно':s==='checking'?'Ожидаем данные':s==='unknown'?'Провайдер не распознан':'Нет подтверждения';detail.classList.toggle('detected',known);}if(modal){modal.textContent='Текущий интернет: '+v[0];modal.style.color=v[1];}}
let ispStarted=mono(),ispSeen=0,ispCheckingSince=null;
function updateISP(state){
 const t=mono();ispSeen=t;
 if(state==='checking'){
  if(ispCheckingSince===null)ispCheckingSince=t;
  showISP(t-ispCheckingSince>=15000?'unverified':'checking');
 }else{
  ispCheckingSince=null;showISP(typeof state==='string'?state:'unverified');
 }
}
function ispWatchdog(){const t=mono();if((ispSeen===0&&t-ispStarted>=12000)||(ispSeen>0&&t-ispSeen>=6000)||(ispCheckingSince!==null&&t-ispCheckingSince>=15000))showISP('unverified')}
window.addEventListener('load',()=>{ispStarted=mono();showISP('checking');setInterval(ispWatchdog,500)});
function init(){if(ready)return;renderRules(null,false);let p=$('promo');if(!p||!$('slide0'))return;ready=true;clearTimeout(promoTimer);promoTimer=0;window.showSlide=display;for(let i=1;i<3;i++){let s=$('slide'+i);if(s){s._anim=(s._anim||0)+1;s.style.display='none'}}const initial=$('slide0');initial._anim=(initial._anim||0)+1;initial.style.display='block';initial.style.opacity='1';initial.style.filter='';paintedStage=initial.lastElementChild;p.classList.add('a37-enabled','a40-enabled','a413-enabled','a45-steady');restoreAds();p.addEventListener('mouseenter',()=>{hovered=true});p.addEventListener('mouseleave',()=>{hovered=false;next=mono()+delay});function pause(){let c=$('arena31Catalog'),m=$('modal');p.classList.toggle('a37-paused',document.hidden||!!window.shaded||!!(c&&!c.hidden)||!!(m&&getComputedStyle(m).display!=='none'))}let ob=new MutationObserver(pause);for(let id of ['arena31Catalog','modal','hostShade']){let e=$(id);if(e)ob.observe(e,{attributes:true,attributeFilter:['hidden','style']})}document.addEventListener('visibilitychange',pause);pause();render(true);read();setInterval(read,1000);setInterval(()=>{render(false);if(hovered||document.hidden||p.classList.contains('a37-paused'))next=mono()+delay;else if(!loadingSlide&&mono()>=next&&(current.length>1||needsRetry))display(cursor+1);window.clock()},500)}
window.addEventListener('load',init);
})();

