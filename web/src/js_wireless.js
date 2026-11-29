/* Interruttore radio generale (Dispositivi > Interfacce > Radio).
   Usa il componente dei dispositivi (dvSw) e il modo aereo gia esistente (/api/airplane).
   Sotto, un interruttore per ogni radio presente (rfkill, /api/rfkill): le radio assenti non si mostrano. */
function radLoad(){
 var on=!(RN.n&&RN.n.air);
 $("rad_sw").innerHTML=dvSw(on,t("Radio generale"),"radSave("+(on?0:1)+")");
 rfLoad();
}

/* on = nuovo stato: acceso -> esce dal modo aereo; spento -> entra (fisso: solo a mano) */
function radSave(on){
 if(on) return radSend(0);
 dlg({title:t("Spegnere la radio?"),
  body:'<p style="margin:0">'+esc(t("Con la radio spenta la pagina non si raggiunge. Per riaccenderla: tasto fisico, seriale (airplane off) o regola nelle Automazioni."))+'</p>',
  ok:t("Spegni"), danger:true,
  onOk:function(){ radSend(1); return "" }})
}

function radSend(air){
 post("/api/airplane",{on:air,exit:3,param:0}).then(function(r){return r.json()}).then(function(j){
  if(!j.ok){ msg("radm",j.err,false); return }
  if(air) return;
  msg("radm",t("Salvato"),true);
  setTimeout(radLoad,600)
 }).catch(function(){ msg("radm",t("Errore"),false) })
}

/* ---- rfkill: una radio alla volta ---- */
function rfNome(n){
 if(n=="wifi")return t("Wi-Fi di casa");
 if(n=="hotspot")return t("Hotspot");
 if(n=="bluetooth")return t("Bluetooth");
 if(n=="thread")return t("Thread");
 return t("ESP-NOW")
}

/* s: 0 non presente, 1 non nel firmware, 2 attiva, 3 bloccata */
function rfDraw(j){
 var h="";
 (j.r||[]).forEach(function(x){
  if(x.s<2)return;
  var on=x.s==2;
  h+='<div><span>'+esc(rfNome(x.n))+'</span>'+dvSw(on,rfNome(x.n),"rfSave('"+x.n+"',"+(on?1:0)+")")+'</div>'
 });
 $("rf_sw").innerHTML=h;
 $("rf_h").className=h?"fhint":"fhint hide"
}

function rfLoad(){
 api("/api/rfkill").then(function(r){return r.json()}).then(rfDraw).catch(function(){})
}

/* blocca = 1 per bloccare. Wi-Fi di casa e hotspot: prima una conferma (la pagina puo non raggiungersi piu). */
function rfSave(n,blocca){
 if(!blocca||(n!="wifi"&&n!="hotspot")) return rfSend(n,blocca);
 dlg({title:t("Bloccare questa radio?"),
  body:'<p style="margin:0">'+esc(t("Se la pagina passa da questa radio non si raggiungera piu. Per sbloccarla: 1 click del tasto fisico o rfkill unblock dalla seriale."))+'</p>',
  ok:t("Blocca"), danger:true,
  onOk:function(){ rfSend(n,1); return "" }})
}

function rfSend(n,blocca){
 post("/api/rfkill",{radio:n,blocca:blocca}).then(function(r){return r.json()}).then(function(j){
  if(j.ok===false){ msg("radm",j.err,false); return }
  msg("radm",t("Salvato"),true);
  rfDraw(j)
 }).catch(function(){ msg("radm",t("Errore"),false) })
}
