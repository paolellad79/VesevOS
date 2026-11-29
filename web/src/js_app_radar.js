/* ---- controllo "radar" delle app (sola lettura): disegno SVG secondo la grafica approvata (26/11/2026) e, sotto, la stessa
   informazione in tabella. Centro = questa scheda; anelli = segnale (ottimo, buono, debole, pessimo); raggi = collegamenti,
   colore e spessore dalla qualita; router = cerchio vuoto, dispositivo = cerchio pieno, numero dentro = salti;
   cornetto a sinistra del nome = scheda VesevOS. Nodi dal firmware: {n,s,p,q,rs?,ro,c,b,v} (vedi packages/vos_app_rt.h). ---- */
var RAD={anello:[210,160,110,60],spessore:[1.5,2,3,4],passo:0.55,cx:250,cy:250};

function radQual(q){
  return [t("pessimo"),t("debole"),t("buono"),t("ottimo")][q]||t("pessimo")
}

function radCtl(c){
  var id=esc(c.id);
  return '<span class="apl" id="apt_'+id+'">'+esc(c.l)+'</span><div class="rad" id="apc_'+id+'">'+
    '<svg class="radg" id="apr_'+id+'" viewBox="0 0 500 500" role="img" aria-labelledby="apt_'+id+
    '" aria-describedby="aprt_'+id+'"></svg>'+radLegenda()+
    '<table class="radt" id="aprt_'+id+'"><caption>'+esc(c.l)+'</caption><tbody></tbody></table></div>'
}

function radLegenda(){
  var x='<div class="radl">',q;
  for(q=3;q>=0;q--)x+='<span><svg width="24" height="8" aria-hidden="true"><line x1="0" y1="4" x2="24" y2="4" class="rq'+q+
    '" stroke-width="'+RAD.spessore[q]+'"/></svg>'+esc(radQual(q))+'</span>';
  x+='<span>'+esc(t("Cerchio vuoto = router, pieno = dispositivo; numero nel simbolo = salti"))+'</span>';
  x+='<span><svg width="16" height="16" aria-hidden="true"><use href="#i-cornetto"/></svg>'+
    esc(t("cornetto prima del nome = scheda VesevOS"))+'</span>';
  return x+'</div>'
}

/* posizioni: i nodi senza padre (o figli del centro) in cerchio intorno al centro, alla distanza dell'anello della qualita;
   gli altri accanto al loro padre, nella stessa direzione, alla distanza data dal segnale verso il padre (scalata) */
function radPosizioni(nodi){
  var centro="",pos={},figli={},messi={},primi=[],i,giro,fatto=true;
  nodi.forEach(function(d){if(d.s==0)centro=d.n});
  nodi.forEach(function(d){
    if(d.s==0)return;
    var p=d.p&&d.p!==centro?d.p:"";
    if(!p)primi.push(d);
    else (figli[p]=figli[p]||[]).push(d)
  });
  primi.forEach(function(d,k){
    var a=(-60+k*360/primi.length)*Math.PI/180,r=RAD.anello[d.q]||RAD.anello[0];
    pos[d.n]={x:RAD.cx+r*Math.cos(a),y:RAD.cy+r*Math.sin(a),a:a}
  });
  for(giro=0;giro<16&&fatto;giro++){                         /* livello per livello; 16 = salti massimi */
    fatto=false;
    for(i in figli){
      if(!pos[i]||messi[i])continue;
      messi[i]=1;
      fatto=true;
      figli[i].forEach(function(d,k){
        var m=figli[i].length,a=pos[i].a+(k-(m-1)/2)*0.38,r=(RAD.anello[d.q]||RAD.anello[0])*RAD.passo;
        pos[d.n]={x:pos[i].x+r*Math.cos(a),y:pos[i].y+r*Math.sin(a),a:a,p:i}
      })
    }
  }
  return pos
}

function radRuoli(d){
  var r=[];
  if(d.ro)r.push(t("router"));
  if(d.c)r.push(t("capo"));
  if(d.b)r.push(t("ponte"));
  return r
}

function radDisegna(svg,nodi){
  var pos=radPosizioni(nodi),cx=RAD.cx,cy=RAD.cy,lin="",sim="",eti="",fondo="",x0=0,y0=0,x1=520,y1=500,centro=null,q;
  for(q=0;q<4;q++)fondo+='<circle cx="'+cx+'" cy="'+cy+'" r="'+RAD.anello[q]+'" class="rb'+q+'"/>';
  for(q=0;q<4;q++)fondo+='<circle cx="'+cx+'" cy="'+cy+'" r="'+RAD.anello[q]+'" class="ran"'+(q?'':' stroke-dasharray="4 4"')+'/>';
  for(q=3;q>=0;q--)fondo+='<text x="'+(cx+RAD.anello[q]+3)+'" y="'+(cy-4)+'" class="ras">'+esc(radQual(q))+'</text>';
  nodi.forEach(function(d){
    if(d.s==0){centro=d;return}
    var p=pos[d.n];
    if(!p)return;
    var da=p.p?pos[p.p]:{x:cx,y:cy},x=p.x.toFixed(1),y=p.y.toFixed(1),dx=p.x>=cx,ruoli=radRuoli(d);
    lin+='<line x1="'+da.x.toFixed(1)+'" y1="'+da.y.toFixed(1)+'" x2="'+x+'" y2="'+y+'" class="rq'+d.q+'" stroke-width="'+
      RAD.spessore[d.q]+'"'+(d.q?'':' stroke-dasharray="5 3"')+'/>';
    if(d.c||d.b)sim+='<circle cx="'+x+'" cy="'+y+'" r="15" class="rev"/>';
    sim+='<circle cx="'+x+'" cy="'+y+'" r="10" class="'+(d.ro?'rro rq':'rdi rf')+d.q+'"/>'+
      '<text x="'+x+'" y="'+(p.y+4).toFixed(1)+'" class="'+(d.ro?'rnr':'rnd')+'" text-anchor="middle">'+(+d.s)+'</text>';
    /* a destra: etichetta accanto al simbolo; a sinistra: sopra il simbolo (come nella grafica), cosi non copre i raggi */
    var lx=dx?p.x+16:p.x-12,ly=dx?p.y+1:p.y-14,ry=dx?p.y+14:p.y-28,lar=d.n.length*6.6,cz=dx?lx:lx-lar-20;
    if(d.v)eti+='<use href="#i-cornetto" x="'+cz.toFixed(1)+'" y="'+(ly-13).toFixed(1)+'" width="16" height="16"/>';
    eti+='<text x="'+(dx&&d.v?lx+20:lx).toFixed(1)+'" y="'+ly.toFixed(1)+'" class="rno" text-anchor="'+(dx?'start':'end')+'">'+
      esc(d.n)+'</text>';
    if(ruoli.length)eti+='<text x="'+lx.toFixed(1)+'" y="'+ry.toFixed(1)+'" class="'+(d.c||d.b?'rru rce':'rru')+
      '" text-anchor="'+(dx?'start':'end')+'">'+esc(ruoli.join(" + "))+'</text>';
    x0=Math.min(x0,p.x-30-(dx?0:lar+20));
    x1=Math.max(x1,p.x+30+(dx?lar+20:0));
    y0=Math.min(y0,p.y-40);
    y1=Math.max(y1,p.y+24)
  });
  /* centro: solo capo e ponte sotto il simbolo (come nella grafica); il resto e in tabella */
  var cn=centro&&centro.n.length<=4?centro.n:"",sotto=centro?radRuoli({c:centro.c,b:centro.b}):[];
  if(centro&&!cn)sotto.unshift(centro.n);
  if(!centro)sotto=[t("questa scheda")];
  sim+='<circle cx="'+cx+'" cy="'+cy+'" r="16" class="rce0"/>'+(cn?'<text x="'+cx+'" y="'+(cy+4)+
    '" class="rcn" text-anchor="middle">'+esc(cn)+'</text>':'')+'<text x="'+cx+'" y="'+(cy+32)+
    '" class="rce" text-anchor="middle">'+esc(sotto.join(" + "))+'</text>';
  svg.setAttribute("viewBox",[x0,y0,x1-x0,y1-y0].map(function(n){return Math.round(n)}).join(" "));
  svg.innerHTML=fondo+lin+sim+eti
}

function radTabella(tb,nodi){
  var x='<tr><th scope="col">'+esc(t("Nome"))+'</th><th scope="col">'+esc(t("Salti"))+'</th><th scope="col">'+esc(t("Padre"))+
    '</th><th scope="col">'+esc(t("Segnale"))+'</th><th scope="col">RSSI (dBm)</th><th scope="col">'+esc(t("Ruolo"))+'</th></tr>';
  if(!nodi.length)x+='<tr><td colspan="6">'+esc(t("Nessun nodo"))+'</td></tr>';
  nodi.forEach(function(d){
    var r=radRuoli(d);
    if(d.v)r.push("VesevOS");
    x+='<tr><th scope="row">'+esc(d.n)+'</th><td>'+(+d.s)+'</td><td>'+esc(d.p||"-")+'</td><td>'+esc(radQual(d.q))+
      '</td><td>'+(d.rs===undefined?"-":+d.rs)+'</td><td>'+esc(r.join(", ")||"-")+'</td></tr>'
  });
  tb.innerHTML=x
}

/* dati nuovi dal firmware: si ridisegna solo se sono cambiati */
function apRadar(id,nodi){
  var box=$("apc_"+id),js=JSON.stringify(nodi);
  if(!box||box.getAttribute("data-r")===js)return;
  box.setAttribute("data-r",js);
  radDisegna($("apr_"+id),nodi);
  radTabella($("aprt_"+id).tBodies[0],nodi)
}
