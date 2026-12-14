// Modern catalog; existing shortcuts and their real launch configuration stay native.
(function(){
 'use strict';
 let active=-1, epoch=0, items=[], awaiting=false;
 const originalClose=window.closePanel;
 const title={network:'Игры по сети',single:'Одиночные игры',programs:'Программы',all:'Все разделы',providers:'Выбор интернета'};
 const patterns={network:/^(игры по сети|сетевые игры|network games|lan games)$/i,single:/^(одиночные игры|бродилки|single player)$/i,programs:/^(программы|programs|applications)$/i,providers:/^(выбор интернета|переключение интернета|выбор провайдера)$/i};
 function make(tag,cls,text){let e=document.createElement(tag);if(cls)e.className=cls;if(text)e.textContent=text;return e;}
 function root(){return document.getElementById('arena31Catalog');}
 function leave(){active=-1;items=[];awaiting=false;if(root())root().hidden=true;}
 function init(){
  let e=make('div','a31catalog');e.id='arena31Catalog';e.hidden=true;
  e.innerHTML='<div class="a31head"><div><small>ARENA 5×5 / БИБЛИОТЕКА</small><h2 id="a31Title"></h2></div><button id="a31Back">← Главная</button></div><div id="a31Tabs"></div><div class="a31tools"><input id="a31Search" type="text" placeholder="Найти игру или программу"><button id="a31Native">Оригинальный раздел</button></div><div id="a31Note"></div><div id="a31Grid"></div>';
  document.getElementById('center').appendChild(e);
  document.getElementById('a31Back').onclick=leave;
  document.getElementById('a31Search').oninput=render;
  document.getElementById('a31Native').onclick=()=>{let i=active;leave();if(i>=0)arenaBridge.setSheetActive(i,true);};
  let net=make('button','','Открыть оригинальные ярлыки выбора интернета');net.style.width='100%';net.onclick=()=>window.sections('providers');document.getElementById('networkPanel').appendChild(net);
  let badge=make('span','a31badge','● WEBVIEW2 ACTIVE');document.getElementById('clock').appendChild(badge);
  const esc=e=>{if(e.key==='Escape')leave();};document.addEventListener('keydown',esc);
 }
 function note(s){document.getElementById('a31Note').textContent=s;}
 function list(){
  let tabs=document.getElementById('a31Tabs');tabs.replaceChildren();
  for(let i=0;i<arenaBridge.getNumSheets;i++){
   let b=make('button',i===active?'current':'',arenaBridge.getSheetName(i));b.onclick=()=>load(i);tabs.appendChild(b);
  }
 }
 function load(i){
  if(shaded||awaiting)return;
  active=i;items=[];epoch=0;awaiting=true;
  document.getElementById('a31Title').textContent=arenaBridge.getSheetName(i);
  document.getElementById('a31Search').value='';list();render();note('Загрузка оригинальных ярлыков Runpad…');
  arenaBridge.catalog(i);
  setTimeout(()=>{if(awaiting&&active===i){awaiting=false;note('Нет ответа. Выберите раздел ещё раз или откройте оригинальное окно.');}},3000);
 }
 function render(){
  let g=document.getElementById('a31Grid');g.replaceChildren();
  let q=document.getElementById('a31Search').value.trim().toLowerCase();
  for(let x of items){
   if(q&&!(x.name+' '+x.group).toLowerCase().includes(q))continue;
   let b=make('button','a31tile'), icon=make('span','a31mark',x.name.slice(0,2).toUpperCase());
   b.append(icon,make('strong','',x.name),make('small','',x.group||(x.club?'Клубный аккаунт':'Запуск')));
   b.onclick=()=>{if(awaiting||shaded)return;if(patterns.providers.test(arenaBridge.getSheetName(active).trim())){note('Для переключения выберите штатный ярлык в оригинальном окне.');let i=active;leave();arenaBridge.setSheetActive(i,true);return;}awaiting=true;note('Передаём запуск в Runpad…');arenaBridge.launch(epoch,x.id);setTimeout(()=>{if(awaiting){awaiting=false;note('Проверьте запуск в Runpad. Для повтора откройте раздел заново.');}},8000);};
   g.appendChild(b);
  }
 }
 window.Arena31Message=function(m){
  if(!root()||root().hidden||!awaiting)return;
  awaiting=false;
  if(m.catalog){
   if(m.native){note('Этот раздел содержит правила доступа. Откройте оригинальное окно.');return;}
   epoch=m.epoch;items=m.items||[];render();note(items.length?'Найдено: '+items.length:'Нет доступных ярлыков.');
  }else{
   items=[];render();note(m.launched?'Команда передана в Runpad.':'Список изменился или запуск недоступен.');
   if(active>=0){let i=active;setTimeout(()=>{if(root()&&!root().hidden&&active===i)load(i);},700);}
  }
 };
 window.sections=function(kind){
  if(shaded)return false;
  originalClose();if(!root())init();root().hidden=false;awaiting=false;items=[];epoch=0;active=-1;list();render();
  document.getElementById('a31Title').textContent=title[kind]||title.all;
  note('Выберите раздел.');let matches=[];
  for(let i=0;i<arenaBridge.getNumSheets;i++)if(patterns[kind]&&patterns[kind].test(arenaBridge.getSheetName(i).trim()))matches.push(i);
  if(matches.length===1)load(matches[0]);return false;
 };
 const oldHome=window.home;window.home=function(){leave();return oldHome();};
 const oldShade=window.OnPageShaded;window.OnPageShaded=function(){oldShade();if(shaded)leave();};
 window.addEventListener('load',()=>{if(!root())init();});
})();
