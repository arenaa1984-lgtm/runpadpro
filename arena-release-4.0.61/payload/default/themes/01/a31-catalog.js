// ARENA35_CATALOG_REFINEMENT
// Modern catalog; existing shortcuts and their real launch configuration stay native.
(function(){
 'use strict';
 let active=-1, epoch=0, items=[], selected=null, awaiting=false, quick=null, quickLaunching=false, loadSerial=0;
 let globalTask=null,searchTimer=0,globalCacheReady=false,globalIncomplete=false,popularKey="",popularMode="";
 let ghProbe=null, ghTimer=0, ghQueued=null, ghState="checking", ghNoticeTimer=0;
 let homeCache=[],homeCacheAt=0,homeChooser=null;
 const originalClose=window.closePanel;
 const title={network:'Игры по сети',online:'Онлайн-игры',single:'Одиночные игры',programs:'Программы',all:'Все разделы'};
 const patterns={network:/^(игры по сети|сетевые игры|network games|lan games)$/i,online:/^(онлайн[\s\-–—]*игры|игры[\s\-–—]*онлайн|online[\s\-–—]*games|online[\s\-–—]*игры|игры[\s\-–—]*online|онлайн|online)$/i,single:/^(одиночные игры|бродилки|single player)$/i,programs:/^(программы|programs|applications)$/i,providers:/^(выбор интернета|переключение интернета|выбор провайдера)$/i};
 function make(tag,cls,text){let e=document.createElement(tag);if(cls)e.className=cls;if(text)e.textContent=text;return e;}
 function root(){return document.getElementById('arena31Catalog');}
 function cancelGlobal(){clearTimeout(searchTimer);searchTimer=0;if(globalTask)clearTimeout(globalTask.timer);globalTask=null;}
 function leave(){homeCloseChoices();popularKey="";popularMode="";if(typeof ArenaTopBaseMark==='function')ArenaTopBaseMark('home');loadSerial++;cancelGlobal();globalCacheReady=false;quick=null;quickLaunching=false;active=-1;items=[];selected=null;awaiting=false;if(root()){closePreview();root().hidden=true;}}
 function init(){
  let e=make('div','a31catalog');e.id='arena31Catalog';e.hidden=true;
  e.innerHTML='<div class="a31head"><button type="button" id="a31Back" aria-label="На главную"><span class="a51-house" aria-hidden="true"></span><span>На главную</span></button><span class="a51-sep"></span><h2 id="a31Title"></h2></div><div class="a51-toolbar"><div id="a31Tabs"></div><div class="a31tools"><div class="a51-search"><span class="a51-magnifier" aria-hidden="true"></span><input id="a31Search" type="search" placeholder="Найти игру или программу" aria-label="Найти игру или программу"><span id="a51Scope"></span></div></div></div><div id="a31Note" role="status"></div><div id="a51Sections" hidden></div><div class="a43-body" id="a51Library"><div id="a31Grid"></div><div id="a44PreviewLayer" hidden><aside id="a43Preview" aria-live="polite" aria-label="Карточка игры"></aside></div></div>';
  document.body.appendChild(e);
  document.getElementById('a31Back').onclick=leave;
  document.getElementById('a31Search').oninput=()=>{popularKey='';popularMode='';searchChanged();};
  let net=make('button','','Открыть ярлыки провайдеров');net.style.width='100%';net.onclick=()=>window.sections('providers');document.getElementById('networkPanel').appendChild(net);
  let badge=make('span','a31badge','● WEBVIEW2 ACTIVE');document.getElementById('clock').appendChild(badge);
  const esc=e=>{if(e.key==='Escape')leave();};document.addEventListener('keydown',esc);
 }
 function note(s){document.getElementById('a31Note').textContent=s;}
 function isProviderSheet(name){return ArenaProviderLabel(name);}
 function isProviderItem(x){return !!x&&(isProviderSheet(x.name)||isProviderSheet(x.group)||isProviderSheet(x.title));}
 function sheetKind(name){
  const n=String(name||'').trim();
  if(patterns.network.test(n))return 'network';if(patterns.online.test(n))return 'online';
  if(/^(?:интернет|internet|браузеры|browsers)$/i.test(n))return 'internet';
  if(patterns.single.test(n))return 'single';if(patterns.programs.test(n))return 'programs';return 'other';
 }
 const sectionsInfo={
  network:{label:'Игры по сети',desc:'Локальные игры с друзьями',img:'a45-cs16-cover.jpg',icon:'◈'},
  online:{label:'Онлайн-игры',desc:'Соревновательные игры и сервисы',img:'a48-valorant-cover.jpg',icon:'◎'},
  internet:{label:'Интернет',desc:'Браузеры и веб-сервисы',img:'a48-firefox-hero.jpg',icon:'◉'},
  single:{label:'Одиночные игры',desc:'Игры для одного игрока',img:'a47-rdr2-cover.jpg',icon:'◆'},
  programs:{label:'Программы',desc:'Приложения и утилиты',img:'a48-steam-cover.jpg',icon:'▦'},
  other:{desc:'Открыть раздел',img:'a45-generic-0.jpg',icon:'▦'}
 };
 function sheetInfo(i){const name=String(arenaBridge.getSheetName(i)||'').trim(),kind=sheetKind(name);return {i,name,kind,...sectionsInfo[kind],label:sectionsInfo[kind].label||name};}
 function availableSheets(){const out=[];for(let i=0;i<Number(arenaBridge.getNumSheets);i++){const x=sheetInfo(i);if(x.name&&!isProviderSheet(x.name))out.push(x);}return out;}
 function list(){
  const tabs=document.getElementById('a31Tabs');tabs.replaceChildren();
  const all=make('button',active<0?'current':'','Все разделы');all.onclick=()=>{if(!awaiting&&!shaded)openOverview(true);};tabs.appendChild(all);
  for(const x of availableSheets()){
   let b=make('button',x.i===active?'current':'',x.label);b.onclick=()=>{if(awaiting||shaded)return;quick=null;load(x.i);};tabs.appendChild(b);
  }
 }
 function setMode(showSections){document.getElementById('a51Sections').hidden=!showSections;document.getElementById('a51Library').hidden=showSections;}
 function renderOverview(){
  const area=document.getElementById('a51Sections');area.replaceChildren();setMode(true);closePreview();
  for(const x of availableSheets()){
   const card=make('button','a51-section a45-poster-'+x.kind);card.type='button';card.title=x.label;card.setAttribute('aria-label','Открыть '+x.label);
   const art=make('span','a51-sectionArt');const img=make('img');img.src=x.img;img.alt='';img.draggable=false;img.addEventListener('error',()=>{if(img.getAttribute('src')!=='a45-generic-0.jpg')img.src='a45-generic-0.jpg';});art.appendChild(img);card.appendChild(art);
   const copy=make('span','a51-sectionCopy');const mark=make('span','a51-sectionIcon a45-icon-'+x.kind);mark.setAttribute('aria-hidden','true');if(!['network','online','internet'].includes(x.kind))mark.textContent=x.icon;copy.append(mark,make('strong','a51-sectionTitle',x.label));
   if(x.kind!=='other')copy.appendChild(make('span','a51-sectionDesc',x.desc));
   const cta=make('span','a51-sectionCta','Открыть раздел');cta.appendChild(make('span','a51-chev','›'));copy.appendChild(cta);card.appendChild(copy);
   card.onclick=()=>{if(!awaiting&&!shaded)load(x.i);};area.appendChild(card);
  }
  if(!area.firstChild)area.appendChild(make('div','a43-noresults','Нет доступных разделов.'));
  note(awaiting?'Проверяем разделы…':'Выберите раздел');
 }
 function openOverview(clear){
  popularKey="";popularMode="";
  cancelGlobal();loadSerial++;active=-1;awaiting=false;items=[];selected=null;epoch=0;globalCacheReady=false;globalIncomplete=false;
  if(typeof ArenaTopBaseMark==='function')ArenaTopBaseMark('all');document.getElementById('a31Title').textContent='Все разделы';document.getElementById('a51Scope').textContent='По всем разделам';
  if(clear)document.getElementById('a31Search').value='';list();renderOverview();
 }
 function searchChanged(){
  if(active>=0){render();return;}
  const q=document.getElementById('a31Search').value.trim();clearTimeout(searchTimer);
  if(!q){renderOverview();return;}
  setMode(false);
  if(globalCacheReady){render();return;}
  if(globalTask){note('Поиск по всем разделам…');return;}
  document.getElementById('a31Grid').replaceChildren();closePreview();note('Поиск по всем разделам…');
  searchTimer=setTimeout(()=>{if(active<0&&!shaded&&root()&&!root().hidden&&document.getElementById('a31Search').value.trim()&&!globalTask)startGlobalSearch();},250);
 }
 function finishGlobalSearch(failed){
  const t=globalTask;if(t)clearTimeout(t.timer);globalTask=null;awaiting=false;globalCacheReady=!failed;globalIncomplete=!!failed;
  if(active!==-1||!root()||root().hidden)return;
  if(!document.getElementById('a31Search').value.trim()){renderOverview();return;}
  render();
  popularMode='';
  if(failed){note('Не удалось проверить все разделы. Измените запрос, чтобы повторить поиск.');return;}
  if(window.Arena57ProfileUpdate)window.Arena57ProfileUpdate(topCapabilities(items));
 }
 function nextGlobal(){
  const t=globalTask;if(!t||t.kind!=='scan')return;
  if(shaded||!root()||root().hidden){cancelGlobal();awaiting=false;return;}
  if(!t.remaining.length){finishGlobalSearch(!!t.incomplete);return;}
  const x=t.remaining.shift();t.sheet=x;
  if(arenaBridge.getSheetName(x.i)!==x.name&&String(arenaBridge.getSheetName(x.i)).trim()!==x.name){finishGlobalSearch(true);return;}
  t.phase='catalog';t.timer=setTimeout(()=>{if(globalTask===t)finishGlobalSearch(true);},3000);
  try{arenaBridge.catalog(x.i);}catch(e){finishGlobalSearch(true);}
 }
 function startGlobalSearch(){
  if(awaiting||active!==-1)return;
  items=[];selected=null;awaiting=true;globalIncomplete=false;globalTask={kind:'scan',phase:'catalog',remaining:availableSheets(),timer:0};nextGlobal();
 }
 function globalLaunchFinish(success,msg){
  const t=globalTask;if(t)clearTimeout(t.timer);globalTask=null;awaiting=false;
  if(root()&&!root().hidden&&active===-1){updateActionState();note(msg||(success?'Команда запуска передана в Runpad.':'Ярлык изменился или запуск недоступен. Повторите поиск.'));}
 }
 function globalReply(m){
  const t=globalTask;if(!t)return;
  if(t.kind==='scan'){
   if(!m.catalog||t.phase!=='catalog')return;
   clearTimeout(t.timer);
   if(!m.native&&Array.isArray(m.items)){
    for(const x of m.items){if(x&&!isProviderItem(x))items.push({...x,id:t.sheet.i+':'+x.id,_nativeId:x.id,_sheet:t.sheet.i,_sheetName:t.sheet.name});}
   }
   else if(!m.native)t.incomplete=true;
   t.phase='delay';t.timer=setTimeout(()=>{if(globalTask===t)nextGlobal();},650);
   return;
  }
  if(t.kind==='launch'&&t.phase==='catalog'&&m.catalog){
   clearTimeout(t.timer);
   const x=t.item;const match=(!m.native&&Array.isArray(m.items))?m.items.filter(y=>y&&y.id===x._nativeId&&y.name===x.name&&String(y.group||'')===String(x.group||'')&&!!y.club===!!x.club&&!isProviderItem(y)):[];
   if(match.length!==1||m.epoch==null){globalLaunchFinish(false);return;}
   t.phase='delay';t.timer=setTimeout(()=>{
    if(globalTask!==t)return;
    if(shaded||!root()||root().hidden){globalLaunchFinish(false);return;}
    t.phase='launch';t.timer=setTimeout(()=>{if(globalTask===t)globalLaunchFinish(false,'Запуск не подтверждён. Проверьте, открылась ли программа.');},8000);
    try{arenaBridge.launch(m.epoch,match[0].id);}catch(e){globalLaunchFinish(false);}
   },650);
   return;
  }
  if(t.kind==='launch'&&t.phase==='launch'&&typeof m.launched==='boolean')globalLaunchFinish(m.launched);
 }
 function launchGlobal(x){
  if(awaiting||shaded||!root()||root().hidden)return;
  if(!Number.isInteger(x._sheet)||String(arenaBridge.getSheetName(x._sheet)).trim()!==x._sheetName||isProviderSheet(x._sheetName))return;
  awaiting=true;updateActionState();note('Проверяем ярлык для запуска…');const t={kind:'launch',phase:'delay',item:x,timer:0};globalTask=t;
  t.timer=setTimeout(()=>{
   if(globalTask!==t)return;
   if(shaded||!root()||root().hidden){globalLaunchFinish(false);return;}
   t.phase='catalog';t.timer=setTimeout(()=>{if(globalTask===t)globalLaunchFinish(false);},3000);
   try{arenaBridge.catalog(x._sheet);}catch(e){globalLaunchFinish(false);}
  },650);
 }
 function load(i,keep){
  if(shaded||awaiting||isProviderSheet(arenaBridge.getSheetName(i)))return;
  popularKey="";popularMode="";cancelGlobal();globalCacheReady=false;globalIncomplete=false;
  const preserve=!!keep&&active===i;active=i;if(!preserve){items=[];epoch=0;selected=null;}awaiting=true;updateActionState();
  if(typeof ArenaTopBaseMark==='function'){const k=sheetKind(arenaBridge.getSheetName(i));ArenaTopBaseMark(k==='online'?'online':k==='programs'?'programs':'all');}document.getElementById('a31Title').textContent=sheetInfo(i).label;document.getElementById('a51Scope').textContent='В этом разделе';setMode(false);
  if(!preserve){document.getElementById('a31Search').value='';list();render();}note('Обновляем список ярлыков…');
  const serial=++loadSerial;
  arenaBridge.catalog(i);
  setTimeout(()=>{if(awaiting&&active===i&&loadSerial===serial&&!quickLaunching){awaiting=false;quick=null;items=[];epoch=0;selected=null;render();note('Нет ответа. Выберите раздел ещё раз.');}},3000);
 }
 // ARENA 4.0.35: audited original artwork and regional aliases locally bundled official images; no remote requests.
 const artMatchers=[
  ['cssource',/^(?:counter[ -]?strike\s*:?\s*source|cs\s*source|css)$/i],
  ['wot',/^(?:(?:world\s*of\s*tanks|wot)(?:\s*[-:–—]?\s*[\(\[«"]?\s*(?:eu(?:rope|ropa)?|европа|европейский(?:\s*сервер)?|european(?:\s*server)?|eu\s*server|asia|na)\s*[\)\]»"]?){0,2}|танки\s*[-:–—]?\s*[\(\[]?\s*(?:европа|eu|europe|europa)\s*[\)\]]?)$/i],['lesta',/^мир\s*танков(?:\s*\(lesta\)|\s*lesta)?$/i],['warthunder',/^(?:war\s*thunder|вар\s*тандер)$/i],['wows',/^(?:world of warships|wows)$/i],
  ['rdr2',/^(?:red dead redemption\s*(?:2|ii)|rdr\s*2)$/i],['rdr',/^(?:red dead redemption|rdr)$/i],
  ['tf2',/^(?:team fortress\s*2|tf\s*2)$/i],['dayz',/^day\s*z$/i],['apex',/^apex(?: legends)?$/i],
  ['garrysmod',/^(?:garry'?s\s*mod|gmod)$/i],['payday2',/^payday\s*2$/i],['deceased',/^(?:dead by daylight|dbd)$/i],
  ['portal2',/^portal\s*2$/i],['halflife2',/^half[ -]?life\s*2$/i],['halflife',/^half[ -]?life(?:\s*1)?$/i],
  ['tekken7',/^tekken\s*7$/i],['tekken8',/^tekken\s*8$/i],['mk11',/^(?:mortal kombat\s*11|mk\s*11)$/i],['mk1',/^(?:mortal kombat\s*1|mk\s*1)$/i],
  ['efootball',/^efootball(?:\s*20\d\d)?$/i],['nfsh',/^(?:need for speed|nfs)\s*:?\s*heat$/i],['nfsu',/^(?:need for speed|nfs)\s*:?\s*unbound$/i],
  ['thefinals',/^(?:the\s*)?finals$/i],['dyinglight',/^dying light(?:\s*1)?$/i],
  ['valorant',/^(?:valorant|валорант)$/i],['minecraft',/^minecraft(?:\s*(?:java|bedrock)(?:\s*edition)?)?$/i],['league',/^(?:league of legends|lol)$/i],
  ['gameloop',/^(?:game\s*loop|pubg\s*mobile(?:\s*\(gameloop\))?)$/i],
  ['steam',/^steam$/i],['discord',/^discord$/i],['faceit',/^faceit(?:\s*(?:anti[ -]?cheat|ac))?$/i],
  ['firefox',/^(?:mozilla\s*)?firefox$/i],['telegram',/^telegram$/i],
  ['cs2',/^(?:counter[ -]?strike\s*2|cs\s*2)(?:\s+prime)?$/i],
  ['gta-enhanced',/^(?:grand theft auto\s*(?:v|5)|gta\s*(?:v|5|online))\s+enhanced$/i],
  ['gta',/^(?:grand theft auto\s*(?:v|5)|gta\s*(?:v|5|online))(?:\s+legacy)?$/i],
  ['pubg',/^(?:pubg(?:\s*:?\s*battlegrounds)?|playerunknown'?s\s*battlegrounds|playerunknowns\s*battlegrounds|battlegrounds)$/i],
  ['rust',/^(?:rust|раст)$/i],['l4d2',/^(?:left\s*4\s*dead\s*2|l4d2)$/i],
  ['back4blood',/^(?:back\s*4\s*blood|b4b)$/i],['blur',/^blur$/i],['roblox',/^roblox$/i],
  ['l4d',/^(?:left\s*4\s*dead(?:\s*1)?|l4d(?:1)?)$/i],
  ['cs16',/^(?:counter[ -]?strike\s*1[.,]6|cs\s*1[.,]6)$/i],
  ['mafia-de',/^mafia\s*[: -]?\s*definitive edition$/i],['mafia',/^mafia(?:\s*1)?$/i],
  ['zero-hour',/^(?:(?:command\s*(?:and|&)\s*conquer|c\s*&\s*c)[\s:*-]*(?:generals\s*[: -]?)?)?zero\s*hour$/i],
  ['generals',/^(?:(?:command\s*(?:and|&)\s*conquer|c\s*&\s*c)[\s:*-]*)?generals$/i],
  ['dota2',/^(?:dota|дота)\s*2$/i],['r6',/^(?:rainbow six siege|tom clancy'?s rainbow six siege|r6(?:\s*siege)?|rainbow six siege x)$/i],
  ['dyinglight2',/^dying light\s*2(?:\s*stay human)?$/i],['warface',/^(?:warface(?:\s*:?\s*clutch)?|варфейс)$/i]
 ];
 // Club shortcut aliases may contain underscores, regional suffixes, abbreviations or old spelling.
 const localArtAliases=[
  ["pubgmobile",/^(?:pubg\s*mobile(?:\s*\(gameloop\))?|game\s*loop)$/i],
  ["warcraft3",/^(?:warcraft\s*(?:iii|3)(?:\s*:?\s*(?:reforged|the frozen throne|frozen throne|reign of chaos))?|wc3)$/i],
  ["starcraft",/^(?:starcraft(?:\s*:?\s*remastered)?|sc1)$/i],
  ["starcraft2",/^(?:starcraft\s*(?:ii|2)|sc2)$/i],
  ["wow",/^(?:world of warcraft(?:\s*retail)?|wow(?:\s*retail)?)$/i],
  ["wowclassic",/^(?:(?:world of warcraft|wow)\s*classic(?:\s*era)?)$/i],
  ["overwatch",/^(?:overwatch(?:\s*2)?|ow2)$/i],
  ["diablo4",/^(?:diablo\s*(?:iv|4))$/i],
  ["diablo3",/^(?:diablo\s*(?:iii|3))$/i],
  ["diablo2r",/^(?:diablo\s*(?:ii|2)\s*:?\s*resurrected|d2r)$/i],
  ["diabloimmortal",/^(?:diablo\s*immortal)$/i],
  ["hearthstone",/^(?:hearthstone)$/i],
  ["hots",/^(?:heroes\s*of\s*the\s*storm|hots)$/i],
  ["bf6",/^(?:battlefield\s*6|bf\s*6)$/i],
  ["bf2042",/^(?:battlefield\s*2042|bf\s*2042)$/i],
  ["bf5",/^(?:battlefield\s*(?:v|5)|bf\s*(?:v|5))$/i],
  ["bf1",/^(?:battlefield\s*1|bf\s*1)$/i],
  ["bf4",/^(?:battlefield\s*4|bf\s*4)$/i],
  ["cod",/^(?:call\s*of\s*duty(?:\s*[:/-]?\s*(?:warzone(?:\s*2(?:\.0)?)?|black ops\s*\d+|modern warfare(?:\s*(?:ii|iii|2|3))?))?|warzone(?:\s*2(?:\.0)?)?|cod(?:\s*warzone)?)$/i],
  ["fortnite",/^(?:fortnite)$/i],
  ["fc24",/^(?:(?:ea\s*sports\s*)?fc\s*24|fifa\s*24)$/i],
  ["fc25",/^(?:(?:ea\s*sports\s*)?fc\s*25|fifa\s*25)$/i],
  ["fc26",/^(?:(?:ea\s*sports\s*)?fc\s*26|fifa\s*26)$/i],
  ["fifa23",/^(?:fifa\s*23)$/i],
  ["marvelrivals",/^(?:marvel\s*rivals)$/i],
  ["deltaforce",/^(?:delta\s*force(?:\s*:?\s*hawk ops)?)$/i],
  ["tarkov",/^(?:escape\s*from\s*tarkov|tarkov)$/i],
  ["rocketleague",/^(?:rocket\s*league)$/i],
  ["genshin",/^(?:genshin(?:\s*impact)?)$/i],
  ["starrail",/^(?:honkai\s*:?\s*star rail|star rail)$/i],
  ["poe",/^(?:path\s*of\s*exile(?:\s*1)?|poe(?:\s*1)?)$/i],
  ["poe2",/^(?:path\s*of\s*exile\s*2|poe\s*2)$/i],
  ["eldenring",/^(?:elden\s*ring)$/i],
  ["cyberpunk",/^(?:cyberpunk\s*2077)$/i],
  ["amongus",/^(?:among\s*us)$/i],
  ["brawlhalla",/^(?:brawlhalla)$/i],
  ["forza5",/^(?:forza\s*horizon\s*5|fh5)$/i],
  ["forza4",/^(?:forza\s*horizon\s*4|fh4)$/i],
  ["hogwarts",/^(?:hogwarts\s*legacy)$/i],
  ["naraka",/^(?:naraka(?:\s*:?\s*bladepoint)?)$/i],
  ["deadlock",/^(?:deadlock)$/i],
  ["seaofthieves",/^(?:sea\s*of\s*thieves)$/i],
  ["geometrydash",/^(?:geometry\s*dash)$/i],
  ["ets2",/^(?:euro\s*truck\s*simulator\s*2|ets\s*2)$/i],
  ["gta-sa",/^(?:(?:gta|grand theft auto)\s*san andreas|sa[ -]?mp|samp)$/i],
  ["csgo",/^(?:counter[ -]?strike\s*:?\s*global offensive|cs\s*go)$/i],
  ["battlebit",/^(?:battlebit(?:\s*remastered)?)$/i],

  ['crossfire',/^(?:cross\s*fire(?:\s*(?:ru|rus|online|launcher))?|кросс\s*фа[йи]р)$/i],
  ['lesta',/^(?:мир\s*танков|танки\s*(?:ru|rus|россия|леста|lesta|снг|обычные|обычный)?|(?:world\s*of\s*tanks|wot)\s*(?:[-:]\s*)?(?:для\s*)?(?:ru|rus|russia|россия|леста|lesta|снг|cis))$/i],
  ['wot',/^(?:(?:world\s*of\s*tanks|wot)(?:\s*[-: ]*\s*(?:для\s*)?(?:e|eu|europe|europa|европа|европейский\s*сервер|eu\s*server|asia|na|worldoftanks|обычные|обычный))?|танки\s*(?:[-:]\s*)?(?:e|eu|europe|europa|европа))$/i],
  ['rdr2',/^(?:red(?:\s*dead)?\s*(?:redemption\s*)?2|red\s*dead\s*redemption\s*ii|rdr\s*2|ред\s*дед\s*редемпшн\s*2)$/i],
  ['rdr',/^(?:red|redemption|red\s*dead(?:\s*redemption)?(?:\s*1)?|rdr(?:\s*1)?)$/i],
  ['zero-hour',/^(?:(?:command\s*(?:(?:and|&|n)\s*)?(?:conquer)?|c\s*&\s*c|cnc|c&c)\s*[-: ]*)?(?:generals\s*[-: ]*)?zero\s*hou?r?$/i],
  ['generals',/^(?:(?:command\s*(?:(?:and|&|n)\s*)?(?:conquer)?|c\s*&\s*c|cnc)\s*[-: ]*)?generals$/i],
  ['l4d2',/^(?:left\s*(?:4|for)\s*dead\s*2|l\s*4\s*d\s*2|left4dead2)$/i],
  ['l4d',/^(?:left\s*(?:4|for)\s*dead(?:\s*1)?|l\s*4\s*d(?:\s*1)?)$/i],
  ['mafia',/^mafia(?:\s*(?:1|i|the\s*city\s*of\s*lost\s*heaven))?$/i],
  ['roblox',/^(?:roblox(?:\s*(?:player(?:\s*beta)?|game|client|launcher))?|роблокс)$/i],
  ['warface',/^(?:war\s*face(?:\s*(?:ru|rus|россия|mail\s*ru|clutch|launcher|вк|vk))?|варфейс)$/i],
  ['valorant',/^(?:valorant(?:\s*(?:ru|client|riot|launcher))?|валорант)$/i],
  ['iccup',/^(?:i\s*c\s*cup(?:\s*(?:launcher|dota|dota\s*allstars|client|античит))?|international\s*cyber\s*cup)$/i],
  ['teamspeak',/^(?:team\s*speak(?:\s*(?:3|5|6|client|ts3)){0,2}|ts\s*3)$/i],
  ['steam',/^steam(?:\s*(?:client|launcher|app|клиент))?$/i],
  ['discord',/^discord(?:\s*(?:client|app|ptb|canary))?$/i],
  ['faceit',/^face\s*it(?:\s*(?:anti[ -]?cheat|ac|client|launcher|app|античит))?$/i],
  ['tiktok',/^(?:tik\s*tok(?:\s*(?:web|online|app))?|тик\s*ток)$/i],
  ['firefox',/^(?:(?:(?:браузер|browser)\s*[-: ]*)?(?:mozilla(?:\s*firefox)?|firefox)(?:\s*(?:browser|браузер|64[ -]?bit|32[ -]?bit|x64|x86))?|мозилла)$/i]
 ];
 const featured=['cs2','gta','gta-enhanced','pubg','rust','wot','lesta','l4d2','back4blood','blur','roblox','warthunder','dota2','warface'];
 function artKey(x){
  // ARENA 4.0.39: normalize regional shortcut names and common exact launcher suffixes.
  const region=normalizeShortcut(String(x.name||'')).toLowerCase().replace(/[^a-zа-яё0-9]/g,'');
  if(/^(?:worldoftanks|wot|танки|миртанков)(?:для)?(?:ru|rus|russia|россия|рус|русский|леста|lesta|снг|cis|ruserver|ruсервер|русскийсервер)$/.test(region)||/^миртанков(?:lesta|леста|ru|рус)?$/.test(region))return 'lesta';
  if(/^(?:worldoftanks|wot|танки)(?:для)?(?:eu|e|europe|europa|европа|европейский|euserver|euсервер|европейскийсервер|asia|na)$/.test(region))return 'wot';
  if(/^(?:roblox|роблокс)(?:player|playerbeta|launcher|client|game|app|windows|win64|x64)?$/.test(region))return 'roblox';
  if(/^(?:faceit|фейсит)(?:anticheat|ac|client|launcher|app|античит)?$/.test(region))return 'faceit';
  if(/^(?:valorant|валорант)(?:riotclient|riotgames|riot|client|launcher|ru)?$/.test(region))return 'valorant';
  if(/^(?:warface|варфейс)(?:ru|rus|russia|россия|vkplay|vk|вк|launcher|client|mailru)?$/.test(region))return 'warface';
  if(/^(?:steam|стим)(?:client|launcher|app|клиент)?$/.test(region))return 'steam';
  if(/^(?:teamspeak|ts)(?:3|5|6)?(?:client|клиент)?$/.test(region))return 'teamspeak';
  if(/^(?:discord|дискорд)(?:client|app|ptb|canary)?$/.test(region))return 'discord';
  if(/^(?:iccup|айсикап)(?:launcher|dota|dotaallstars|client|античит)?$/.test(region))return 'iccup';
  if(/^(?:crossfire|кроссфайр)(?:ru|rus|online|launcher|client)?$/.test(region))return 'crossfire';
  const n=normalizeShortcut(String(x.name||'')).replace(/[™®]/g,'').replace(/[’‘]/g,"'").replace(/[‐‑‒–—]/g,'-').replace(/\s+/g,' ').replace(/\s*(?:\(\s*(?:клубный аккаунт|свой steam|club account|steam)\s*\)|[-–: ]+\s*(?:клубный аккаунт|свой steam|club account))$/i,'').trim();
  const cleaned=n.replace(/_/g,' ').replace(/\s+/g,' ').replace(/\s*[\(\[]\s*(?:lan|network|по сети|online|steam|launcher|клубный аккаунт)\s*[\)\]]$/i,'').trim();
  const alias=cleaned.replace(/[()\[\]«»"]/g,' ').replace(/\s+/g,' ').trim();
  const match=localArtAliases.find(pair=>pair[1].test(alias))||artMatchers.find(pair=>pair[1].test(cleaned));return match?match[0]:'';
 }
 function popularMatches(x){const k=artKey(x);return popularKey==='tanks'?k==='wot'||k==='lesta':k===popularKey;}
 function sortRank(x){const r=featured.indexOf(artKey(x));return r<0?featured.length:r;}
 const portraitKeys=new Set(["apex", "back4blood", "blur", "cs16", "cs2", "cssource", "dayz", "deceased", "discord", "dota2", "dyinglight", "dyinglight2", "efootball", "faceit", "firefox", "gameloop", "garrysmod", "generals", "gta", "gta-enhanced", "halflife", "halflife2", "l4d", "l4d2", "league", "lesta", "mafia", "mafia-de", "minecraft", "mk1", "mk11", "nfsh", "nfsu", "payday2", "portal2", "pubg", "r6", "rdr", "rdr2", "roblox", "rust", "steam", "tekken7", "tekken8", "telegram", "tf2", "thefinals", "valorant", "warface", "warthunder", "wot", "wows", "zero-hour"]);
 const refinedCovers=new Set(["blur", "discord", "faceit", "firefox", "gameloop", "l4d", "l4d2", "league", "lesta", "minecraft", "roblox", "steam", "telegram", "valorant"]);
 const fullArtKeys=new Set(['wot','lesta','crossfire','roblox','valorant','warface','iccup','steam','teamspeak','discord','faceit','tiktok','firefox']);
 const appArtKeys=new Set(['iccup','steam','teamspeak','discord','faceit','tiktok','firefox','telegram']);
 const originalArtKeys=new Set(["l4d", "l4d2", "mafia", "rdr", "rdr2", "generals", "zero-hour", "wot", "roblox", "valorant", "iccup", "steam", "teamspeak", "faceit", "discord", "tiktok", "firefox", "warface", "lesta"]);
 function fallbackImage(x){
  const hash=Array.from(String(x.name||'')).reduce((n,c)=>(n*31+c.charCodeAt(0))>>>0,0);
  return 'a45-generic-'+(hash%3)+'.jpg';
 }
 function addArt(container,x,kind){
  const gameKey=artKey(x),key=gameKey==='pubgmobile'?'gameloop':gameKey,fallback=fallbackImage(x);
  const img=make('img','a43-img');img.alt='';img.draggable=false;img.decoding='async';
  let path=fallback;
  if(key==='cs2'&&kind==='cover'){img.classList.add('a47-original');path='a43-cs2-cover.jpg';}
  else if(fullArtKeys.has(key)){img.classList.add('a49-publisher');path='a48-'+key+(kind==='hero'?'-hero.jpg':'-cover.jpg')+((key==='faceit'||key==='tiktok')?'?v=4040':'?v=4039');}
  else if(originalArtKeys.has(key)){img.classList.add('a47-original');img.classList.add('a49-publisher');path="a47-"+key+(kind==="hero"?"-hero.jpg":"-cover.jpg")+"?v=4039";}
  else if(key&&portraitKeys.has(key)){
   if(kind==='hero')path='a46-'+key+'-hero.jpg';
   else path=(refinedCovers.has(key)?'a46-':'a45-')+key+'-cover.jpg';
  }
  img.addEventListener('load',()=>img.classList.add('ready'));
  img.addEventListener('error',()=>{if(img.getAttribute('src')!==fallback)img.src=fallback;});
  img.src=path;container.appendChild(img);
 }
 function closePreview(){
  selected=null;
  const p=document.getElementById('a43Preview'),layer=document.getElementById('a44PreviewLayer');
  if(layer)layer.hidden=true;if(p)p.replaceChildren();
  const g=document.getElementById('a31Grid');if(g)g.querySelectorAll('.a31tile').forEach(b=>{b.classList.remove('selected');b.setAttribute('aria-pressed','false');});
 }
 function launchItem(id){
  if(awaiting||shaded||!root()||root().hidden)return;
  const x=items.find(item=>item.id===id);if(!x||isProviderItem(x))return;
  if(active<0){launchGlobal(x);return;}
  if(isProviderSheet(arenaBridge.getSheetName(active)))return;
  awaiting=true;note('Передаём запуск в Runpad…');updateActionState();
  const serial=++loadSerial;
  try{arenaBridge.launch(epoch,x.id);}catch(e){awaiting=false;note('Не удалось передать запуск. Откройте раздел заново.');updateActionState();return;}
  setTimeout(()=>{if(awaiting&&loadSerial===serial){note('Проверьте запуск в Runpad. Для повтора откройте раздел заново.');}},8000);
 }
 function nativeClub(x){
  const k=artKey(x);
  if(!k||x.club)return null;
  const matches=items.filter(y=>y.club&&artKey(y)===k&&(active>=0||y._sheet===x._sheet));return matches.length===1?matches[0]:null;
 }
 // ARENA 4.0.56: a game title does not identify its launch method.
 // Only a real Runpad floating licence (or an explicitly named personal Steam sibling) permits account choices.
 const steamGameKeys=new Set(['cs2','cs16','cssource','gta','gta-enhanced','pubg','rust','l4d','l4d2','back4blood','blur','dota2','rdr','rdr2','mafia','mafia-de','tf2','dayz','apex','garrysmod','payday2','deceased','portal2','halflife','halflife2','tekken7','tekken8','mk11','mk1','efootball','nfsh','nfsu','thefinals','dyinglight','dyinglight2','r6','generals','zero-hour']);
 const optionalSteamKeys=new Set(['warthunder','wows','warface','wot']);
 function isSteamGame(x,key){
  const explicit=/(?:^|[^a-z0-9а-яё])steam(?:$|[^a-z0-9а-яё])/i.test(x.name+' '+(x.group||''));
  return steamGameKeys.has(key)||explicit||(optionalSteamKeys.has(key)&&!!x.club);
 }
 function explicitPersonalSteamShortcut(x){
  return /(?:свой|личный|personal|own)\s*steam(?:\b|\s|\)|$)/i.test(String(x.name||''));
 }
 function personalSteamAction(x){
  if(awaiting||shaded||!root()||root().hidden||!items.some(y=>y.id===x.id)||typeof action!=='function')return;
  // Same fixed native ArenaRunPersonalSteam route used by the existing Steam quick tile.
  // It checks active club licenses and opens the user's Steam library; no credentials
  // or arbitrary shortcut paths come from the web page.
  leave();action('steam');
 }
 function existingHomeButton(key,mode){
  return (typeof window.Arena55OriginalButton==='function'&&window.Arena55OriginalButton(key,mode))||Array.from(document.querySelectorAll('#cards button')).find(b=>b.getAttribute('onclick')==="return gameAction('"+key+"-"+mode+"',this)")||null;
 }
 function accountAction(button,x){
  if(!button||awaiting||shaded||!root()||root().hidden||!items.some(y=>y.id===x.id))return;
  leave();button.click();
 }
 function detailAction(actions,main,icon,label,description,fn){
  const b=make('button','a51-action '+(main?'a43-play':'a43-club'));b.type='button';
  const mark=make('span','a51-actionIcon '+icon);mark.setAttribute('aria-hidden','true');
  const content=make('span','a51-actionText');content.appendChild(make('strong','',label));if(description)content.appendChild(make('small','',description));
  b.append(mark,content,make('span','a51-actionChev','›'));b.onclick=fn||null;if(!fn){b._arenaUnavailable=true;b.disabled=true;b.setAttribute('aria-disabled','true');}actions.appendChild(b);
 }
 function showPreview(x,animate){
  const p=document.getElementById('a43Preview'),layer=document.getElementById('a44PreviewLayer');p.replaceChildren();
  if(!x){layer.hidden=true;return;}
  layer.hidden=false;
  const key=artKey(x),sheet=active>=0?sheetInfo(active):sheetInfo(x._sheet);
  const isApp=appArtKeys.has(key)||sheet.kind==='programs'||sheet.kind==='internet';
  const hero=make('div','a43-hero a51-hero');addArt(hero,x,'hero');
  const head=make('div','a51-heroTitle');head.appendChild(make('h3','',x.name));
  const chips=make('div','a51-chips');chips.appendChild(make('span','a51-chip',x.group||sheet.label||'Ярлык Runpad'));
  const genre={gta:'Открытый мир',cs2:'Шутер',pubg:'Королевская битва',rust:'Выживание'};
  if(genre[key]&&!isApp)chips.appendChild(make('span','a51-chip',genre[key]));
  head.appendChild(chips);hero.appendChild(head);p.appendChild(hero);
  const details=make('div','a43-details a51-details');const actions=make('div','a43-actions a51-actions');
  const homeKey={cs2:'cs2',gta:'gta',pubg:'pubg',rust:'rust'}[key];
  const club=nativeClub(x),personal=homeKey?existingHomeButton(homeKey,'personal'):null;
  // A plain configured shortcut must launch itself, even for games commonly sold on Steam.
  // A home tile or game title alone must never invent a floating licence for this PC/profile.
  const licensed=x.club?x:club;
  const personalSibling=!x.club&&!!club&&explicitPersonalSteamShortcut(x);
  if(!isApp&&licensed&&(x.club||personalSibling)&&isSteamGame(x,key)){
   details.appendChild(make('h4','a51-actionHeading','Выберите, как войти'));
   detailAction(actions,true,'a51-users','Клубный аккаунт','Выбрать аккаунт клуба',()=>launchItem(licensed.id));
   detailAction(actions,false,'a51-user','Свой Steam','Войти в личный аккаунт',personalSibling?()=>launchItem(x.id):personal?()=>accountAction(personal,x):()=>personalSteamAction(x));
  }else{
   detailAction(actions,true,x.club?'a51-users':'a51-play',x.club?'Клубный аккаунт':isApp?'Запустить':'Играть',x.club?'Выбрать аккаунт клуба':'',()=>launchItem(x.id));
   if(club&&!isApp)detailAction(actions,false,'a51-users','Клубный аккаунт','Выбрать аккаунт клуба',()=>launchItem(club.id));
  }
  details.appendChild(actions);p.appendChild(details);
  if(animate){hero.classList.add('a43-intro');details.classList.add('a43-intro');}
  updateActionState();
 }
 function updateActionState(){const p=document.getElementById('a43Preview');if(p)p.querySelectorAll('button').forEach(b=>{if(!b.classList.contains('a44-close'))b.disabled=!!b._arenaUnavailable||!!awaiting||!!shaded;});}
 function choose(x){
  if(awaiting||shaded)return;const changed=selected!==x.id;selected=x.id;
  document.getElementById('a31Grid').querySelectorAll('.a31tile').forEach(b=>{
   const on=b._arenaId===selected;b.classList.toggle('selected',on);b.setAttribute('aria-pressed',String(on));
  });
  if(changed)showPreview(x,true);
 }
 function render(){
  const g=document.getElementById('a31Grid');const oldScroll=g.scrollTop;g.replaceChildren();
  const q=document.getElementById('a31Search').value.trim().toLowerCase();
  if(active<0&&!q){renderOverview();return;}setMode(false);
  const visible=items.filter(x=>!isProviderItem(x)&&(popularKey?popularMatches(x):(!q||String(x.name+' '+(x.group||'')+' '+(x._sheetName||'')).toLowerCase().includes(q)))).sort((a,b)=>sortRank(a)-sortRank(b));
  const current=visible.find(x=>x.id===selected)||visible[0]||null;selected=current?current.id:null;
  for(const x of visible){
   const b=make('button','a31tile a43-card');b._arenaId=x.id;b.title=x.name;b.setAttribute('aria-label',x.name);
   b.classList.toggle('selected',x.id===selected);b.setAttribute('aria-pressed',String(x.id===selected));
   const cover=make('span','a43-cover');addArt(cover,x,'cover');b.appendChild(cover);
   const caption=make('span','a43-caption');caption.append(make('span','a43-dot'),make('strong','',x.name));b.appendChild(caption);
   b.onclick=()=>choose(x);g.appendChild(b);
  }
  if(!visible.length&&(items.length||globalCacheReady))g.append(make('div','a43-noresults','Ничего не найдено'));
  g.scrollTop=oldScroll;showPreview(current,false);if(!awaiting){note(q?'Найдено: '+visible.length:(items.length?'Найдено: '+items.length:'Нет доступных ярлыков.'));}
 }
 window.Arena31Message=function(m){
  if(ghProbe&&ghProbe.kind==='home'){homeReply(m);return;}
  if(ghProbe){if(m.catalog&&ghProbe.phase==='catalog'){ghProbeReply(m);return;}if(!m.catalog&&ghProbe.phase==='launch'&&typeof m.launched==='boolean'){ghLaunchReply(m);return;}}
  if(!root()||root().hidden||!awaiting)return;
  if(globalTask){globalReply(m);return;}
  awaiting=false;loadSerial++;
  if(m.catalog){
   if(m.native){quick=null;items=[];epoch=0;selected=null;render();note('Этот раздел недоступен в библиотеке. Обратитесь к администратору.');return;}
   epoch=m.epoch;const next=(Array.isArray(m.items)?m.items:[]).filter(x=>x&&!isProviderItem(x));const changed=JSON.stringify(items)!==JSON.stringify(next);items=next;if(changed)render();else updateActionState();note(items.length?'Найдено: '+items.length:'Нет доступных ярлыков.');
   if(quick){const q=quick;const found=items.filter(x=>typeof x.name==='string'&&q.pattern.test(normalizeShortcut(x.name)));quick=null;if(!shaded&&found.length===1){awaiting=true;quickLaunching=true;const serial=++loadSerial;note('Передаём запуск '+q.title+' в Runpad…');arenaBridge.launch(epoch,found[0].id);setTimeout(()=>{if(awaiting&&active===q.sheet&&loadSerial===serial){awaiting=false;quickLaunching=false;note('Проверьте запуск в Runpad. Для повтора нажмите кнопку снова.');}},8000);}else{note(found.length>1?'Найдено несколько ярлыков '+q.title+'. Выберите нужный.':'Добавьте разрешённый ярлык '+q.title+' в раздел «Программы» администратора Runpad.');}}

  }else{
   if(quickLaunching){quickLaunching=false;if(m.launched){leave();return;}}
   note(m.launched?'Команда передана в Runpad.':'Список изменился или запуск недоступен.');
   if(active>=0){let i=active;awaiting=true;updateActionState();setTimeout(()=>{if(root()&&!root().hidden&&active===i){awaiting=false;load(i,true);}},700);}
  }
 };
 window.sections=function(kind){
  if(shaded)return false;homeCloseChoices();if(ghProbe){ghQueued=()=>window.sections(kind);return false;}
  if(globalTask&&awaiting&&kind!=='providers')return false;
  if(kind==='providers'){const found=[];for(let i=0;i<arenaBridge.getNumSheets;i++)if(isProviderSheet(arenaBridge.getSheetName(i)))found.push(i);if(found.length===1){originalClose();leave();arenaBridge.setSheetActive(found[0],true);}return false;}
  loadSerial++;quick=null;quickLaunching=false;
  originalClose();if(!root())init();root().hidden=false;openOverview(true);
  const matches=availableSheets().filter(x=>x.kind===kind);
  if(matches.length===1)load(matches[0].i);
  return false;
 };
 // 4.0.59 — launch from HOME, independently of library navigation.
 function homeReady(){return host()&&!shaded&&!awaiting&&!mousePending&&!nvidiaPending&&(!root()||root().hidden)&&document.getElementById('modal').style.display!=='block';}
 function homeCloseChoices(){if(homeChooser)homeChooser.hidden=true;}
 function homeMatch(x,key){const k=artKey(x);return !isProviderItem(x)&&(key==='tanks'?k==='wot'||k==='lesta':k===key);}
 function homeCandidates(list,key,mode){
  const all=list.filter(x=>homeMatch(x,key)),club=all.filter(x=>x.club),direct=all.filter(x=>!x.club&&!explicitPersonalSteamShortcut(x)),personal=all.filter(x=>!x.club&&explicitPersonalSteamShortcut(x));
  if(mode==='club')return club;
  if(mode==='personal')return personal.length?personal:club.filter(x=>isSteamGame(x,key)).map(x=>({...x,_personal:true}));
  if(key==='tanks')return all;
  return direct.length?direct:club.length?club:personal;
 }
 function homeFinish(p,message,detail){
  if(ghProbe!==p)return;
  clearTimeout(p.timer);ghProbe=null;
  if(message&&!shaded)ghNotice(message,detail||'');else ghHideNotice();
  const queued=ghQueued;ghQueued=null;
  if(queued&&!shaded&&p.phase!=='launch')setTimeout(queued,ghBridgeDelay);
  topSchedule(90000);ghSchedule(60000);
 }
 function homeFail(p,detail){homeCacheAt=0;homeFinish(p,p.title+' — запуск недоступен',detail||'Не удалось проверить ярлык Runpad. Повторите попытку.');}
 function homeRequest(p,sheet,verify){
  p.sheet=sheet;p.phase='delay';clearTimeout(p.timer);
  p.timer=setTimeout(()=>{
   if(ghProbe!==p)return;
   if(!homeReady()||ghQueued){homeFinish(p);return;}
   if(!Number.isInteger(sheet.i)||String(arenaBridge.getSheetName(sheet.i)).trim()!==sheet.name||isProviderSheet(sheet.name)){homeFail(p,'Профиль ярлыков изменился. Нажмите «Играть» ещё раз.');return;}
   p.phase='catalog';p.verify=verify;
   p.timer=setTimeout(()=>homeFail(p,'Runpad не ответил. Повторите попытку.'),3000);
   try{arenaBridge.catalog(sheet.i);}catch(e){homeFail(p);}
  },ghBridgeDelay);
 }
 function homeShowChoices(p,list){
  homeFinish(p);
  if(!homeReady())return;
  if(!homeChooser){
   homeChooser=make('div','a59-home-choose');homeChooser.id='a59HomeChoices';homeChooser.setAttribute('role','dialog');homeChooser.setAttribute('aria-modal','true');homeChooser.setAttribute('aria-label','Выбор ярлыка игры');document.body.appendChild(homeChooser);
  }
  homeChooser.replaceChildren();
  const dialog=make('div','a59-home-dialog'),head=make('div','a59-choose-head');
  const caption=make('div','');caption.append(make('strong','',p.title),make('small','','Выберите ярлык для запуска'));
  const close=make('button','a59-choose-close','×');close.type='button';close.setAttribute('aria-label','Закрыть');close.onclick=homeCloseChoices;head.append(caption,close);dialog.appendChild(head);
  const body=make('div','a59-choose-list');
  for(const x of list){
   const button=make('button','a59-choose-item');button.type='button';button.append(make('strong','',x.name),make('small','',x._sheetName+' · '+(x._personal?'Свой Steam':x.club?'Клубный аккаунт':explicitPersonalSteamShortcut(x)?'Свой Steam':'Прямой запуск')));
   button.onclick=()=>{if(!homeReady()||ghProbe)return;homeCloseChoices();homeStart(p.key,p.title,p.mode,x);};body.appendChild(button);
  }
  dialog.appendChild(body);homeChooser.appendChild(dialog);homeChooser.hidden=false;
 }
 function homeResolve(p){
  if(!homeReady()||ghQueued){homeFinish(p);return;}
  if(p.incomplete){homeFail(p,'Не удалось проверить все разделы. Попробуйте ещё раз.');return;}
  homeCache=p.items;homeCacheAt=Date.now();
  if(window.Arena57ProfileUpdate)window.Arena57ProfileUpdate(topCapabilities(homeCache));
  const options=homeCandidates(p.items,p.key,p.mode);
  if(!options.length){
   homeFail(p,p.mode==='club'?'Клубный аккаунт не настроен в текущем профиле Runpad.':p.mode==='personal'?'Личный Steam для этой игры не настроен.':'В текущем профиле Runpad нет разрешённого ярлыка этой игры.');return;
  }
  if(options.length!==1){homeShowChoices(p,options);return;}
  homeVerify(p,options[0]);
 }
 function homeNext(p){if(!p.remaining.length){homeResolve(p);return;}homeRequest(p,p.remaining.shift(),false);}
 function homeVerify(p,x){p.choice=x;homeRequest(p,{i:x._sheet,name:x._sheetName},true);}
 function homeReply(m){
  const p=ghProbe;if(!p||p.kind!=='home')return;
  if(p.phase==='launch'&&!m.catalog&&typeof m.launched==='boolean'){
   if(m.launched)homeFinish(p);else homeFail(p,'Runpad отклонил запуск. Проверьте ярлык или обратитесь к администратору.');return;
  }
  if(p.phase!=='catalog'||!m.catalog)return;
  clearTimeout(p.timer);
  if(!homeReady()||ghQueued){homeFinish(p);return;}
  const list=!m.native&&Array.isArray(m.items)?m.items.filter(x=>x&&Number.isInteger(x.id)&&x.id>=0&&x.id<1000&&!isProviderItem(x)):[];
  if(!p.verify){
   if(!m.native&&!Array.isArray(m.items))p.incomplete=true;
   p.items.push(...list.map(x=>({...x,_nativeId:x.id,_sheet:p.sheet.i,_sheetName:p.sheet.name})));
   homeNext(p);return;
  }
  const x=p.choice;
  const found=list.filter(y=>y.id===x._nativeId&&y.name===x.name&&String(y.group||'')===String(x.group||'')&&!!y.club===!!x.club&&homeMatch(y,p.key));
  if(found.length!==1||!Number.isInteger(m.epoch)||m.epoch<0){
   homeCacheAt=0;
   if(p.fromCache){p.fromCache=false;p.remaining=availableSheets();p.items=[];p.incomplete=false;homeNext(p);return;}
   homeFail(p,'Ярлык или профиль изменился. Нажмите кнопку ещё раз.');return;
  }
  p.phase='delay';
  p.timer=setTimeout(()=>{
   if(ghProbe!==p)return;
   if(!homeReady()||ghQueued){homeFinish(p);return;}
   if(x._personal){
    homeFinish(p);const b=existingHomeButton(p.key,'personal');if(b)b.click();else action('steam');return;
   }
   ghHideNotice();p.phase='launch';
   p.timer=setTimeout(()=>homeFail(p,'Runpad не подтвердил запуск. Проверьте, открылась ли игра.'),8000);
   try{arenaBridge.launch(m.epoch,found[0].id);}catch(e){homeFail(p);}
  },ghBridgeDelay);
 }
 function homeStart(key,title,mode,choice){
  if(!homeReady()||ghProbe)return false;
  homeCloseChoices();clearTimeout(topTimer);clearTimeout(ghTimer);ghNotice(title,'Проверяем ярлык и способ запуска…');
  const p={kind:'home',key,title,mode,phase:'delay',timer:0,items:[],remaining:availableSheets(),incomplete:false};ghProbe=p;
  if(choice){homeVerify(p,choice);return false;}
  const cached=homeCacheAt&&Date.now()-homeCacheAt<90000?homeCandidates(homeCache,key,mode):[];
  if(cached.length===1){p.fromCache=true;homeVerify(p,cached[0]);}else homeNext(p);
  return false;
 }
 window.Arena59HomeBusy=()=>!!(ghProbe&&ghProbe.kind==='home')||!!(homeChooser&&!homeChooser.hidden);
 window.Arena55OpenGame=function(key,title,mode){
  if(shaded||!window.Arena55KnownGame||!window.Arena55KnownGame(key))return false;
  if(!homeReady()){ghNotice(title,'Закройте другое окно или дождитесь завершения текущего запуска.');return false;}
  mode=['play','club','personal'].includes(mode)?mode:'play';
  if(ghProbe){if(ghProbe.kind!=='home'){ghNotice(title,'Проверяем доступность ярлыка…');ghQueued=()=>homeStart(key,title,mode);}return false;}
  return homeStart(key,title,mode);
 };
 // 4.0.51: resolve G HUB only through an existing authorized native shortcut.
 function normalizeShortcut(name){return name.normalize('NFKC').replace(/[\u200b-\u200d\ufeff]/g,'').replace(/[‐‑‒–—]/g,'-').replace(/\s+/g,' ').trim().replace(/\.(?:lnk|exe)$/i,'').trim();}
 const firefoxPattern=/^(?:(?:браузер|browser|интернет браузер|веб-браузер)[ :_-]+)?(?:mozilla(?:[ ._-]+firefox)?|firefox|мозил{1,2}а(?:[ ._-]+файрфокс)?|файрфокс)(?:[ :_-]+(?:браузер|browser|x64|64-bit))?(?:\s*\((?:браузер|browser|x64|64-bit|64 бит)\))?$/i;
 const ghubPattern=/^(?:(?:logitech[ ._-]*)?(?:g[ ._-]*hub|lghub)(?: *\(logitech\))?|logitech *\(g[ ._-]*hub\)|(?:настройк[аи] мыш[иь]|мышь)[ :_-]+(?:logitech[ ._-]*)?g[ ._-]*hub)(?: *\((?:настройка мыши|мышь|mouse|gaming software|x64|64-bit|64 бит)\)|[ -]+(?:x64|64-bit))?$/i;
 // The native bridge accepts only one action every 500 ms. Leave a margin
 // before every catalog request AND the launch, just as Firefox already does.
 const ghBridgeDelay=650;
 // 4.0.52: NVIDIA Control Panel (not NVIDIA App, GeForce Experience or installers).
 const nvidiaPattern=/^(?:(?:nvidia[ :._-]+)?control[ ._-]*panel[ :._-]+nvidia|nvidia[ :._-]+control[ ._-]*panel|(?:панель[ ._-]+управления)[ :._-]+nvidia|nvidia[ :._-]+панель[ ._-]+управления|nvcplui|nvidia[ :._-]+cpl)(?: *\((?:nvidia|nvidia control panel|панель управления nvidia|x64|64-bit|64 бит)\))?$/i;
 function setNvidiaState(state){
  const b=document.getElementById('arenaNvidia');if(!b)return;
  const hints={checking:'Проверяем ярлык панели NVIDIA…',available:'Открыть панель управления NVIDIA',unavailable:'Панель управления NVIDIA недоступна. Нажмите для повторной проверки.',unknown:'Проверить и открыть панель управления NVIDIA'};
  b.dataset.availability=state;b.title=hints[state];b.setAttribute('aria-label',hints[state]);
 }
 function nvidiaNotice(state){
  ghNotice(state==='unavailable'?'Панель управления NVIDIA недоступна':'Не удалось подтвердить запуск панели NVIDIA',
   state==='unavailable'?'Добавьте разрешённый ярлык «Панель управления NVIDIA» в раздел «Программы» Runpad.':'Попробуйте ещё раз или проверьте ярлык в Runpad.');
 }
 // 4.0.19: check and launch G Hub without opening or navigating the catalog.
 function setGHubState(state){
  ghState=state;const b=document.getElementById('arenaGHub');if(!b)return;
  const hints={checking:'Проверка доступности Logitech G Hub…',available:'Запустить Logitech G Hub',unavailable:'На данном компьютере программа недоступна. Нажмите для подробностей.',unknown:'Доступность не подтверждена. Нажмите для повторной проверки.'};
  b.dataset.availability=state;b.title=hints[state];b.removeAttribute('aria-disabled');b.setAttribute('aria-label','Logitech G Hub. '+hints[state]);
 }
 function ghHideNotice(){clearTimeout(ghNoticeTimer);const n=document.getElementById('a419GHubNotice');if(n)n.hidden=true;}
 function ghNotice(message,detail){
  if(shaded)return;
  let n=document.getElementById('a419GHubNotice');
  if(!n){n=make('div','a419-gh-notice');n.id='a419GHubNotice';n.setAttribute('role','status');n.setAttribute('aria-live','polite');
   n.append(make('span','a419-gh-symbol','i'));const body=make('div','a419-gh-copy');body.append(make('strong','a419-gh-title'),make('small','a419-gh-detail'));n.append(body);
   const close=make('button','a419-gh-close','×');close.type='button';close.setAttribute('aria-label','Закрыть уведомление');close.onclick=ghHideNotice;n.append(close);document.body.append(n);
  }
  n.querySelector('.a419-gh-title').textContent=message;n.querySelector('.a419-gh-detail').textContent=detail||'';n.hidden=false;
  clearTimeout(ghNoticeTimer);ghNoticeTimer=setTimeout(ghHideNotice,4500);
 }
 function ghUnavailable(){ghNotice('На данном компьютере Logitech G Hub недоступен','Программа не добавлена в разрешённые ярлыки этого ПК.');}
 function ghUnknown(){ghNotice('Logitech G Hub недоступен','Не удалось подтвердить наличие разрешённого ярлыка.');}
 function ghSheetOrder(){
  const preferred=[],others=[];
  for(let i=0;i<Number(arenaBridge.getNumSheets);i++){
   const name=String(arenaBridge.getSheetName(i)).trim();if(isProviderSheet(name))continue;
   (/программ|утилит|софт|applications|programs|utilities|software|мыш|перифер/i.test(name)?preferred:others).push(i);
  }
  return preferred.concat(others);
 }
 // 4.0.57: capability hints are derived only from authorized native shortcuts.
 function topCapabilities(list){
  const out=Object.create(null);
  for(const x of list){const k=artKey(x);if(!k||!window.Arena55KnownGame||!window.Arena55KnownGame(k)||isProviderItem(x))continue;
   const c=out[k]||(out[k]={club:false,direct:false,personal:false});
   if(x.club){c.club=true;if(isSteamGame(x,k))c.personal=true;}
   else if(explicitPersonalSteamShortcut(x))c.personal=true;else c.direct=true;
  }
  return out;
 }
 let topTimer=0;
 function topSchedule(ms){clearTimeout(topTimer);topTimer=setTimeout(topStartProbe,ms);}
 function topStartProbe(){
  if(!window.Arena57ProfileUpdate)return;
  if(!host()||ghProbe||awaiting||shaded||(homeChooser&&!homeChooser.hidden)||mousePending||nvidiaPending||(root()&&!root().hidden)||document.getElementById('modal').style.display==='block'){topSchedule(5000);return;}
  const remaining=availableSheets().map(x=>x.i);if(!remaining.length){topSchedule(30000);return;}
  ghProbe={kind:'top',remaining,timer:0,phase:'catalog',incomplete:false,topItems:[]};ghNext();
 }
 function ghSchedule(ms){clearTimeout(ghTimer);ghTimer=setTimeout(ghStartProbe,ms);}
 function ghFinish(state,notify){
  const p=ghProbe;if(p)clearTimeout(p.timer);ghProbe=null;
  if(p&&p.kind==='top'){
   if(!p.incomplete&&!p.remaining.length&&!ghQueued&&!shaded&&state==='unavailable'){homeCache=p.topItems;homeCacheAt=Date.now();if(window.Arena57ProfileUpdate)window.Arena57ProfileUpdate(topCapabilities(p.topItems));}
   const queued=ghQueued;ghQueued=null;if(queued&&!shaded)setTimeout(queued,ghBridgeDelay);topSchedule(90000);ghSchedule(60000);return;
  }
  if(p&&p.kind==='nvidia'){
   setNvidiaState(state||'unknown');
   if(notify&&!shaded&&!ghQueued)nvidiaNotice(state);
   const queued=ghQueued;ghQueued=null;if(queued&&!shaded)queued();ghSchedule(60000);return;
  }
  if(p&&p.kind==='firefox'){if(notify&&!shaded&&!ghQueued)ghNotice(state==='unavailable'?'Mozilla Firefox недоступен':'Не удалось подтвердить запуск Firefox',state==='unavailable'?'В текущем профиле нет доступного ярлыка Firefox.':'Проверьте разрешённый ярлык в Runpad или обратитесь к администратору.');const queued=ghQueued;ghQueued=null;if(queued&&!shaded)queued();ghSchedule(60000);return;}
  if(p&&p.kind==='mouse'){if(notify&&!shaded&&!ghQueued)ghNotice('Настройка мыши недоступна',state==='unavailable'?'Откройте Пуск → Утилиты. Для запуска здесь администратор должен добавить ярлык «Настройка мыши ARENA» в Программы.':'Откройте Пуск → Настройки мыши или повторите попытку.');const queued=ghQueued;ghQueued=null;if(queued&&!shaded)queued();ghSchedule(60000);return;}
  if(state)setGHubState(state);
  if(p&&p.wantLaunch&&notify&&!shaded&&!ghQueued){if(state==='unavailable')ghUnavailable();else if(state==='unknown')ghUnknown();}
  const queued=ghQueued;ghQueued=null;if(queued&&!shaded)queued();
  ghSchedule(60000);
 }
 function ghNext(){
  const p=ghProbe;if(!p)return;
  if(shaded||ghQueued||document.getElementById('modal').style.display==='block'){ghFinish(ghState==='checking'?'unknown':null,false);return;}
  if(!p.remaining.length){ghFinish(p.incomplete?'unknown':'unavailable',true);return;}
  const i=p.remaining.shift();p.phase='catalog';p.sheet={i,name:String(arenaBridge.getSheetName(i)).trim()};
  const request=()=>{if(ghProbe!==p)return;if(shaded||ghQueued||document.getElementById('modal').style.display==='block'){ghFinish(ghState==='checking'?'unknown':null,false);return;}p.timer=setTimeout(()=>{if(ghProbe===p)ghFinish('unknown',true);},3000);try{arenaBridge.catalog(i);}catch(e){ghFinish('unknown',true);}};
  p.timer=setTimeout(request,ghBridgeDelay);
 }
 function ghProbeReply(m){
  const p=ghProbe;if(!p)return;clearTimeout(p.timer);
  if(shaded||ghQueued||document.getElementById('modal').style.display==='block'){ghFinish(ghState==='checking'?'unknown':null,false);return;}
  if(m.native||!Array.isArray(m.items)){if(p.kind!=='top'||!m.native)p.incomplete=true;ghNext();return;}
  if(p.kind==='top'){p.topItems.push(...m.items.filter(x=>x&&Number.isInteger(x.id)&&!isProviderItem(x)).map(x=>({...x,_nativeId:x.id,_sheet:p.sheet.i,_sheetName:p.sheet.name})));ghNext();return;}
  const pattern=p.kind==='nvidia'?nvidiaPattern:p.kind==='firefox'?firefoxPattern:p.kind==='mouse'?/^(?:настройк[аи] мыш[иь](?: arena)?|настройк[аи] мышки(?: arena)?|arena mouse(?: control)?|arena настройк[аи] мыши|bodymouse|arena-mouse|mouse settings)$/i:ghubPattern;
  const matches=m.items.filter(x=>x&&typeof x.name==='string'&&!isProviderItem(x)&&pattern.test(normalizeShortcut(x.name)));
  if(p.kind==='nvidia'&&matches.length>1){ghFinish('unknown',false);ghNotice('Найдено несколько ярлыков панели NVIDIA','Выберите нужный ярлык в разделе «Программы».');return;}
  if(p.kind==='firefox'&&matches.length>1){ghFinish('unknown',false);ghNotice('Найдено несколько ярлыков Firefox','Выберите нужный ярлык в разделе «Программы».');return;}
  const found=matches[0];
  if(!found){ghNext();return;}
  if(!p.wantLaunch){ghFinish('available',false);return;}
  // Launch only the matching shortcut ID from this fresh, permitted native catalog.
  if(found.id==null||m.epoch==null){ghFinish('unknown',true);return;}
  if(p.kind==='nvidia')setNvidiaState('available');else if(p.kind!=='mouse'&&p.kind!=='firefox')setGHubState('available');ghHideNotice();p.phase='launch';
  const launch=()=>{if(ghProbe!==p)return;if(shaded||ghQueued||document.getElementById('modal').style.display==='block'){ghFinish(null,false);return;}p.timer=setTimeout(()=>{if(ghProbe===p){const name=p.kind==='nvidia'?'панели NVIDIA':p.kind==='firefox'?'Firefox':p.kind==='mouse'?'настройки мыши':'Logitech G Hub';ghFinish('unknown',false);ghNotice('Запуск '+name+' не подтверждён','Попробуйте ещё раз или обратитесь к администратору.');}},8000);try{arenaBridge.launch(m.epoch,found.id);}catch(e){ghFinish('unknown',true);}};
  p.timer=setTimeout(launch,ghBridgeDelay);
 }
 function ghLaunchReply(m){
  const name=ghProbe&&ghProbe.kind==='nvidia'?'панель управления NVIDIA':ghProbe&&ghProbe.kind==='firefox'?'Firefox':ghProbe&&ghProbe.kind==='mouse'?'настройку мыши':'Logitech G Hub';ghFinish(m.launched?'available':'unknown',false);
  if(!m.launched)ghNotice('Не удалось запустить '+name,'Обратитесь к администратору клуба.');
 }
 function ghStartProbe(wantLaunch=false){
  if(nvidiaPending){if(wantLaunch)ghNotice('Logitech G Hub','Дождитесь открытия панели NVIDIA.');ghSchedule(1500);return;}
  if(mousePending){if(wantLaunch)ghNotice('Logitech G Hub','Дождитесь открытия настроек мыши.');ghSchedule(1500);return;}
  if(ghProbe){if(wantLaunch&&!ghProbe.kind)ghProbe.wantLaunch=true;return;}
  if(awaiting||shaded||(homeChooser&&!homeChooser.hidden)||(root()&&!root().hidden)||document.getElementById('modal').style.display==='block'){if(wantLaunch)ghNotice('Logitech G Hub','Закройте открытое окно и попробуйте ещё раз.');ghSchedule(1500);return;}
  if(!host()){setGHubState('unknown');if(wantLaunch)ghUnknown();ghSchedule(5000);return;}
  clearTimeout(ghTimer);
  try{const remaining=ghSheetOrder();if(!remaining.length){setGHubState('unknown');if(wantLaunch)ghUnknown();ghSchedule(5000);return;}ghProbe={remaining,timer:0,phase:'catalog',wantLaunch:!!wantLaunch,incomplete:false};ghNext();}catch(e){setGHubState('unknown');if(wantLaunch)ghUnknown();ghFinish('unknown',false);}
 }
 // 4.0.23: dispatch the fixed native mouse command, not a catalog search.
 let mousePending=false,nvidiaPending=false,nvidiaTimer=0;
 window.ArenaMouseOpen=function(){
  if(shaded||mousePending||nvidiaPending)return false;
  if(ghProbe){ghQueued=()=>window.ArenaMouseOpen();return false;}
  if(awaiting||(root()&&!root().hidden)||document.getElementById('modal').style.display==='block'){ghNotice('Настройка мыши','Закройте открытое окно и попробуйте ещё раз.');return false;}
  if(!host()){ghNotice('Настройка мыши недоступна','Нет связи с Runpad.');return false;}
  clearTimeout(ghTimer);mousePending=true;
  // Allow the native bridge's 500 ms message rate limit to expire after a probe.
  setTimeout(()=>{
   mousePending=false;
   if(!shaded&&!awaiting&&!ghProbe&&(!root()||root().hidden)&&document.getElementById('modal').style.display!=='block'){
    try{arenaBridge.doShellExec('arena2:mouse');}catch(e){ghNotice('Настройка мыши недоступна','Откройте Пуск → Утилиты или обратитесь к администратору.');}
   }
   ghSchedule(60000);
  },650);
  return false;
 };
 window.Arena416Quick=function(kind){
  if(shaded)return false;
  if(kind==='ghub'){
   // Always re-check on click: Runpad profiles and shortcuts may have changed.
   if(ghProbe&&ghProbe.kind){ghQueued=()=>window.Arena416Quick(kind);return false;}
   if(ghProbe&&ghProbe.phase==='launch')return false;
   if(ghProbe){ghProbe.wantLaunch=true;return false;}
   ghStartProbe(true);return false;
  }
  if(kind==='nvidia'){
   if(typeof arenaBridge.nvidiaOpen==='function'){
    if(nvidiaPending)return false;
    if(mousePending||awaiting||(root()&&!root().hidden)||document.getElementById('modal').style.display==='block'){ghNotice('Панель управления NVIDIA','Закройте открытое окно и попробуйте ещё раз.');return false;}
    if(!host()){setNvidiaState('unknown');ghNotice('Панель управления NVIDIA недоступна','Нет связи с Runpad.');return false;}
    if(ghProbe){ghQueued=()=>window.Arena416Quick(kind);return false;}
    clearTimeout(ghTimer);ghHideNotice();nvidiaPending=true;setNvidiaState('checking');
    // Preserve the native bridge rate limit. The native module authorizes its
    // exact fixed command and handles Windows package/desktop app activation.
    nvidiaTimer=setTimeout(()=>{
     if(shaded||awaiting||ghProbe||(root()&&!root().hidden)||document.getElementById('modal').style.display==='block'){nvidiaPending=false;setNvidiaState('unknown');ghSchedule(60000);return;}
     nvidiaTimer=setTimeout(()=>{nvidiaPending=false;setNvidiaState('unknown');ghNotice('Запуск панели NVIDIA не подтверждён','Попробуйте ещё раз или проверьте запуск панели из Windows.');ghSchedule(60000);},12000);
     try{arenaBridge.nvidiaOpen();}catch(e){clearTimeout(nvidiaTimer);nvidiaPending=false;setNvidiaState('unknown');ghNotice('Панель управления NVIDIA недоступна','Проверьте программу в Windows.');ghSchedule(60000);}
    },ghBridgeDelay);
    return false;
   }
   // Older native module: use only an already authorized Runpad shortcut.
   if(mousePending||awaiting||(root()&&!root().hidden)||document.getElementById('modal').style.display==='block'){ghNotice('Панель управления NVIDIA','Закройте открытое окно и попробуйте ещё раз.');return false;}
   if(!host()){setNvidiaState('unknown');ghNotice('Панель управления NVIDIA недоступна','Нет связи с Runpad.');return false;}
   if(ghProbe){if(ghProbe.kind!=='nvidia')ghQueued=()=>window.Arena416Quick(kind);return false;}
   clearTimeout(ghTimer);
   try{const remaining=ghSheetOrder();if(!remaining.length){setNvidiaState('unknown');nvidiaNotice('unknown');ghSchedule(5000);return false;}
    setNvidiaState('checking');ghProbe={kind:'nvidia',remaining,timer:0,phase:'catalog',wantLaunch:true,incomplete:false};ghNext();
   }catch(e){setNvidiaState('unknown');ghFinish('unknown',true);}
   return false;
  }
  if(kind!=='firefox')return false;
  if(nvidiaPending){ghNotice('Mozilla Firefox','Дождитесь открытия панели NVIDIA.');return false;}
  if(mousePending||awaiting||(root()&&!root().hidden)||document.getElementById('modal').style.display==='block'){ghNotice('Mozilla Firefox','Закройте открытое окно и попробуйте ещё раз.');return false;}
  if(!host()){ghNotice('Mozilla Firefox недоступен','Нет связи с Runpad.');return false;}
  if(ghProbe){if(ghProbe.kind!=='firefox')ghQueued=()=>window.Arena416Quick(kind);return false;}
  clearTimeout(ghTimer);
  try{ghProbe={kind:'firefox',remaining:ghSheetOrder(),timer:0,phase:'catalog',wantLaunch:true,incomplete:false};ghNext();}catch(e){ghFinish('unknown',true);}
  return false;
 };
 window.ArenaNvidiaResult=function(m){
  if(!nvidiaPending||!m||m.nvidiaLaunch!==true)return;
  clearTimeout(nvidiaTimer);nvidiaPending=false;
  const ok=m.launched===true;setNvidiaState(ok?'available':'unavailable');
  if(!ok&&!shaded)ghNotice('Панель управления NVIDIA не запустилась','Проверьте, открывается ли панель из меню Windows. Разрешения Windows не изменялись.');
  ghSchedule(60000);
 };
 const oldHome=window.home;window.home=function(){leave();return oldHome();};
 const oldShade=window.OnPageShaded;window.OnPageShaded=function(){oldShade();if(shaded){ghHideNotice();leave();}};
 window.addEventListener('load',()=>{if(!root())init();setGHubState('checking');ghSchedule(250);topSchedule(6000);const cards=document.getElementById('cards');if(cards)cards.addEventListener('click',e=>{if(shaded)return;const card=e.target.closest('.game');if(!card)return;card.classList.add('a418-pressed');clearTimeout(card._a418Timer);card._a418Timer=setTimeout(()=>card.classList.remove('a418-pressed'),220);},true);});
})();
