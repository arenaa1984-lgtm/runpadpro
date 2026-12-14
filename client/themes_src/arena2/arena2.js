// ARENA 2.0: ES3-compatible with legacy Runpad HTML host.
var arenaHost=false,arenaShaded=false,arenaLast=0;
function A(id){return document.getElementById(id);}
function txt(id,s){var e=A(id);if(e)e.innerText=String(s);}
function prop(name){try{return window.external[name];}catch(e){return "";}}
function ArenaInit(){
  try{var n=window.external.getNumSheets;arenaHost=typeof n!="undefined";}catch(e){arenaHost=false;}
  ArenaResize();ArenaClock();OnStatusStringChanged();OnPageShaded();
  try{txt("machine",window.external.getMachineDesc+"  "+window.external.getMachineLoc);}catch(e){}
  window.setInterval(ArenaClock,1000);
}
function ArenaResize(){document.body.className=(document.documentElement.clientHeight<850||document.documentElement.clientWidth<1350)?"compact":"";}
function two(n){return n<10?"0"+n:""+n;}
function ArenaClock(){var d=new Date(),m=["янв","фев","мар","апр","май","июн","июл","авг","сен","окт","ноя","дек"];txt("time",two(d.getHours())+":"+two(d.getMinutes()));txt("date",d.getDate()+" "+m[d.getMonth()]);}
function OnStatusStringChanged(){try{txt("sessionStatus",window.external.getStatusString);}catch(e){}}
function OnActiveSheetChanged(){OnStatusStringChanged();}
function OnPageShaded(){try{arenaShaded=!!window.external.isPageShaded;}catch(e){arenaShaded=false;}if(arenaShaded)ArenaClose();A("hostShade").style.display=arenaShaded?"block":"none";}
function ArenaClose(){A("shade").style.display="none";A("modal").style.display="none";return false;}
function ArenaHome(){ArenaClose();return false;}
function openPanel(id,title){if(arenaShaded)return false;A("networkPanel").style.display="none";A("sectionsPanel").style.display="none";A("infoPanel").style.display="none";A(id).style.display="block";txt("modalTitle",title);A("shade").style.display="block";A("modal").style.display="block";return false;}
function ArenaNetwork(){return openPanel("networkPanel","Интернет / Сеть");}
function ArenaInfo(){txt("infoMachine",A("machine").innerText);txt("infoStatus",A("sessionStatus").innerText);return openPanel("infoPanel","Информация");}
function ArenaCheckHost(){
  try{var n=Number(window.external.getNumSheets);arenaHost=!isNaN(n)&&n>=0;return arenaHost;}catch(e){arenaHost=false;return false;}
}
function ArenaSections(gamesOnly){
  if(arenaShaded)return false;
  if(!ArenaCheckHost()){alert("Связь с Runpad недоступна.");return false;}
  var list=A("sectionList");while(list.firstChild)list.removeChild(list.firstChild);
  try{
    var total=Number(window.external.getNumSheets), best=-1, count=0;
    for(var i=0;i<total;i++){
      var name=String(window.external.getSheetName(i));
      if(gamesOnly && /^\s*(игры по сети|сетевые игры|network games|lan games)\s*$/i.test(name)){best=i;count++;}
      var b=document.createElement("button");b.innerText=name;b._index=i;
      b.onclick=function(){if(!arenaShaded){ArenaClose();window.external.setSheetActive(this._index,true);}return false;};list.appendChild(b);
    }
    if(gamesOnly&&count===1){ArenaClose();window.external.setSheetActive(best,true);return false;}
    if(!total)list.innerText="Нет доступных разделов.";
  }catch(e){list.innerText="Разделы недоступны";}
  return openPanel("sectionsPanel","Игры и программы");
}
function ArenaAction(action){
  if(arenaShaded)return false;
  if(!ArenaCheckHost()){alert("Запуск доступен внутри Runpad Pro.");return false;}
  var now=new Date().getTime();if(now-arenaLast<2500)return false;arenaLast=now;
  ArenaClose();
  try{window.external.doShellExec("arena2:"+action);}catch(e){arenaLast=0;alert("Команда Runpad недоступна.");}
  return false;
}
function ArenaSwitch(which){return ArenaAction(which);}
document.onkeydown=function(){if(window.event&&window.event.keyCode==27)ArenaClose();};
