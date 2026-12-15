/*
  webpage.h - the WebDAB web page, built into the sketch.
  The UNO R4 WiFi sends this to your browser.

  Don't edit this file: it's made from WebDAB.html by tools/make-webpage.mjs.
  (WebDAB.html is the same page - open it from your computer to use USB.)
*/
#pragma once

const char WEBPAGE[] = R"HTML(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>WebDAB</title>
<!--
  WebDAB web page - AVIT Research Ltd
  This one file works two ways:
   - WiFi: the UNO R4 WiFi sends this page itself (it's built into the sketch
     as webpage.h). The page then talks to the radio over the network.
   - USB:  open this file from your computer in Chrome or Edge and press
     "Connect USB". The page talks to the radio over the USB cable using
     Web Serial.
  Both send the same text commands: status, stations, play 5, vol 40, ...
-->
<style>
:root{--bg:#f4f5f7;--card:#fff;--ink:#16202c;--muted:#6a7584;--line:#e2e6eb;--accent:#0b63ce;--accent-ink:#fff;--good:#1f9d55;--warn:#d98a00;--bad:#d64545}
@media (prefers-color-scheme:dark){:root{--bg:#0f141a;--card:#18202a;--ink:#e8edf2;--muted:#93a0ae;--line:#283341;--accent:#4c9bff;--accent-ink:#081422}}
*{box-sizing:border-box}
body{margin:0;font:16px/1.45 system-ui,-apple-system,"Segoe UI",Roboto,sans-serif;background:var(--bg);color:var(--ink)}
.wrap{max-width:760px;margin:0 auto;padding:16px}
header{display:flex;align-items:center;justify-content:space-between;gap:10px;margin:4px 2px 14px}
header b{font-size:18px;letter-spacing:.2px}
header .right{display:flex;align-items:center;gap:10px;color:var(--muted);font-size:14px}
.badge{font-size:11.5px;padding:2px 8px;border-radius:99px;border:1px solid var(--line);color:var(--muted)}
.card{background:var(--card);border:1px solid var(--line);border-radius:14px;padding:18px;margin-bottom:14px}
.now .ens{color:var(--muted);font-size:13px;text-transform:uppercase;letter-spacing:.6px}
.now h1{margin:4px 0 8px;font-size:30px;line-height:1.15;word-break:break-word}
.song{display:flex;align-items:baseline;gap:8px;flex-wrap:wrap;margin:-2px 0 10px;font-size:19px;font-weight:600}
.song .by{font-weight:400;color:var(--muted)}
.dls{min-height:4.4em;font-size:17px}
.meta{display:flex;flex-wrap:wrap;gap:8px;margin-top:12px;min-height:24px}
.now.tuning .song,.now.tuning .dls,.now.tuning .meta,.now.tuning .sig,.now.tuning .ens{opacity:.35;transition:opacity .2s}
.pill{font-size:12.5px;padding:3px 9px;border-radius:99px;background:var(--bg);border:1px solid var(--line);color:var(--muted)}
.sig{display:flex;align-items:center;gap:10px;margin-top:14px;color:var(--muted);font-size:13px}
.bars{display:flex;gap:3px;align-items:flex-end;height:18px}
.bars i{display:block;width:5px;background:var(--line);border-radius:2px}
.bars i.on{background:var(--good)}
.bars.mid i.on{background:var(--warn)}
.bars.low i.on{background:var(--bad)}
.vol{display:flex;align-items:center;gap:12px}
.vol input{flex:1;accent-color:var(--accent);height:28px}
button{font:inherit;border:1px solid var(--line);background:var(--card);color:var(--ink);border-radius:10px;padding:8px 14px;cursor:pointer}
button:hover{border-color:var(--accent)}
button:disabled{opacity:.5;cursor:default}
button.primary{background:var(--accent);color:var(--accent-ink);border-color:var(--accent)}
.listhead{display:flex;justify-content:space-between;align-items:center;margin-bottom:10px}
.listhead h2{margin:0;font-size:16px}
.listhead .tools{display:flex;gap:8px;align-items:center}
.seg{display:inline-flex;border:1px solid var(--line);border-radius:10px;overflow:hidden}
.seg button{border:0;border-radius:0;padding:7px 11px;font-size:14px;background:var(--card)}
.seg button.on{background:var(--accent);color:var(--accent-ink)}
.tone{display:flex;align-items:center;gap:12px;margin-top:10px}
.tone label{width:4.6em;color:var(--muted);font-size:14px}
.tone input{flex:1;accent-color:var(--accent);height:26px}
.tone > span:last-child:not(.seg){width:3.2em;text-align:right;color:var(--muted);font-size:14px}
.group{display:flex;align-items:baseline;gap:8px;margin:16px 2px 8px;font-weight:600}
.group:first-child{margin-top:2px}
.group small{color:var(--muted);font-weight:400;font-size:13px}
input.filter{width:100%;font:inherit;padding:9px 12px;border-radius:10px;border:1px solid var(--line);background:var(--bg);color:var(--ink);margin-bottom:10px}
.grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(160px,1fr));gap:8px}
.st{text-align:left;padding:10px 12px}
.st small{display:block;color:var(--muted);font-size:11.5px}
.st.cur{background:var(--accent);color:var(--accent-ink);border-color:var(--accent)}
.st.cur small{color:inherit;opacity:.8}
.progress{height:6px;background:var(--line);border-radius:99px;overflow:hidden;margin:10px 0 4px}
.progress div{height:100%;width:0;background:var(--accent);transition:width .4s}
.connect{text-align:center;padding:30px 18px}
.connect p{color:var(--muted);margin:10px 0 0}
.connect .small-note{font-size:13px;max-width:34em;margin:14px auto 0}
#usbdisconnect{padding:4px 10px;font-size:13px}
.muted{color:var(--muted)}
.err{color:var(--bad)}
footer{color:var(--muted);font-size:12px;text-align:center;margin:18px 0 6px}
footer #wifihint{font-size:14px;margin-bottom:8px}
footer a{color:var(--accent)}
</style>
</head>
<body>
<div class="wrap">
  <header><b>WebDAB</b><span class="right"><span id="clock"></span><span class="badge" id="linkbadge" hidden></span><button id="usbdisconnect" hidden>Disconnect</button></span></header>

  <!-- Shown until we're talking to a radio -->
  <section class="card connect" id="connectbox" hidden>
    <button class="primary" id="usbconnect">Connect USB</button>
    <p id="connectmsg">Plug in your Arduino + DAB Shield, then press Connect USB and pick its port.</p>
    <p class="small-note">Only one program can use the USB port at a time. Close the Arduino IDE's Serial Monitor before connecting, and press Disconnect (top right) before uploading new code.</p>
  </section>

  <div id="radio" hidden>
    <section class="card now">
      <div class="ens" id="ens">&nbsp;</div>
      <h1 id="label">Connecting&hellip;</h1>
      <div class="song" id="song" hidden><span>&#9835;</span><span id="title"></span><span class="by" id="artist"></span></div>
      <div class="dls" id="dls"></div>
      <div class="meta" id="meta"></div>
      <div class="sig"><div class="bars" id="bars"><i style="height:5px"></i><i style="height:9px"></i><i style="height:13px"></i><i style="height:18px"></i></div><span id="sigtext"></span></div>
    </section>

    <section class="card">
      <div class="vol">
        <button id="mute" title="Mute">&#128266;</button>
        <input type="range" id="vol" min="0" max="63" aria-label="Volume">
        <span id="volnum" class="muted" style="width:2.6em;text-align:right"></span>
      </div>
      <div class="tone" style="margin-top:12px"><label>Sound</label><span class="seg" id="sound"><button data-v="1">Mono</button><button data-v="0">Stereo</button></span></div>
    </section>

    <!-- Tone: only shown for a DAB Shield Pro (it has the audio processor) -->
    <section class="card" id="tonebox" hidden>
      <div class="listhead"><h2>Tone</h2><button id="toneflat">Flat</button></div>
      <div class="tone"><label for="bass">Bass</label><input type="range" id="bass" min="-12" max="12" data-cmd="bass"><span id="bassnum"></span></div>
      <div class="tone"><label for="mid">Mid</label><input type="range" id="mid" min="-12" max="12" data-cmd="mid"><span id="midnum"></span></div>
      <div class="tone"><label for="treble">Treble</label><input type="range" id="treble" min="-12" max="12" data-cmd="treble"><span id="treblenum"></span></div>
    </section>

    <section class="card" id="scanbox" hidden>
      <b>Scanning for stations&hellip;</b>
      <div class="progress"><div id="scanbar"></div></div>
      <span class="muted" id="scantext"></span>
    </section>

    <section class="card">
      <div class="listhead"><h2>Stations <span class="muted" id="count"></span></h2><span class="tools"><span class="seg"><button id="byname">A&ndash;Z</button><button id="byens">Multiplex</button></span><button id="scan">Scan</button></span></div>
      <input class="filter" id="filter" placeholder="Find a station" autocomplete="off">
      <div id="stations"></div>
    </section>
  </div>

  <footer><div id="wifihint" hidden></div>AVIT Research &middot; DAB Shield</footer>
</div>

<script>
// ---------------------------------------------------------------- the link to the radio
// send("status") gives back the radio's JSON reply, over WiFi or USB.
const link = { mode: null, send: null };

// WiFi: ask the web server on the radio
async function wifiSend(cmd) {
  const r = await fetch("/api?c=" + encodeURIComponent(cmd), { cache: "no-store" });
  if (!r.ok) throw new Error("HTTP " + r.status);
  return r.json();
}

// USB: write the command as a line of text, wait for a line starting with {
let port = null, writer = null, waiting = null, queue = Promise.resolve();

async function usbOpen(p) {
  port = p;
  await port.open({ baudRate: 115200 });
  writer = port.writable.getWriter();
  // Some WeMos D1 R32 boards have a copy USB chip that repeats old text when the
  // port is opened, until the board sends something new. Press "Enter" for the
  // user: the radio answers, the repeating stops, and we ignore what came before.
  usbIgnoreUntil = Date.now() + 500;
  readLines();
  await writer.write(new TextEncoder().encode("\n"));
  await new Promise(r => setTimeout(r, 500));
  link.mode = "usb";
  link.send = usbSend;
  start();
}

let usbReader = null, usbPipe = null, usbIgnoreUntil = 0;
async function readLines() {
  const decoder = new TextDecoderStream();
  usbPipe = port.readable.pipeTo(decoder.writable).catch(() => {});
  const reader = usbReader = decoder.readable.getReader();
  let text = "";
  try {
    while (true) {
      const { value, done } = await reader.read();
      if (done) break;
      if (Date.now() < usbIgnoreUntil) { text = ""; continue; }   // old text from the USB chip
      text += value.replace(/\0/g, "");   // (WebDAB v1.0 on ESP32 sent zero bytes)
      let end;
      while ((end = text.indexOf("\n")) >= 0) {
        const line = text.slice(0, end).trim();
        text = text.slice(end + 1);
        if (line.startsWith("{") && waiting) {        // a reply
          const w = waiting; waiting = null;
          try { w.resolve(JSON.parse(line)); } catch (e) { w.reject(e); }
        } else if (line) {
          console.log("radio:", line);                // a message for people
        }
      }
    }
  } catch (e) { /* unplugged */ }
  usbLost();
}

function usbSend(cmd) {
  // one command at a time: wait for the previous reply first
  const job = queue.then(() => new Promise((resolve, reject) => {
    waiting = { resolve, reject };
    writer.write(new TextEncoder().encode(cmd + "\n")).catch(reject);
    setTimeout(() => { if (waiting && waiting.resolve === resolve) { waiting = null; reject(new Error("no reply")); } }, 6000);
  }));
  queue = job.catch(() => {});
  return job;
}

function usbLost() {
  if (link.mode !== "usb") return;
  link.mode = null;
  try { port.close(); } catch (e) {}
  showConnect("The radio was unplugged. Plug it back in and press Connect USB.");
}

// Let go of the USB port (e.g. so the Arduino IDE can upload new code)
async function usbDisconnect() {
  link.mode = null;
  try { await usbReader.cancel(); await usbPipe; } catch (e) {}
  try { writer.releaseLock(); } catch (e) {}
  try { await port.close(); } catch (e) {}
  showConnect("Disconnected. You can upload new code now, then press Connect USB again.");
}
$("usbdisconnect").onclick = usbDisconnect;

function showConnect(message) {
  $("radio").hidden = true;
  $("linkbadge").hidden = true;
  $("usbdisconnect").hidden = true;
  $("connectbox").hidden = false;
  if (!("serial" in navigator)) {
    $("usbconnect").hidden = true;
    message = "To connect over USB, open this page in Chrome or Edge on a computer.";
  }
  if (message) $("connectmsg").textContent = message;
}

$("usbconnect").onclick = async () => {
  try { await usbOpen(await navigator.serial.requestPort()); }
  catch (e) { if (e.name !== "NotFoundError") showConnect("Couldn't open that port - another program is probably using it. Close the Arduino IDE's Serial Monitor (or any other serial program) and try again."); }
};

// Which way are we connected? Loaded from the radio itself = WiFi.
async function chooseLink() {
  if (location.protocol.startsWith("http")) {
    try {
      const s = await Promise.race([wifiSend("status"), new Promise((_, no) => setTimeout(no, 4000))]);
      if (s && "vol" in s) { link.mode = "wifi"; link.send = wifiSend; start(); return; }
    } catch (e) {}
  }
  // Opened from a file (or a website): use USB. Reconnect a port used before, if there's just one.
  if ("serial" in navigator) {
    const ports = await navigator.serial.getPorts();
    if (ports.length === 1) { try { await usbOpen(ports[0]); return; } catch (e) {} }
  }
  showConnect();
}

// ---------------------------------------------------------------- the radio display
const CH=["5A","5B","5C","5D","6A","6B","6C","6D","7A","7B","7C","7D","8A","8B","8C","8D","9A","9B","9C","9D","10A","10B","10C","10D","11A","11B","11C","11D","12A","12B","12C","12D","13A","13B","13C","13D","13E","13F"];
const PTY=["","News","Current affairs","Information","Sport","Education","Drama","Culture","Science","Varied","Pop music","Rock music","Easy listening","Light classical","Serious classical","Other music","Weather","Finance","Children's","Social affairs","Religion","Phone in","Travel","Leisure","Jazz","Country","National music","Oldies","Folk","Documentary","Alarm test","Alarm"];
const MODE=["Dual","Mono","Stereo","Joint stereo"];
function $(id){return document.getElementById(id);}
function esc(s){return s.replace(/[&<>"]/g,c=>({"&":"&amp;","<":"&lt;",">":"&gt;",'"':"&quot;"}[c]));}
let list=[],ensembles=[],view=localStorage.getItem("webdabView")||"name",listVer=-1,cur=-1,dragging=false,busy=false,pending=-1,polling=false;

function start() {
  $("connectbox").hidden = true;
  $("radio").hidden = false;
  $("linkbadge").textContent = link.mode === "usb" ? "USB" : "WiFi";
  $("linkbadge").hidden = false;
  $("usbdisconnect").hidden = link.mode !== "usb";
  listVer = -1;
  if (!polling) { polling = true; poll(); }
}

async function poll() {
  if (!link.mode) { polling = false; return; }
  if (!busy) {
    try { showStatus(await link.send("status")); }
    catch (e) { $("label").innerHTML = '<span class="err">Radio not responding</span>'; }
  }
  setTimeout(poll, 1000);
}

async function loadStations() {
  try { const d = await link.send("stations"); list = d.st; ensembles = d.ens || []; listVer = d.list; renderStations(); } catch (e) {}
}

// The station list: A-Z, or grouped under each multiplex (ensemble)
function renderStations(){
  $("byname").classList.toggle("on",view==="name");
  $("byens").classList.toggle("on",view==="ens");
  const f=$("filter").value.trim().toLowerCase();
  const names={};ensembles.forEach(e=>names[e.f]=e.n);
  const shown=list.map((s,i)=>({...s,i}))
    .filter(s=>!f||s.l.toLowerCase().includes(f))
    .sort((a,b)=>a.l.localeCompare(b.l));
  const box=$("stations");
  box.innerHTML="";

  function grid(items, subtitle){
    const g=document.createElement("div");
    g.className="grid";
    for(const s of items){
      const b=document.createElement("button");
      b.className="st"+(s.i===cur?" cur":"");
      b.innerHTML=esc(s.l)+(subtitle?`<small>${esc(subtitle(s))}</small>`:"");
      b.onclick=()=>tune(s.i);
      g.appendChild(b);
    }
    box.appendChild(g);
  }

  if(view==="ens"){
    const blocks=[...new Set(shown.map(s=>s.f))].sort((a,b)=>a-b);
    for(const f of blocks){
      const items=shown.filter(s=>s.f===f);
      const h=document.createElement("div");
      h.className="group";
      h.innerHTML=`${esc(names[f]||"Multiplex")} <small>${CH[f]||""} · ${items.length} station${items.length==1?"":"s"}</small>`;
      box.appendChild(h);
      grid(items,null);
    }
  } else {
    grid(shown,s=>[CH[s.f],names[s.f]].filter(Boolean).join(" · "));
  }
  const nEns=ensembles.length;
  $("count").textContent=list.length?`(${list.length}${nEns?` on ${nEns} multiplex${nEns==1?"":"es"}`:""})`:"";
}
function setView(v){view=v;localStorage.setItem("webdabView",v);renderStations();}

async function tune(i){
  cur=i;renderStations();
  $("label").textContent=list[i].l;
  document.querySelector(".now").classList.add("tuning");   // dim the old details
  busy=true;try{await link.send("play "+i);}catch(e){}busy=false;
  pending=i;   // stay dimmed until the radio says it's playing the new station
}

function showStatus(s){
  const scanning=s.scan>=0;
  $("scanbox").hidden=!scanning;
  $("scan").disabled=scanning;
  if(scanning){
    $("scanbar").style.width=Math.round(100*s.scan/s.scanTotal)+"%";
    $("scantext").textContent=`Block ${CH[s.scan]||""} · ${s.found} station${s.found==1?"":"s"} found`;
    $("label").textContent="Scanning…";$("ens").innerHTML="&nbsp;";$("dls").textContent="";$("song").hidden=true;$("meta").innerHTML="";
  }
  if(s.list!==listVer){listVer=s.list;loadStations();}
  if(s.cur!==cur&&(pending<0||s.cur===pending)){cur=s.cur;renderStations();}
  if(!dragging){$("vol").value=s.vol;}
  $("volnum").textContent=s.mute?"mute":s.vol;
  $("mute").innerHTML=s.mute?"&#128263;":"&#128266;";
  $("mute").dataset.m=s.mute?1:0;
  [...$("sound").children].forEach(b=>b.classList.toggle("on",+b.dataset.v===(s.mono?1:0)));
  $("tonebox").hidden=!s.pro;
  // Connected by USB to a radio that's also on WiFi? Say where to find it.
  const hint=$("wifihint");
  if(link.mode==="usb"&&s.ip){
    hint.hidden=false;
    hint.innerHTML=`This radio is also on your WiFi: <a href="http://${esc(s.name)}/">http://${esc(s.name)}</a> or <a href="http://${esc(s.ip)}/">http://${esc(s.ip)}</a>`;
  } else hint.hidden=true;
  if(s.pro){
    for(const k of ["bass","mid","treble"]){
      if(toneDragging!==k)$(k).value=s[k];
      $(k+"num").textContent=(s[k]>0?"+":"")+s[k]+" dB";
    }
  }
  if(scanning)return;
  if(pending>=0){if(s.cur!==pending)return;pending=-1;}
  document.querySelector(".now").classList.remove("tuning");
  $("song").hidden=true;
  if(s.cur<0){$("label").textContent=list.length?"Pick a station":"No stations yet";$("dls").textContent=list.length?"":"Press Scan to search for DAB stations.";return;}
  $("label").textContent=s.label;
  $("ens").textContent=[s.ens,CH[s.freq]].filter(Boolean).join(" · ");
  $("dls").textContent=s.dls||"";
  // Artist and title: only when the station sends them (DL+)
  $("title").textContent=s.title||"";
  $("artist").textContent=s.artist?(s.title?"by ":"")+s.artist:"";
  $("song").hidden=!(s.title||s.artist);
  const m=[];
  if(s.bitrate)m.push(`${s.bitrate} kbps`);
  m.push(s.dabplus?"DAB+":"DAB");
  if(s.mode!==undefined&&s.bitrate)m.push(MODE[s.mode]||"");
  if(s.pty)m.push(PTY[s.pty]||"");
  $("meta").innerHTML=m.filter(Boolean).map(x=>`<span class="pill">${esc(x)}</span>`).join("");
  const q=s.quality||0, n=q>=80?4:q>=60?3:q>=35?2:q>0?1:0;
  const bars=$("bars");bars.className="bars"+(n<=1?" low":n==2?" mid":"");
  [...bars.children].forEach((b,i)=>b.classList.toggle("on",i<n));
  $("sigtext").textContent=q>0?`Quality ${q}% · RSSI ${s.rssi} dBµV · SNR ${s.snr} dB`:"No signal";
  if(s.time)$("clock").textContent=s.time.slice(11);
}

$("vol").oninput=()=>{dragging=true;$("volnum").textContent=$("vol").value;};
$("vol").onchange=async()=>{try{showStatus(await link.send("vol "+$("vol").value));}catch(e){}dragging=false;};
[...$("sound").children].forEach(b=>b.onclick=async()=>{try{showStatus(await link.send("mono "+b.dataset.v));}catch(e){}});
$("mute").onclick=async()=>{try{showStatus(await link.send("mute "+($("mute").dataset.m==1?0:1)));}catch(e){}};
$("scan").onclick=async()=>{if(list.length&&!confirm("Scan all DAB blocks for stations? This takes a minute or two."))return;try{showStatus(await link.send("scan"));}catch(e){}};
$("filter").oninput=renderStations;
// Tone sliders (DAB Shield Pro)
let toneDragging=null;
for(const k of ["bass","mid","treble"]){
  $(k).oninput=()=>{toneDragging=k;const v=+$(k).value;$(k+"num").textContent=(v>0?"+":"")+v+" dB";};
  $(k).onchange=async()=>{try{showStatus(await link.send(k+" "+$(k).value));}catch(e){}toneDragging=null;};
}
$("toneflat").onclick=async()=>{for(const k of ["bass","mid","treble"]){try{showStatus(await link.send(k+" 0"));}catch(e){}}};
$("byname").onclick=()=>setView("name");
$("byens").onclick=()=>setView("ens");
if ("serial" in navigator) navigator.serial.addEventListener("disconnect", e => { if (e.target === port) usbLost(); });

chooseLink();
</script>
</body>
</html>
)HTML";
