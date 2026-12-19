// ES3; actual Runpad 2.1 bridge, no simulated network readings.
var shaded=false, last=0, slide=0, promoTimer=0, modalEpoch=0;
function A(x){return document.getElementById(x);}
function txt(id,s){if(A(id))A(id).innerText=String(s);}
function host(){try{var n=Number(window.arenaBridge.getNumSheets);return !isNaN(n)&&n>=0;}catch(e){return false;}}
function two(n){return n<10?'0'+n:''+n;}
function clock(){var d=new Date(),m=['янв','фев','мар','апр','май','июн','июл','авг','сен','окт','ноя','дек'];txt('time',two(d.getHours())+':'+two(d.getMinutes()));txt('date',d.getDate()+' '+m[d.getMonth()]);}
function ArenaInit(){ArenaResize();clock();OnStatusStringChanged();OnPageShaded();try{txt('machine',window.arenaBridge.getMachineDesc+' '+window.arenaBridge.getMachineLoc);}catch(e){}showSlide(0);window.setInterval(clock,1000);}
function ArenaResize(){document.body.className=(document.documentElement.clientHeight<850||document.documentElement.clientWidth<1400)?'compact':'';}
function OnStatusStringChanged(){try{txt('sessionStatus',window.arenaBridge.getStatusString);}catch(e){}}
function OnActiveSheetChanged(){OnStatusStringChanged();}
function OnPageShaded(){try{shaded=!!window.arenaBridge.isPageShaded;}catch(e){shaded=false;}if(shaded)closePanel();A('hostShade').style.display=shaded?'block':'none';}
function opacity(el,n){el.style.opacity=n;el.style.filter=n>=1?'':'alpha(opacity='+Math.round(n*100)+')';}
function animate(el,from,to,ms,callback){var stamp=(el._anim||0)+1;el._anim=stamp;var start=performance.now();function frame(){if(el._anim!==stamp)return;var f=Math.min(1,(performance.now()-start)/ms);opacity(el,from+(to-from)*f);if(f<1)window.setTimeout(frame,20);else if(callback)callback();}frame();}
function showSlide(n){if(promoTimer)window.clearTimeout(promoTimer);slide=(n+3)%3;for(var i=0;i<3;i++){var s=A('slide'+i);s._anim=(s._anim||0)+1;s.style.display=i===slide?'block':'none';A('dot'+i).className=i===slide?'current':'';}animate(A('slide'+slide),.25,1,240);promoTimer=window.setTimeout(function(){showSlide(slide+1);},12000);return false;}
function hoverCard(el,on){if(shaded)return;var old=el._move||0;el._move=old+1;var token=el._move;var from=parseFloat(el.style.top)||0,to=on?-5:0,start=performance.now();el.className=el.className.replace(/ hot/g,'')+(on?' hot':'');function step(){if(el._move!==token)return;var q=Math.min(1,(performance.now()-start)/160);el.style.top=Math.round(from+(to-from)*q)+'px';if(q<1)window.setTimeout(step,20);}step();}
function closePanel(){modalEpoch++;A('modal').classList.remove('a412-rules-open');A('modal')._anim=(A('modal')._anim||0)+1;A('modal').style.display='none';A('shade').style.display='none';ArenaTopMark(ArenaTopBase);return false;}
var ArenaTopBase='home';
function ArenaTopMark(kind){
 var ids={home:'a52NavHome',all:'a52NavAll',online:'a52NavOnline',network:'arenaNetworkNav',programs:'a52NavPrograms',info:'a52NavInfo'};
 for(var k in ids){if(!Object.prototype.hasOwnProperty.call(ids,k))continue;var b=A(ids[k]);if(b){b.className=k===kind?'selected':'';b.setAttribute('aria-current',k===kind?'page':'false');}}
}
function ArenaTopBaseMark(kind){ArenaTopBase=kind;ArenaTopMark(kind);}
function ArenaTopNav(kind){
 if(shaded)return false;
 if(kind==='home')return home();
 if(kind==='network'){var r=network();ArenaTopMark(kind);return r;}
 if(kind==='info'){var r=info();ArenaTopMark(kind);return r;}
 if(kind==='all'||kind==='online'||kind==='programs'){
  var r=sections(kind);if(typeof window.Arena31Message!=='function')ArenaTopMark(kind);return r;
 }
 return false;
}
function home(){ArenaTopBaseMark('home');return closePanel();}
function panel(id,title){if(shaded)return false;modalEpoch++;A('modal').classList.toggle('a412-rules-open',id==='rulesPanel');var all=['networkPanel','sectionsPanel','infoPanel','rulesPanel'];for(var i=0;i<all.length;i++)A(all[i]).style.display=all[i]===id?'block':'none';txt('modalTitle',title);A('shade').style.display='block';A('modal').style.display='block';animate(A('modal'),.12,1,200);return false;}
function network(){return panel('networkPanel','Интернет / Сеть');}
function info(){txt('infoMachine',A('machine').innerText);txt('infoStatus',A('sessionStatus').innerText);return panel('infoPanel','Информация');}
// ARENA 4.0.38: provider navigation is separate from the game/program catalog.
function ArenaProviderLabel(value){
 var key=String(value==null?'':value).toLowerCase().replace(/ё/g,'е').replace(/[^a-zа-я0-9]/g,'');
 // A controller label can include prefixes, punctuation, room suffixes or invisible marks.
 // Keep the normal «Интернет» section (web browsers) and ordinary network games.
 return /(?:выборинтернет|переключ(?:ение|ить|атель)интернет|сменаинтернет|выборпровайдер|переключ(?:ение|ить|атель)провайдер|сменапровайдер|интернетвыбор|интернетпереключение|выборсети|переключениесети|internetselection|selectinternet|chooseinternet|switchinternet|internetswitch|providerselection|selectprovider|chooseprovider|switchprovider|ispswitch|ispselection|selectisp|switchisp)/.test(key);
}
function sections(kind){if(shaded)return false;if(!host()){alert('Связь с Runpad недоступна.');return false;}var list=A('sectionList');while(list.firstChild)list.removeChild(list.firstChild);try{var n=Number(window.arenaBridge.getNumSheets), matches=[],i,name;for(i=0;i<n;i++){name=String(window.arenaBridge.getSheetName(i));if(ArenaProviderLabel(name))continue;if((kind==='network'&&/^\s*(игры по сети|сетевые игры|network games|lan games)\s*$/i.test(name))||(kind==='online'&&/^\s*(онлайн[\s\-–—]*игры|игры[\s\-–—]*онлайн|online[\s\-–—]*games|online[\s\-–—]*игры|игры[\s\-–—]*online|онлайн|online)\s*$/i.test(name))||(kind==='single'&&/^\s*(одиночные игры|бродилки|single player)\s*$/i.test(name))||(kind==='programs'&&/^\s*(программы|интернет|programs|applications)\s*$/i.test(name)))matches.push(i);var b=document.createElement('button');b.innerText=name;b._index=i;b.onclick=function(){if(!shaded){closePanel();window.arenaBridge.setSheetActive(this._index,true);}return false;};list.appendChild(b);}if(matches.length===1){closePanel();window.arenaBridge.setSheetActive(matches[0],true);return false;}if(!n)list.innerText='Нет доступных разделов.';}catch(e){list.innerText='Разделы недоступны';}return panel('sectionsPanel','Игры и программы');}
function gameAction(cmd,el){if(shaded)return false;opacity(el,.55);window.setTimeout(function(){opacity(el,1);action(cmd);},130);return false;}
function action(cmd){if(shaded)return false;if(!host()){alert('Запуск доступен внутри Runpad Pro.');return false;}var now=performance.now();if(now-last<2300)return false;last=now;closePanel();try{window.arenaBridge.doShellExec('arena2:'+cmd);}catch(e){last=0;alert('Команда Runpad недоступна. Установите ARENA 2.1.');}return false;}
document.onkeydown=function(e){e=e||window.event;if(e&&e.keyCode===27)closePanel();};

// Social links use the existing Runpad URL action, not the embedded desktop browser.
function socialOpen(kind){
 if(shaded)return false;
 var link=(typeof arenaSocialLinks!=='undefined')?arenaSocialLinks[kind]:'';
 if(!link||!(kind==='reviews'?/^https:\/\/2gis\.kz\//i.test(link):kind==='instagram'&&/^https:\/\/(www\.)?instagram\.com\//i.test(link))){alert('Ссылка не настроена.');return false;}
 if(!host()){alert('Откройте оболочку Runpad.');return false;}
 try{window.arenaBridge.doShellExec(link);}catch(e){alert('Не удалось открыть сайт. Проверьте доступность браузера.');}
 return false;
}
function socialKey(e,kind){e=e||window.event;if(e&&(e.keyCode===13||e.keyCode===32)){e.returnValue=false;return socialOpen(kind);}return true;}

function hoverCard(el,on){}
