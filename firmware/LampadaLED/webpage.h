// Lamp web app (served by the ESP32). English by default, Italian selectable.
#pragma once
#include <Arduino.h>

static const char INDEX_HTML[] PROGMEM = R"rawliteral(<!doctype html>
<html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>LED Lamp</title>
<style>
:root{--bg:#111316;--card:#1b1e23;--line:#2c3038;--tx:#e9ecf1;--mut:#8b93a1;--ac:#ffb35c}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--tx);font:16px system-ui,sans-serif}
main{max-width:560px;margin:0 auto;padding:16px}
h1{font-size:20px;margin:4px 0 16px;display:flex;justify-content:space-between;align-items:center;gap:8px}
h1 .r{display:flex;gap:8px;align-items:center}
h3{font-size:15px;margin:0 0 10px;color:var(--mut);font-weight:600;letter-spacing:.02em;text-transform:uppercase}
.card{background:var(--card);border:1px solid var(--line);border-radius:14px;padding:14px;margin-bottom:12px}
.row{display:flex;align-items:center;gap:8px;margin:8px 0;flex-wrap:wrap}.row>label{flex:0 0 100px;color:var(--mut);font-size:14px}
input[type=range]{flex:1;accent-color:var(--ac);min-width:120px}
input[type=text],input[type=password],input[type=number],select{flex:1;min-width:0;background:#0d0f12;color:var(--tx);border:1px solid var(--line);border-radius:8px;padding:8px;font-size:15px}
.fx{display:grid;grid-template-columns:repeat(3,1fr);gap:8px}
button{background:#262a31;color:var(--tx);border:1px solid var(--line);border-radius:10px;padding:9px 8px;font-size:14px;cursor:pointer}
button.on{background:var(--ac);color:#1a1205;border-color:var(--ac);font-weight:600}
.pw{width:64px;height:34px;border-radius:17px;padding:0;font-weight:700}
.lg{display:flex;border:1px solid var(--line);border-radius:17px;overflow:hidden}.lg button{border:0;border-radius:0;padding:7px 10px;font-size:13px}
.sw{display:flex;gap:6px;flex-wrap:wrap;align-items:center}.sw span{width:28px;height:28px;border-radius:50%;border:2px solid var(--line);cursor:pointer}
.sw span.sel{border-color:#fff}
.cur{width:28px;height:28px;border-radius:50%;border:2px solid #fff;outline:2px solid var(--line);flex:0 0 28px}
input.hs{-webkit-appearance:none;appearance:none;height:26px;border-radius:13px;border:1px solid var(--line);margin:4px 0;touch-action:none}
input.hs::-webkit-slider-thumb{-webkit-appearance:none;width:30px;height:30px;border-radius:50%;background:#fff;border:3px solid #111;box-shadow:0 0 0 1px #fff}
input.hs::-moz-range-thumb{width:26px;height:26px;border-radius:50%;background:#fff;border:3px solid #111}
input.hue{background:linear-gradient(to right,#f00,#ff0,#0f0,#0ff,#00f,#f0f,#f00)}
details summary{cursor:pointer;color:var(--tx);font-size:16px;font-weight:600}small,.mut{color:var(--mut);font-size:13px}
details h3{margin-top:16px}
.big{font-size:28px;font-variant-numeric:tabular-nums;font-weight:600}
canvas{width:100%;aspect-ratio:4/1;touch-action:none;border-radius:8px;background:#0b0c0e;display:block}
</style></head><body><main>
<h1><span data-i="title">LED Lamp</span><span class="r"><span class="lg"><button id="len">EN</button><button id="lit">IT</button></span><button id="pw" class="pw">ON</button></span></h1>

<div class="card">
 <div class="row"><label data-i="bri">Brightness</label><input id="bri" type="range" min="1" max="255"></div>
 <div class="row"><label><span data-i="spd">Speed</span> <span id="spdl"></span></label><input id="spd" type="range" min="0" max="255"></div>
 <div class="row"><label data-i="col">Colour</label><div class="sw" id="sw"></div></div>
 <div class="row"><label data-i="hue">Hue</label><input id="hue" class="hs hue" type="range" min="0" max="359"></div>
 <div class="row"><label data-i="sat">White ↔ colour</label><input id="sat" class="hs" type="range" min="0" max="100"></div>
 <small data-i="colh">The colour is used by Solid, Breathing, Rain, Text and Timer. Pick a dot or slide the two bars for any colour.</small>
</div>

<div class="card"><h3 data-i="fx">Effects</h3><div class="fx" id="fx"></div></div>

<div class="card"><h3 data-i="txt">Text</h3>
 <div class="row"><input id="txt" type="text" maxlength="90"><button id="txtb" data-i="show">Show</button></div>
 <div class="row"><label data-i="trb">Rainbow text</label><button id="trb">Off</button></div>
 <small data-i="txth">Type &lt;3 for a heart. Accented letters become plain letters.</small>
</div>

<div class="card"><h3 data-i="tmr">Timer</h3>
 <div class="row"><span class="big" id="trem">--:--</span></div>
 <div class="row" id="tq"></div>
 <div class="row"><input id="tmin" type="number" min="1" max="99" style="max-width:90px"><small data-i="min">minutes</small><button id="tgo" data-i="start">Start</button><button id="tstop" data-i="stop">Stop</button></div>
 <small data-i="tmrh">Also with three taps on the top (uses the last duration).</small>
</div>

<div class="card"><h3 data-i="drw">Drawing</h3>
 <canvas id="cv" width="640" height="160"></canvas>
 <div class="mut" style="text-align:center;margin-top:4px" data-i="drwh">▲ the middle of the grid is the front of the lamp</div>
 <div class="row"><div class="sw" id="psw"></div></div>
 <div class="row"><label data-i="hue">Hue</label><input id="phue" class="hs hue" type="range" min="0" max="359"></div>
 <div class="row"><label data-i="sat">White ↔ colour</label><input id="psat" class="hs" type="range" min="0" max="100"></div>
 <div class="row"><button id="er" data-i="erase">Eraser</button><button id="fill" data-i="fill">Fill</button><button id="clr" data-i="clear">Clear</button></div>
 <div class="row"><small style="flex:0 0 52px" data-i="save">Save</small><button data-s="0">1</button><button data-s="1">2</button><button data-s="2">3</button><button data-s="3">4</button></div>
 <div class="row"><small style="flex:0 0 52px" data-i="load">Load</small><button data-l="0">1</button><button data-l="1">2</button><button data-l="2">3</button><button data-l="3">4</button></div>
</div>

<div class="card"><details id="dgen"><summary data-i="gen">General settings</summary>
 <h3 data-i="lang">Language</h3>
 <div class="row"><select id="lsel"><option value="en">English</option><option value="it">Italiano</option></select></div>
 <h3 data-i="wifi">Wi-Fi</h3>
 <form method="post" action="/api/wifi">
  <div class="row"><label data-i="net">Network</label><input name="ssid" id="ssid" type="text"></div>
  <div class="row"><label data-i="pass">Password</label><input name="pass" type="password"></div>
  <div class="row"><label></label><button data-i="savers">Save and restart</button></div>
 </form>
 <h3 data-i="front">Front of the lamp</h3>
 <div class="row"><input id="rot" type="range" min="0" max="31"></div>
 <small data-i="fronth">Turns all effects around the cylinder, so text starts where you look at the lamp.</small>
 <h3 data-i="touch">Touch controls</h3>
 <small data-i="touchh">1 tap: on/off · 2 taps: next effect · 3 taps: timer · hold: brightness</small>
 <div class="row" style="margin-top:14px"><button id="rst" data-i="rst">Restart lamp</button></div>
</details></div>

<div class="card"><details id="dadv"><summary data-i="adv">Advanced settings</summary>
 <h3 data-i="pwr">Power</h3>
 <div class="row"><label data-i="ma">Max current</label><input id="ma" type="number" min="300" max="10000" step="100"><small>mA</small></div>
 <small id="usbn"></small>
 <div class="row"><label data-i="txp">Wi-Fi TX power</label><select id="txp">
  <option value="8">2 dBm</option><option value="20">5 dBm</option><option value="34" data-i="txrec">8.5 dBm (recommended)</option>
  <option value="52">13 dBm</option><option value="68">17 dBm</option><option value="78">19.5 dBm</option></select></div>
 <h3 data-i="mtx">LED matrix</h3>
 <div class="row"><label data-i="test">Test</label><button id="test" data-i="testb">Orientation test</button></div>
 <small data-i="testh">In the test the letter R must read correctly and the blue arrow must point up.</small>
 <div class="row"><label data-i="mir">Mirror</label><button id="flx" data-i="hor">Horizontal</button><button id="fly" data-i="ver">Vertical</button></div>
 <div class="row"><label data-i="wir">Wiring</label><select id="colm"><option value="1" data-i="wcol">By columns (typical 8x32)</option><option value="0" data-i="wrow">By rows</option></select></div>
 <h3 data-i="tsen">Touch sensor</h3>
 <div class="row"><label data-i="out">Output</label><select id="th"><option value="1" data-i="thh">Active high (pad A open)</option><option value="0" data-i="thl">Active low (pad A closed)</option></select></div>
 <h3 data-i="diag">Diagnostics</h3>
 <div class="mut" id="diag" style="line-height:1.7"></div>
 <div class="row"><button id="dcopy" data-i="dcopy">Copy diagnostics</button></div>
 <h3 data-i="fw">Firmware</h3>
 <form method="post" action="/update" enctype="multipart/form-data">
  <div class="row"><input type="file" name="fw" accept=".bin"><button data-i="upd">Update</button></div>
 </form>
 <small data-i="fwh">Use the file LampadaLED_aggiornamento.bin.</small>
</details></div>
<p class="mut" id="st"></p>
</main>
<script>
const $=id=>document.getElementById(id);let S={},busy=0,tmr={},trAt=0,L='en';
const I18N={it:{title:'Lampada LED',bri:'Luminosità',spd:'Velocità',col:'Colore',
 colh:'Il colore vale per Tinta unita, Respiro, Pioggia, Testo e Timer. Tocca un pallino o fai scorrere le due barre per qualsiasi colore.',hue:'Tonalità',sat:'Bianco ↔ colore',
 fx:'Effetti',txt:'Testo',show:'Mostra',trb:'Testo arcobaleno',txth:'Scrivi <3 per un cuore. Gli accenti diventano lettere semplici.',
 tmr:'Timer',min:'minuti',start:'Avvia',stop:'Ferma',tmrh:'Anche con tre tocchi sul tappo (usa l\'ultima durata).',
 drw:'Disegno',drwh:'▲ il centro della griglia è il fronte della lampada',erase:'Gomma',fill:'Riempi',clear:'Pulisci',save:'Salva',load:'Carica',
 gen:'Impostazioni generali',lang:'Lingua',wifi:'Wi-Fi',net:'Rete',pass:'Password',savers:'Salva e riavvia',
 front:'Fronte della lampada',fronth:'Ruota tutti gli effetti attorno al cilindro, così il testo parte dal lato da cui guardi la lampada.',
 touch:'Comandi touch',touchh:'1 tocco: acceso/spento · 2 tocchi: effetto successivo · 3 tocchi: timer · tieni premuto: luminosità',
 rst:'Riavvia la lampada',adv:'Impostazioni avanzate',pwr:'Alimentazione',ma:'Max corrente',txp:'Potenza Wi-Fi',txrec:'8.5 dBm (consigliato)',
 mtx:'Matrice LED',test:'Test',testb:'Test orientamento',testh:'Nel test la lettera R deve leggersi dritta e la freccia blu puntare in alto.',
 mir:'Specchia',hor:'Orizzontale',ver:'Verticale',wir:'Cablaggio',wcol:'A colonne (8x32 tipico)',wrow:'A righe',
 tsen:'Sensore touch',out:'Uscita',thh:'Attiva alta (pad A aperto)',thl:'Attiva bassa (pad A chiuso)',
 diag:'Diagnostica',dcopy:'Copia diagnostica',fw:'Firmware',upd:'Aggiorna',fwh:'Usa il file LampadaLED_aggiornamento.bin.',
 on:'Sì',off:'No',usb:'Collegata a un computer via USB: limite ridotto a 400 mA.',copied:'Copiata ✓',copyp:'Copia il testo:',
 nowifi:'non collegata al Wi-Fi',sig:'segnale',apon:'rete di configurazione attiva',
 dUp:'Accesa da',dRr:'Ultimo riavvio',dSig:'Segnale Wi-Fi',dCh:'canale',dNc:'non collegata',dDisc:'Disconnessioni',dLast:'ultima',
 dMem:'Memoria libera',dMin:'minimo',dVer:'Versione',days:'g',q:['ottimo','buono','debole','molto debole'],
 rr:{poweron:'accensione',sw:'riavvio software',panic:'errore (crash)',wdt:'watchdog',brownout:'calo di tensione',ext:'pulsante reset',other:'altro'},
 fxn:{solid:'Tinta unita',rainbow:'Arcobaleno',spiral:'Spirale',breath:'Respiro',fire:'Fuoco',plasma:'Plasma',rain:'Pioggia',twinkle:'Scintille',
  lava:'Lava',ocean:'Oceano',text:'Testo',dna:'DNA',barber:'Barbiere',aquarium:'Acquario',life:'Gioco della vita',snake:'Serpente',
  candle:'Candela',aurora:'Aurora',fireworks:'Fuochi d\'artificio',timer:'Timer',draw:'Disegno'}},
 en:{on:'On',off:'Off',usb:'Connected to a computer over USB: limit lowered to 400 mA.',copied:'Copied ✓',copyp:'Copy this text:',
 nowifi:'not connected to Wi-Fi',sig:'signal',apon:'setup network active',
 dUp:'Running for',dRr:'Last restart',dSig:'Wi-Fi signal',dCh:'channel',dNc:'not connected',dDisc:'Disconnections',dLast:'last',
 dMem:'Free memory',dMin:'minimum',dVer:'Version',days:'d',q:['excellent','good','weak','very weak'],
 rr:{poweron:'power on',sw:'software restart',panic:'error (crash)',wdt:'watchdog',brownout:'voltage drop',ext:'reset button',other:'other'},
 fxn:{solid:'Solid',rainbow:'Rainbow',spiral:'Spiral',breath:'Breathing',fire:'Fire',plasma:'Plasma',rain:'Rain',twinkle:'Twinkle',
  lava:'Lava',ocean:'Ocean',text:'Text',dna:'DNA',barber:'Barber pole',aquarium:'Aquarium',life:'Game of Life',snake:'Snake',
  candle:'Candle',aurora:'Aurora',fireworks:'Fireworks',timer:'Timer',draw:'Drawing'}}};
const EN={};document.querySelectorAll('[data-i]').forEach(e=>EN[e.dataset.i]=e.textContent);
function t(k){return (I18N[L]&&I18N[L][k]!==undefined)?I18N[L][k]:(I18N.en[k]!==undefined?I18N.en[k]:EN[k])}
function applyLang(l){L=l==='it'?'it':'en';document.documentElement.lang=L;
 document.querySelectorAll('[data-i]').forEach(e=>e.textContent=L==='it'&&I18N.it[e.dataset.i]!==undefined?I18N.it[e.dataset.i]:EN[e.dataset.i]);
 document.title=t('title');$('len').classList.toggle('on',L==='en');$('lit').classList.toggle('on',L==='it');$('lsel').value=L;
 try{localStorage.setItem('lang',L)}catch(e){}
 $('fx').innerHTML='';if(S.fxk)draw()}
function setLang(l){applyLang(l);q({lang:L})}
try{const s=localStorage.getItem('lang');if(s)applyLang(s)}catch(e){}
function q(o){busy=1;return fetch('/api/set?'+new URLSearchParams(o)).then(r=>r.json()).then(j=>{S=j;trAt=Date.now();draw()}).finally(()=>busy=0)}
function deb(k,v){clearTimeout(tmr[k]);tmr[k]=setTimeout(()=>{tmr[k]=0;q({[k]:v})},120)}
function act(el){return document.activeElement===el}
function mult(v){const m=Math.pow(2,(v-150)/50).toFixed(2).replace(/\.?0+$/,'');return (L==='it'?m.replace('.',','):m)+'×'}
let langSynced=0;
function draw(){
 if(!langSynced&&S.lang){langSynced=1;if(S.lang!==L)applyLang(S.lang)}
 $('pw').textContent=S.on?'ON':'OFF';$('pw').classList.toggle('on',!!S.on);
 if(!act($('bri')))$('bri').value=S.bri;
 if(!act($('spd')))$('spd').value=S.spd;
 $('spdl').textContent=mult($('spd').value);
 [...$('sw').querySelectorAll('span[data-c]')].forEach(s=>s.classList.toggle('sel',s.dataset.c===S.col));
 $('cur').style.background='#'+S.col;
 if(!act($('hue'))&&!act($('sat'))&&!tmr.col)setBars(S.col);
 if(!act($('txt')))$('txt').value=S.txt;
 $('trb').textContent=S.trb?t('on'):t('off');$('trb').classList.toggle('on',!!S.trb);
 if(!act($('ssid')))$('ssid').value=S.ssid;
 if(!act($('ma')))$('ma').value=S.ma;
 if(!act($('tmin')))$('tmin').value=S.tmin;
 if(!act($('rot')))$('rot').value=S.rot;
 $('txp').value=S.txp;$('colm').value=S.colm;$('th').value=S.th;
 $('flx').classList.toggle('on',!!S.flx);$('fly').classList.toggle('on',!!S.fly);$('test').classList.toggle('on',!!S.test);
 $('usbn').textContent=S.usb?t('usb'):'';
 const f=$('fx');if(!f.children.length)S.fxk.forEach((k,i)=>{const b=document.createElement('button');b.textContent=t('fxn')[k]||k;b.onclick=()=>q({fx:i});f.appendChild(b)});
 [...f.children].forEach((b,i)=>b.classList.toggle('on',i===S.fx&&S.on));
 $('st').textContent='v'+S.ver+(S.ip?' · '+S.ip+' · '+t('sig')+' '+S.rssi+' dBm':' · '+t('nowifi'))+(S.ap?' · '+t('apon'):'');
 $('diag').innerText=diagText();
 tick();
}
function dur(s){const d=Math.floor(s/86400),hh=Math.floor(s%86400/3600),m=Math.floor(s%3600/60);return (d?d+' '+t('days')+' ':'')+hh+' h '+m+' min'}
function diagText(){if(S.up===undefined)return'';const qq=t('q'),qi=S.rssi>-60?0:S.rssi>-70?1:S.rssi>-80?2:3;
 return t('dUp')+': '+dur(S.up)+'\n'+t('dRr')+': '+(t('rr')[S.rr]||S.rr)+'\n'+t('dSig')+': '+(S.ip?S.rssi+' dBm ('+qq[qi]+'), '+t('dCh')+' '+S.chn:t('dNc'))+
 '\n'+t('dDisc')+': '+S.disc+(S.dr?' ('+t('dLast')+': '+S.dr+')':'')+'\n'+t('dMem')+': '+Math.round(S.heap/1024)+' KB ('+t('dMin')+' '+Math.round(S.mheap/1024)+' KB)\n'+t('dVer')+': '+S.ver}
function tick(){
 if(S.tr===undefined)return;
 let r=S.tr<0?-1:Math.max(0,S.tr-Math.floor((Date.now()-trAt)/1000));
 $('trem').textContent=r<0?'--:--':String(Math.floor(r/60)).padStart(2,'0')+':'+String(r%60).padStart(2,'0');
}
// colour row: preset swatches + current colour; below, hue and white-to-colour bars
function swatches(el,list,cb){list.forEach(c=>{const s=document.createElement('span');s.dataset.c=c;s.style.background='#'+c;s.onclick=()=>cb(c);el.appendChild(s)})}
function hs2hex(h,s){s/=100;const f=n=>{const k=(n+h/60)%6;return Math.round(255*(1-s*Math.max(0,Math.min(k,4-k,1))))};
 return [f(5),f(3),f(1)].map(v=>v.toString(16).padStart(2,'0')).join('').toUpperCase()}
function hex2hs(c){const r=parseInt(c.slice(0,2),16)/255,g=parseInt(c.slice(2,4),16)/255,b=parseInt(c.slice(4,6),16)/255;
 const mx=Math.max(r,g,b),mn=Math.min(r,g,b),d=mx-mn;let h=0;
 if(d){h=mx===r?((g-b)/d)%6:mx===g?(b-r)/d+2:(r-g)/d+4;h=Math.round(h*60);if(h<0)h+=360}
 return [h,mx?Math.round(d/mx*100):0]}
// two bars (hue + white-to-colour); cb gets RRGGBB
function hsBars(hi,si,cb){const paint=()=>{si.style.background='linear-gradient(to right,#fff,#'+hs2hex(+hi.value,100)+')'};
 const ch=()=>{paint();cb(hs2hex(+hi.value,+si.value))};hi.oninput=ch;si.oninput=ch;
 return c=>{const [h,s]=hex2hs(c);if(s>0)hi.value=h;si.value=s;paint()}}
const SW=['FFB060','FFFFFF','FF2000','FF7A00','FFE000','00E040','00C8FF','2040FF','A020FF','FF20A0'];
swatches($('sw'),SW,c=>q({col:c}));
{const c=document.createElement('span');c.className='cur';c.id='cur';c.style.cursor='default';$('sw').appendChild(c)}
const setBars=hsBars($('hue'),$('sat'),c=>{S.col=c;$('cur').style.background='#'+c;
 [...$('sw').querySelectorAll('span[data-c]')].forEach(s=>s.classList.remove('sel'));deb('col',c)});
$('pw').onclick=()=>q({on:S.on?0:1});
$('len').onclick=()=>setLang('en');$('lit').onclick=()=>setLang('it');$('lsel').onchange=e=>setLang(e.target.value);
$('bri').oninput=e=>deb('bri',e.target.value);
$('spd').oninput=e=>{$('spdl').textContent=mult(e.target.value);deb('spd',e.target.value)};
$('rot').oninput=e=>deb('rot',e.target.value);
$('txtb').onclick=()=>q({txt:$('txt').value,fx:S.fxk?S.fxk.indexOf('text'):10});
$('trb').onclick=()=>q({trb:S.trb?0:1});
$('ma').onchange=e=>q({ma:e.target.value});$('txp').onchange=e=>q({txp:e.target.value});
$('colm').onchange=e=>q({colm:e.target.value});$('th').onchange=e=>q({th:e.target.value});
$('flx').onclick=()=>q({flx:S.flx?0:1});$('fly').onclick=()=>q({fly:S.fly?0:1});$('test').onclick=()=>q({test:S.test?0:1});
$('rst').onclick=()=>fetch('/api/restart');
$('dcopy').onclick=()=>{const x=diagText();(navigator.clipboard?navigator.clipboard.writeText(x):Promise.reject()).then(()=>{$('dcopy').textContent=t('copied')},()=>prompt(t('copyp'),x))};
// timer
[5,10,15,25,45].forEach(m=>{const b=document.createElement('button');b.textContent=m+' min';b.onclick=()=>tstart(m);$('tq').appendChild(b)});
function tstart(m){fetch('/api/timer?min='+m).then(r=>r.json()).then(j=>{S=j;trAt=Date.now();draw()})}
$('tgo').onclick=()=>tstart($('tmin').value);
$('tstop').onclick=()=>fetch('/api/timer?stop=1').then(r=>r.json()).then(j=>{S=j;trAt=Date.now();draw()});
// drawing
const cv=$('cv'),cx=cv.getContext('2d');let D=new Array(256).fill('000000'),pen='FF2A6D',er=0,sendT=0,drawing=0;
const PSW=['FF2A6D','FF2000','FF8A00','FFE000','00E040','00C8FF','2040FF','A020FF','FFFFFF','FFB060'];
function cvDraw(){const w=cv.width/32,h=cv.height/8;cx.fillStyle='#0b0c0e';cx.fillRect(0,0,cv.width,cv.height);
 for(let y=0;y<8;y++)for(let x=0;x<32;x++){const c=D[y*32+x];cx.fillStyle=c==='000000'?'#1d2026':'#'+c;cx.fillRect(x*w+1.5,y*h+1.5,w-3,h-3)}
 cx.fillStyle='#ffb35c';cx.fillRect(16*w-1,0,2,4)}
function send(){clearTimeout(sendT);sendT=0;fetch('/api/draw',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:'d='+D.join('')})}
function later(){if(!sendT)sendT=setTimeout(send,150)}
function cell(e){const r=cv.getBoundingClientRect();const x=Math.floor((e.clientX-r.left)/r.width*32),y=Math.floor((e.clientY-r.top)/r.height*8);
 if(x<0||x>31||y<0||y>7)return;const v=er?'000000':pen;if(D[y*32+x]!==v){D[y*32+x]=v;cvDraw();later()}}
cv.onpointerdown=e=>{drawing=1;cv.setPointerCapture(e.pointerId);cell(e)};
cv.onpointermove=e=>{if(drawing)cell(e)};
cv.onpointerup=cv.onpointercancel=()=>{drawing=0;send()};
function penSel(){[...$('psw').querySelectorAll('span[data-c]')].forEach(s=>s.classList.toggle('sel',s.dataset.c===pen));$('penc').style.background='#'+pen}
let setPBars;
function setPen(c,fromBars){pen=c;er=0;$('er').classList.remove('on');penSel();if(!fromBars)setPBars(c)}
swatches($('psw'),PSW,c=>setPen(c));
setPBars=hsBars($('phue'),$('psat'),c=>setPen(c,1));setPBars(pen);
{const c=document.createElement('span');c.className='cur';c.id='penc';c.style.cursor='default';$('psw').appendChild(c)}
penSel();
$('er').onclick=()=>{er=!er;$('er').classList.toggle('on',er)};
$('fill').onclick=()=>{D.fill(er?'000000':pen);cvDraw();send()};
$('clr').onclick=()=>{D.fill('000000');cvDraw();send()};
function loadHex(x){if(x.length===1536){D=x.match(/.{6}/g);cvDraw()}}
document.querySelectorAll('[data-s]').forEach(b=>b.onclick=()=>fetch('/api/drawslot?save='+b.dataset.s).then(()=>{b.textContent='✓';setTimeout(()=>b.textContent=+b.dataset.s+1,900)}));
document.querySelectorAll('[data-l]').forEach(b=>b.onclick=()=>fetch('/api/drawslot?load='+b.dataset.l).then(r=>r.text()).then(loadHex));
fetch('/api/draw').then(r=>r.text()).then(loadHex);cvDraw();
// periodic refresh
function poll(){if(!busy)fetch('/api/state').then(r=>r.json()).then(j=>{S=j;trAt=Date.now();draw()}).catch(()=>{})}
poll();setInterval(poll,4000);setInterval(tick,1000);
</script></body></html>)rawliteral";
