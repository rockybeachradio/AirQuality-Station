#pragma once

#include <Arduino.h>

static const char INDEX_HTML[] PROGMEM = R"HTML(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8"/>
<meta name="viewport" content="width=device-width,initial-scale=1"/>
<title>AirQuality Station</title>
<style>
:root{--bg:#0b1220;--card:#152033;--line:#24344d;--txt:#e8eef8;--mut:#93a4bd;--acc:#3b82f6;--ok:#22c55e;--bad:#ef4444;--warn:#f59e0b}
*{box-sizing:border-box}body{margin:0;font-family:system-ui,sans-serif;background:var(--bg);color:var(--txt);touch-action:manipulation}
header{position:sticky;top:0;z-index:5;background:#10192b;border-bottom:1px solid var(--line);padding:12px 16px}
.top{display:flex;justify-content:space-between;gap:12px;align-items:center;flex-wrap:wrap}
h1{margin:0;font-size:1.15rem} .pills{display:flex;gap:8px;align-items:center;flex-wrap:wrap}
.pill{font-size:.78rem;padding:4px 8px;border-radius:999px;background:#1d2b44;color:var(--mut);font-weight:700}
.pill.on{color:#bbf7d0;background:#14532d}.pill.off{color:#fecaca;background:#7f1d1d}
.pill.warn{color:#bfdbfe;background:#1e3a5f}
#wifiPill{font-size:.86rem;padding:6px 12px;line-height:1.3;white-space:normal;max-width:100%}
nav{display:flex;gap:8px;margin-top:10px}
nav button{flex:1;border:0;border-radius:10px;padding:10px;background:#1d2b44;color:var(--txt);font-weight:700;cursor:pointer}
nav button.act{background:var(--acc)}
main{padding:16px;max-width:1100px;margin:auto}
.tab{display:none}.tab.act{display:block}
.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(240px,1fr));gap:12px}
.card{background:var(--card);border:1px solid var(--line);border-radius:14px;padding:14px}
.card h2{margin:0 0 10px;font-size:1rem}
.lbl{color:var(--mut);font-size:.8rem}.val{font-size:1.7rem;font-weight:800;margin:4px 0}
.meta{display:flex;justify-content:space-between;gap:8px;flex-wrap:wrap;color:var(--mut);font-size:.75rem;margin-top:6px}
.badge{font-size:.72rem;padding:2px 8px;border-radius:999px;font-weight:700}
.ok{background:#14532d;color:#bbf7d0}.info{background:#78350f;color:#fde68a}.alert{background:#7f1d1d;color:#fecaca}
svg{width:100%;height:64px;display:block;margin-top:8px;background:#0e1728;border-radius:8px}
label{display:block;margin:.45rem 0 .15rem;color:var(--mut);font-size:.82rem}
input,select,button{font-size:16px;touch-action:manipulation}
input,select,button.btn{width:100%;padding:9px;border-radius:8px;border:1px solid var(--line);background:#0e1728;color:var(--txt)}
button.btn{cursor:pointer;background:var(--acc);border:0;font-weight:700;margin-top:10px}
button.sec{background:#1d2b44}
.row{display:grid;grid-template-columns:1fr 1fr;gap:10px}
.banner{display:none;margin:10px 0;padding:10px 12px;border-radius:10px;font-weight:600}
.banner.show{display:block}.banner.ok{background:#14532d;color:#dcfce7}.banner.bad{background:#7f1d1d;color:#fee2e2}.banner.wait{background:#1e3a5f;color:#dbeafe}
.drop{border:1.5px dashed #3b82f6;border-radius:12px;padding:18px;text-align:center;color:var(--mut);cursor:pointer}
.drop.hl{background:#13233d}
.bar{height:8px;background:#0e1728;border-radius:99px;overflow:hidden;margin-top:10px}
.bar>i{display:block;height:100%;width:0;background:var(--acc)}
.fwver{font-size:1.15rem;font-weight:800;margin:0 0 12px}
small{color:var(--mut)}
.scale{color:var(--mut);font-size:.75rem;min-height:1.1em;margin-top:-2px}
.legend{display:flex;gap:12px;flex-wrap:wrap;color:var(--mut);font-size:.78rem;margin:0 0 12px}
.legend i{display:inline-block;width:18px;border-top:2px dashed;margin-right:6px;vertical-align:middle}
.legend .info-line{border-color:#f59e0b}.legend .warn-line{border-color:#ef4444}
.thgrid{display:grid;grid-template-columns:repeat(auto-fit,minmax(280px,1fr));gap:12px}
.thcard{min-width:0}
.thhead{display:flex;justify-content:space-between;align-items:center;gap:8px;margin:0 0 8px}
.thhead h2{margin:0;font-size:1rem}
.unitbadge{font-size:.72rem;padding:3px 8px;border-radius:999px;background:#1d2b44;color:#93c5fd;font-weight:700;white-space:nowrap}
.optpill{display:inline-block;color:var(--mut);font-size:.78rem;background:#0e1728;border:1px solid var(--line);border-radius:999px;padding:3px 10px;margin:0 0 12px}
.thmx{display:grid;gap:8px 10px;align-items:center;min-width:0}
.thmx.mm{grid-template-columns:56px 1fr 1fr}
.thmx.mx{grid-template-columns:56px 1fr}
.thcol{color:var(--mut);font-size:.72rem;font-weight:700;letter-spacing:.04em;text-transform:uppercase;text-align:center}
.thlvl{display:inline-flex;align-items:center;justify-content:center;height:32px;border-radius:8px;font-size:.72rem;font-weight:800;letter-spacing:.02em}
.thlvl.th-info{background:rgba(251,191,36,.16);color:#fbbf24;border:1px solid rgba(251,191,36,.38)}
.thlvl.th-warn{background:rgba(248,113,113,.16);color:#f87171;border:1px solid rgba(248,113,113,.38)}
.thmx input{width:100%;min-width:0;padding:8px 6px;text-align:center;font-size:16px}
.thbar{margin-top:12px}
.thact{display:flex;flex-wrap:wrap;gap:10px;align-items:flex-end}
.thact .hyst{flex:1 1 160px;min-width:140px}
.thact .hyst label{margin-top:0}
.hystlbl{display:flex;align-items:center;gap:6px;margin:.45rem 0 .15rem}
.hystlbl label{margin:0}
.infobtn{width:28px;height:28px;padding:0;border-radius:50%;border:1px solid var(--line);background:#1d2b44;color:#93c5fd;font-size:16px;font-weight:800;line-height:1;cursor:pointer;flex:0 0 auto;touch-action:manipulation}
.infobtn[aria-expanded="true"]{background:#1e3a5f;border-color:#3b82f6;color:#dbeafe}
.hystinfo{display:none;margin:0 0 8px;padding:8px 10px;border-radius:10px;background:#0e1728;border:1px solid var(--line);color:var(--mut);font-size:.8rem;line-height:1.45}
.hystinfo.show{display:block}
.thact button.btn{width:auto;flex:1 1 180px;margin-top:0}
.thact #thMsg{flex:1 1 100%;display:block;min-height:1.2em}
@media(max-width:640px){
  .row{grid-template-columns:1fr}
  .top{flex-direction:column;align-items:stretch}
  .pills{width:100%}
  #wifiPill{flex:1 1 100%;text-align:center;font-size:.92rem}
  nav button{padding:10px 6px;font-size:.9rem}
  .thact{flex-direction:column;align-items:stretch}
  .thact .hyst,.thact button.btn{width:100%;flex:1 1 auto}
}
</style>
</head>
<body>
<header>
  <div class="top">
    <h1>AirQuality Station</h1>
    <div class="pills">
      <span class="pill" id="wifiPill">Wi-Fi</span>
      <span class="pill" id="mqttPill">MQTT</span>
      <span class="pill" id="ipPill">--</span>
      <button class="btn" style="width:auto;margin:0;padding:8px 12px" onclick="refreshEpd()">Refresh E-Paper</button>
    </div>
  </div>
  <nav>
    <button id="tabAq" class="act" onclick="showTab('aq')">AirQuality</button>
    <button id="tabTh" onclick="showTab('th')">Thresholds</button>
    <button id="tabSet" onclick="showTab('set')">Settings</button>
  </nav>
</header>
<main>
  <section id="aq" class="tab act">
    <div class="grid" id="cards"></div>
    <p style="margin-top:12px"><button class="btn" style="width:auto" type="button" onclick="exportCsv()">Export 24h CSV</button></p>
  </section>
  <section id="th" class="tab">
    <p class="legend"><span><i class="info-line"></i>Info</span><span><i class="warn-line"></i>Warn (e-paper alerts)</span></p>
    <form id="thForm" onsubmit="saveThresholds(event)">
      <div class="thgrid" id="thCards"></div>
      <div class="card thbar">
        <div class="thact">
          <div class="hyst">
            <div class="hystlbl">
              <label for="hysteresis_pct">Hysteresis (%)</label>
              <button type="button" class="infobtn" id="hystInfoBtn" aria-label="What is Hysteresis?" aria-expanded="false" aria-controls="hystInfo" onclick="toggleHystInfo()">i</button>
            </div>
            <div class="hystinfo" id="hystInfo" role="note">Prevents alerts from flickering on and off when a reading hovers right at a threshold. Once an alert triggers, the value must move back inside the safe range by this percentage (e.g. 2%) before the alert clears.</div>
            <input id="hysteresis_pct" type="number" step="0.1" min="0" max="20">
          </div>
          <button class="btn" type="submit">Save Thresholds</button>
          <button class="btn sec" type="button" onclick="resetThresholdDefaults()">Reset to Recommended Defaults</button>
          <small id="thMsg"></small>
        </div>
      </div>
    </form>
  </section>
  <section id="set" class="tab">
    <div class="grid">
      <form class="card" id="wifiForm" onsubmit="saveWifi(event)">
        <h2>Wi-Fi Settings</h2>
        <label>Network</label>
        <select id="ssidSel" onchange="onSsidSel()"></select>
        <button class="btn sec" type="button" onclick="scanWifi(true)">Rescan</button>
        <div id="manualWrap" style="display:none">
          <label>Manual SSID</label>
        </div>
        <label>SSID / Username</label>
        <input type="text" name="username" id="wifi_ssid" autocomplete="username" autocapitalize="off" spellcheck="false">
        <label>Password</label>
        <input type="password" name="password" id="wifi_password" autocomplete="current-password" placeholder="unchanged if empty">
        <div class="banner wait" id="wifiBanner"></div>
        <button class="btn" type="submit">Save Wi-Fi</button>
      </form>

      <form class="card" onsubmit="saveNet(event)">
        <h2>IP / Network Settings</h2>
        <div class="meta"><span>IP</span><b id="netIp">--</b></div>
        <div class="meta"><span>MAC</span><b id="netMac">--</b></div>
        <div class="meta"><span>RSSI</span><b id="netRssi">--</b></div>
        <div class="meta"><span>mDNS</span><b>airquality-station.local</b></div>
        <label>Addressing</label>
        <select id="use_dhcp" onchange="toggleStatic()"><option value="1">DHCP</option><option value="0">Static IP</option></select>
        <div id="staticBox">
          <div class="row">
            <div><label>IP</label><input id="static_ip" placeholder="192.168.1.50"></div>
            <div><label>Gateway</label><input id="gateway" placeholder="192.168.1.1"></div>
          </div>
          <div class="row">
            <div><label>Subnet</label><input id="subnet" placeholder="255.255.255.0"></div>
            <div><label>DNS</label><input id="dns" placeholder="192.168.1.1"></div>
          </div>
        </div>
        <button class="btn" type="submit">Save network</button>
        <small id="netMsg"></small>
      </form>

      <form class="card" onsubmit="saveAuth(event)">
        <h2>WebUI Security</h2>
        <label>Username</label>
        <input id="web_user" autocomplete="username">
        <label>Password</label>
        <input id="web_password" type="password" autocomplete="new-password" placeholder="empty keeps current; blank+save with clear">
        <label><input type="checkbox" id="web_clear" style="width:auto"> Disable password protection</label>
        <button class="btn" type="submit">Save security</button>
        <small id="authMsg"></small>
      </form>

      <form class="card" onsubmit="saveMqtt(event)">
        <h2>MQTT Settings (Home Assistant)</h2>
        <label>Enable</label>
        <select id="mqtt_enabled"><option value="0">Off</option><option value="1">On</option></select>
        <label>Broker</label><input id="mqtt_host">
        <div class="row">
          <div><label>Port</label><input id="mqtt_port" type="number"></div>
          <div><label>Username</label><input id="mqtt_user"></div>
        </div>
        <label>Password</label><input id="mqtt_password" type="password" placeholder="unchanged if empty">
        <button class="btn" type="submit">Save MQTT</button>
        <small id="mqttMsg"></small>
      </form>

      <form class="card" onsubmit="saveWebhook(event)">
        <h2>Webhook Settings (Homey Pro)</h2>
        <label>Enable</label>
        <select id="webhook_enabled"><option value="0">Off</option><option value="1">On</option></select>
        <label>URL</label><input id="webhook_url">
        <label>Interval (seconds)</label><input id="webhook_interval" type="number" min="10" max="3600">
        <button class="btn" type="submit">Save webhook</button>
        <small id="whMsg"></small>
      </form>

      <form class="card" onsubmit="saveDisplay(event)">
        <h2>Display &amp; Calibration</h2>
        <label>Temperature software offset (°C)</label>
        <input id="temp_offset" type="number" step="0.1" min="-10" max="10">
        <label>Full-refresh interval (updates)</label>
        <input id="full_refresh_every" type="number" min="1" max="120">
        <label>Automatic SEN55 fan cleaning</label>
        <select id="fan_auto_clean"><option value="1">On (every 7 days)</option><option value="0">Off</option></select>
        <button class="btn" type="submit">Save display</button>
        <button class="btn sec" type="button" onclick="cleanFan()">Clean SEN55 Fan Now</button>
        <small id="dispMsg"></small>
      </form>

      <div class="card">
        <h2>Configuration Backup</h2>
        <button class="btn" type="button" onclick="exportConfig()">Export Config (JSON)</button>
        <label>Import Config (JSON)</label>
        <input type="file" id="cfgFile" accept=".json,application/json">
        <button class="btn sec" type="button" onclick="importConfig()">Import Config (JSON)</button>
        <small id="cfgMsg"></small>
      </div>

      <div class="card">
        <h2>Firmware Update (OTA)</h2>
        <div class="fwver" id="otaVer">Current Version: --</div>
        <button class="btn" type="button" onclick="checkGithubOta()">Check for Update on GitHub</button>
        <small id="ghOtaMsg">GitHub release status will appear here.</small>
        <div id="ghUpdateBox" style="display:none;margin-top:10px">
          <div class="fwver" id="otaLatest">Update available: --</div>
          <button class="btn" type="button" onclick="installGithubOta()">Update Now</button>
        </div>
        <div class="bar"><i id="ghOtaBar"></i></div>
        <p class="lbl" style="margin-top:14px">Manual firmware.ota.bin upload</p>
        <div class="drop" id="drop" onclick="fw.click()">Drop firmware.ota.bin here or click to choose</div>
        <input type="file" id="fw" accept=".bin" hidden>
        <div class="bar"><i id="otaBar"></i></div>
        <small id="otaMsg">Select a firmware.ota.bin image to upload.</small>
        <button class="btn" type="button" onclick="uploadFw()">Upload firmware</button>
      </div>
    </div>
  </section>
</main>
<script>
const METRICS=[
  {k:"temperature",l:"Temperature",t:"Temperature",u:"°C",d:1,scale:"",opt:"19 – 23 °C",lo:"temp_min",hi:"temp_max",ilo:"temp_info_min",ihi:"temp_info_max"},
  {k:"humidity",l:"Humidity",t:"Humidity",u:"%",d:0,scale:"",opt:"40 – 60 %",lo:"humidity_min",hi:"humidity_max",ilo:"humidity_info_min",ihi:"humidity_info_max"},
  {k:"voc",l:"VOC Index",t:"VOC",u:"Index",d:0,scale:"1–500",opt:"1 – 150",hi:"voc_max",ihi:"voc_info_max"},
  {k:"nox",l:"NOx Index",t:"NOx",u:"Index",d:0,scale:"1–500",opt:"1 – 20",hi:"nox_max",ihi:"nox_info_max"},
  {k:"pm1",l:"PM1.0",t:"PM1.0",u:"µg/m³",d:1,scale:"",opt:"< 10 µg/m³",hi:"pm1_max",ihi:"pm1_info_max"},
  {k:"pm25",l:"PM2.5",t:"PM2.5",u:"µg/m³",d:1,scale:"",opt:"< 15 µg/m³",hi:"pm25_max",ihi:"pm25_info_max"},
  {k:"pm4",l:"PM4.0",t:"PM4.0",u:"µg/m³",d:1,scale:"",opt:"< 25 µg/m³",hi:"pm4_max",ihi:"pm4_info_max"},
  {k:"pm10",l:"PM10",t:"PM10",u:"µg/m³",d:1,scale:"",opt:"< 45 µg/m³",hi:"pm10_max",ihi:"pm10_info_max"}
];
const TH_DEFAULTS={
  temp_info_min:18.0,temp_info_max:24.0,humidity_info_min:35.0,humidity_info_max:60.0,
  voc_info_max:150,nox_info_max:20,pm1_info_max:10.0,pm25_info_max:15.0,pm4_info_max:25.0,pm10_info_max:45.0,
  temp_min:16.0,temp_max:26.0,humidity_min:30.0,humidity_max:65.0,
  voc_max:250,nox_max:50,pm1_max:25.0,pm25_max:35.0,pm4_max:50.0,pm10_max:75.0,
  hysteresis_pct:2.0
};
const TH_IDS=["temp_info_min","temp_info_max","humidity_info_min","humidity_info_max","voc_info_max","nox_info_max","pm1_info_max","pm25_info_max","pm4_info_max","pm10_info_max","temp_min","temp_max","humidity_min","humidity_max","voc_max","nox_max","pm1_max","pm25_max","pm4_max","pm10_max","hysteresis_pct"];
let status={}, settings={}, history=[], otaFile=null, apTabApplied=false, wifiScannedOnce=false;
const $=id=>document.getElementById(id);
function fmt(v,d){return (v===null||v===undefined||Number.isNaN(v))?"--":Number(v).toFixed(d)}
function setTxt(id,val){const el=$(id); if(!el) return; val=String(val); if(el.textContent!==val) el.textContent=val;}
function setDisp(el,val){if(el && el.style.display!==val) el.style.display=val;}
function pauseBackgroundPoll(){return $("th").classList.contains("act")||$("set").classList.contains("act")}
function thSrc(){return Object.assign({}, settings, status.thresholds||{})}
function showTab(id){
  $("aq").classList.toggle("act",id==="aq");
  $("th").classList.toggle("act",id==="th");
  $("set").classList.toggle("act",id==="set");
  $("tabAq").classList.toggle("act",id==="aq");
  $("tabTh").classList.toggle("act",id==="th");
  $("tabSet").classList.toggle("act",id==="set");
  if(id==="aq"){ loadStatus(); renderCards(); }
  if(id==="th") fillThresholds();
  if(id==="set" && !wifiScannedOnce){ wifiScannedOnce=true; scanWifi(false); }
}
function beyond(v,lo,hi){
  if(v===null||v===undefined||Number.isNaN(v)) return false;
  if(lo!=null && lo!=="" && v<Number(lo)) return true;
  if(hi!=null && hi!=="" && v>Number(hi)) return true;
  return false;
}
function levelFor(m,v){
  const key=m.k==="temperature"?"temp":m.k;
  const th=thSrc();
  if(status.alerts && typeof status.alerts[key]==="boolean" && status.alerts[key]) return "warn";
  if(beyond(v, m.lo?th[m.lo]:null, m.hi?th[m.hi]:null)) return "warn";
  if(beyond(v, m.ilo?th[m.ilo]:null, m.ihi?th[m.ihi]:null)) return "info";
  return "ok";
}
function seriesOf(key){return history.map(s=>s[key]).filter(v=>v!==null&&v!==undefined&&!Number.isNaN(v))}
function minMax(arr){
  if(!arr.length) return ["--","--"];
  return [Math.min(...arr), Math.max(...arr)];
}
function chart(key,m){
  const w=280,h=64,p=4;
  const vals=history.map(s=>s[key]);
  const nums=vals.filter(v=>v!==null&&v!==undefined&&!Number.isNaN(Number(v))).map(Number);
  if(nums.length<2) return `<svg viewBox="0 0 ${w} ${h}"></svg>`;
  let lo=Math.min(...nums), hi=Math.max(...nums);
  const th=thSrc();
  const lines=[];
  const add=(val,color)=>{if(val==null||val==="") return; const n=Number(val); if(Number.isNaN(n)) return; lines.push({n,color}); lo=Math.min(lo,n); hi=Math.max(hi,n);};
  if(m.ilo) add(th[m.ilo],"#f59e0b");
  if(m.ihi) add(th[m.ihi],"#f59e0b");
  if(m.lo) add(th[m.lo],"#ef4444");
  if(m.hi) add(th[m.hi],"#ef4444");
  if(hi-lo<0.1) hi=lo+0.1;
  const xy=i=>{
    const v=Number(vals[i]);
    const x=p+i*(w-2*p)/(vals.length-1);
    const y=h-p-((v-lo)/(hi-lo))*(h-2*p);
    return [x,y,v];
  };
  let d="";
  vals.forEach((v,i)=>{
    if(v===null||v===undefined||Number.isNaN(Number(v))) return;
    const [x,y]=xy(i);
    d+=(d?" L":"M")+x.toFixed(1)+" "+y.toFixed(1);
  });
  const dashes=lines.map(t=>{
    const y=h-p-((t.n-lo)/(hi-lo))*(h-2*p);
    return `<line x1="${p}" y1="${y.toFixed(1)}" x2="${w-p}" y2="${y.toFixed(1)}" stroke="${t.color}" stroke-dasharray="4 3" stroke-width="1"/>`;
  }).join("");
  return `<svg viewBox="0 0 ${w} ${h}">${dashes}<path d="${d}" fill="none" stroke="#60a5fa" stroke-width="1.8"/></svg>`;
}
function renderCards(){
  $("cards").innerHTML=METRICS.map(m=>{
    const v=status[m.k];
    const level=levelFor(m,v);
    const mm=minMax(seriesOf(m.k));
    const badge=level==="warn"?"alert":(level==="info"?"info":"ok");
    const label=level==="warn"?"Warn":(level==="info"?"Info":"OK");
    return `<div class="card"><div class="lbl">${m.l}</div>
      <div class="val">${fmt(v,m.d)} <small>${m.u}</small></div>
      <div class="scale">${m.scale?`Scale ${m.scale}`:"&nbsp;"}</div>
      <span class="badge ${badge}">${label}</span>
      ${chart(m.k,m)}
      <div class="meta"><span>24h min ${fmt(mm[0],m.d)}</span><span>24h max ${fmt(mm[1],m.d)}</span></div></div>`;
  }).join("");
}
function renderThresholdCards(){
  $("thCards").innerHTML=METRICS.map(m=>{
    const step=m.d? "0.1":"1";
    const dual=!!m.ilo;
    const head=dual
      ? `<span></span><span class="thcol">Min</span><span class="thcol">Max</span>`
      : `<span></span><span class="thcol">Max</span>`;
    const info=dual
      ? `<span class="thlvl th-info">Info</span><input id="${m.ilo}" type="number" step="${step}" aria-label="${m.t} Info min"><input id="${m.ihi}" type="number" step="${step}" aria-label="${m.t} Info max">`
      : `<span class="thlvl th-info">Info</span><input id="${m.ihi}" type="number" step="${step}" aria-label="${m.t} Info max">`;
    const warn=dual
      ? `<span class="thlvl th-warn">Warn</span><input id="${m.lo}" type="number" step="${step}" aria-label="${m.t} Warn min"><input id="${m.hi}" type="number" step="${step}" aria-label="${m.t} Warn max">`
      : `<span class="thlvl th-warn">Warn</span><input id="${m.hi}" type="number" step="${step}" aria-label="${m.t} Warn max">`;
    const badge=m.scale||m.u;
    return `<div class="card thcard">
      <div class="thhead"><h2>${m.l}</h2><span class="unitbadge">${badge}</span></div>
      <p class="optpill">Optimal: ${m.opt}</p>
      <div class="thmx ${dual?"mm":"mx"}">${head}${info}${warn}</div>
    </div>`;
  }).join("");
}
function setVal(id,val){const el=$(id); if(!el||document.activeElement===el) return; val=val==null?"":String(val); if(el.value!==val) el.value=val;}
function fillThresholds(){
  TH_IDS.forEach(k=>{if(settings[k]!=null) setVal(k,settings[k]);});
}
function fillSettings(){
  const ids=["mqtt_host","mqtt_port","mqtt_user","webhook_url","webhook_interval","temp_offset","full_refresh_every",
    "static_ip","gateway","subnet","dns","web_user"];
  ids.forEach(k=>{if(settings[k]!=null) setVal(k,settings[k]);});
  setVal("mqtt_enabled",settings.mqtt_enabled?"1":"0");
  setVal("webhook_enabled",settings.webhook_enabled?"1":"0");
  setVal("use_dhcp",settings.use_dhcp?"1":"0");
  setVal("fan_auto_clean",settings.fan_auto_clean?"1":"0");
  setVal("wifi_ssid",settings.wifi_ssid||"");
  toggleStatic();
}
function toggleStatic(){$("staticBox").style.display=$("use_dhcp").value==="1"?"none":"block"}
async function loadStatus(){
  const startedOnEdit=pauseBackgroundPoll();
  status=await fetch("/api/status").then(r=>r.json());
  let wifiTxt="Wi-Fi: Offline", wifiCls="pill off";
  if(status.wifi){
    const rssi=(status.rssi??"--")+" dBm";
    const ssid=String(status.ssid||"").trim();
    wifiTxt=ssid?("Wi-Fi: "+ssid+" ("+rssi+")"):("Wi-Fi connected ("+rssi+")");
    wifiCls="pill on";
  }else if(status.ap){
    wifiTxt="AP: AirQuality-Station";
    wifiCls="pill warn";
  }
  setTxt("wifiPill", wifiTxt);
  if($("wifiPill").className!==wifiCls) $("wifiPill").className=wifiCls;
  setTxt("mqttPill", status.mqtt?"MQTT on":"MQTT off");
  const mqttCls="pill "+(status.mqtt?"on":"off");
  if($("mqttPill").className!==mqttCls) $("mqttPill").className=mqttCls;
  setTxt("ipPill", status.ip||"--");
  const onEdit=pauseBackgroundPoll();
  if(!onEdit || startedOnEdit){
    setTxt("netIp", status.ip||"--");
    setTxt("netMac", status.mac||"--");
    setTxt("netRssi", (status.rssi??"--")+" dBm");
    const ver=String(status.firmware||"").replace(/^v/,"");
    setTxt("otaVer", "Current Version: v"+(ver||"--"));
    renderGithubOta(status.ota||{});
  }
  if(status.ap && !apTabApplied){showTab("set"); apTabApplied=true;}
  if($("aq").classList.contains("act")) renderCards();
}
function renderGithubOta(ota){
  const latest=String(ota.latest_version||"").replace(/^v/,"");
  const box=$("ghUpdateBox");
  if(ota.updating){
    setTxt("ghOtaMsg","Downloading and flashing "+(ota.progress||0)+"% — device will reboot when finished.");
    const w=(ota.progress||0)+"%";
    if($("ghOtaBar").style.width!==w) $("ghOtaBar").style.width=w;
    setDisp(box,"block");
    if(latest) setTxt("otaLatest","Update available: v"+latest);
    return;
  }
  if(ota.checking){setTxt("ghOtaMsg","Checking..."); return;}
  if(ota.error){setTxt("ghOtaMsg",ota.error); setDisp(box,"none"); return;}
  if(ota.update_available){
    setTxt("ghOtaMsg","Update available");
    setTxt("otaLatest","Update available: v"+(latest||"--"));
    setDisp(box,"block");
    if($("ghOtaBar").style.width!=="0px" && $("ghOtaBar").style.width!=="0") $("ghOtaBar").style.width="0";
    return;
  }
  setDisp(box,"none");
  if($("ghOtaBar").style.width!=="0px" && $("ghOtaBar").style.width!=="0") $("ghOtaBar").style.width="0";
  if(ota.latest_version) setTxt("ghOtaMsg","Up to date");
}
async function checkGithubOta(){
  $("ghOtaMsg").textContent="Checking...";
  const r=await fetch("/api/ota/check",{method:"POST"});
  if(!r.ok){$("ghOtaMsg").textContent="Check failed"; return;}
  for(let i=0;i<20;i++){
    await new Promise(res=>setTimeout(res,500));
    await loadStatus();
    if(!(status.ota&&status.ota.checking)) break;
  }
}
async function installGithubOta(){
  $("ghOtaMsg").textContent="Starting GitHub update…";
  const r=await fetch("/api/ota/install",{method:"POST"});
  if(!r.ok){$("ghOtaMsg").textContent="Update could not start"; return;}
  $("ghOtaMsg").textContent="Downloading and flashing — device will reboot when finished.";
}
async function loadSettings(){
  settings=await fetch("/api/settings").then(r=>r.json());
  fillSettings();
  fillThresholds();
  if($("aq").classList.contains("act")) renderCards();
}
async function loadHistory(){
  const h=await fetch("/api/history").then(r=>r.json());
  history=h.samples||[];
  if($("aq").classList.contains("act")) renderCards();
}
async function postSettings(body, msgId){
  const r=await fetch("/api/settings",{method:"POST",headers:{"Content-Type":"application/json"},body:JSON.stringify(body)});
  if(msgId) $(msgId).textContent=r.ok?"Saved":"Save failed";
  if(r.ok) await loadSettings();
  return r.ok;
}
function saveThresholds(ev){
  ev.preventDefault();
  const body={};
  TH_IDS.forEach(k=>{body[k]=+($(k).value)||0});
  postSettings(body,"thMsg");
}
function resetThresholdDefaults(){
  TH_IDS.forEach(k=>{ if($(k)) $(k).value=TH_DEFAULTS[k]; });
  $("thMsg").textContent="Recommended defaults loaded. Click Save Thresholds to apply.";
}
function toggleHystInfo(){
  const box=$("hystInfo"), btn=$("hystInfoBtn");
  if(!box||!btn) return;
  const open=!box.classList.contains("show");
  box.classList.toggle("show", open);
  btn.setAttribute("aria-expanded", open?"true":"false");
}
function saveNet(ev){ev.preventDefault();postSettings({
  use_dhcp:$("use_dhcp").value==="1",static_ip:$("static_ip").value,gateway:$("gateway").value,subnet:$("subnet").value,dns:$("dns").value
},"netMsg")}
function saveAuth(ev){ev.preventDefault();
  const body={web_user:$("web_user").value};
  if($("web_clear").checked) body.web_password="";
  else if($("web_password").value) body.web_password=$("web_password").value;
  postSettings(body,"authMsg");
}
function saveMqtt(ev){ev.preventDefault();
  const body={mqtt_enabled:$("mqtt_enabled").value==="1",mqtt_host:$("mqtt_host").value,mqtt_port:+$("mqtt_port").value||1883,mqtt_user:$("mqtt_user").value};
  if($("mqtt_password").value) body.mqtt_password=$("mqtt_password").value;
  postSettings(body,"mqttMsg");
}
function saveWebhook(ev){ev.preventDefault();postSettings({
  webhook_enabled:$("webhook_enabled").value==="1",webhook_url:$("webhook_url").value,webhook_interval:+$("webhook_interval").value||60
},"whMsg")}
function saveDisplay(ev){ev.preventDefault();postSettings({
  temp_offset:+$("temp_offset").value||0,full_refresh_every:+$("full_refresh_every").value||30,
  fan_auto_clean:$("fan_auto_clean").value==="1"
},"dispMsg")}
async function cleanFan(){
  const r=await fetch("/api/sen55/clean",{method:"POST"});
  $("dispMsg").textContent=r.ok?"SEN55 fan cleaning started":"Fan clean failed";
}
function exportCsv(){location.href="/api/history.csv"}
function exportConfig(){location.href="/api/config/export"}
async function importConfig(){
  const f=$("cfgFile").files[0];
  if(!f){$("cfgMsg").textContent="Choose a JSON backup first."; return;}
  const text=await f.text();
  const r=await fetch("/api/config/import",{method:"POST",headers:{"Content-Type":"application/json"},body:text});
  $("cfgMsg").textContent=r.ok?"Config imported":"Import failed";
  if(r.ok) await loadSettings();
}
function onSsidSel(){
  const v=$("ssidSel").value;
  if(v==="__manual__"){$("manualWrap").style.display="block";}
  else {$("manualWrap").style.display="none"; if(v) $("wifi_ssid").value=v;}
}
function rssiBars(r){return r>=-55?"▂▄▆":r>=-67?"▂▄":r>=-75?"▂":"·"}
function fillSsidSel(nets){
  const cur=$("wifi_ssid").value;
  let html=(nets||[]).map(n=>`<option value="${String(n.ssid).replace(/"/g,"&quot;")}">${n.ssid}  ${rssiBars(n.rssi)} ${n.rssi} dBm ${n.secure?"🔒":""}</option>`).join("");
  html+=`<option value="__manual__">Manual SSID...</option>`;
  $("ssidSel").innerHTML=html;
  if(cur && [...$("ssidSel").options].some(o=>o.value===cur)) $("ssidSel").value=cur;
  else if(cur){$("ssidSel").value="__manual__";$("manualWrap").style.display="block";}
  else if($("ssidSel").options.length && $("ssidSel").options[0].value!=="__manual__"){
    $("ssidSel").selectedIndex=0;
    $("wifi_ssid").value=$("ssidSel").options[0].value;
  }
}
async function pollScan(){
  for(let i=0;i<40;i++){
    await new Promise(r=>setTimeout(r,400));
    const s=await fetch("/api/wifi/scan?status=1").then(r=>r.json());
    if(!s.scanning) return s.networks||[];
  }
  const last=await fetch("/api/wifi/scan?status=1").then(r=>r.json());
  return last.networks||[];
}
async function scanWifi(rescan){
  $("ssidSel").innerHTML="<option>Scanning…</option>";
  try{
    if(rescan){
      await fetch("/api/wifi/scan?rescan=1");
      fillSsidSel(await pollScan());
      return;
    }
    const nets=await fetch("/api/wifi/scan").then(r=>r.json());
    const list=Array.isArray(nets)?nets:(nets.networks||[]);
    if(list.length){fillSsidSel(list); return;}
    await fetch("/api/wifi/scan?rescan=1");
    fillSsidSel(await pollScan());
  }catch(e){$("ssidSel").innerHTML=`<option value="__manual__">Manual SSID...</option>`;}
}
function setBanner(cls,text){
  const b=$("wifiBanner"); b.className="banner show "+cls; b.innerHTML=text;
}
async function pollWifi(){
  for(let i=0;i<20;i++){
    await new Promise(r=>setTimeout(r,1000));
    const s=await fetch("/api/wifi/status").then(r=>r.json());
    if(s.state==="connecting"){setBanner("wait","Connecting to Wi-Fi…"); continue;}
    if(s.state==="connected"){
      setBanner("ok",`Connected. LAN IP ${s.ip}<br>Open <a href="http://airquality-station.local/" style="color:#dcfce7">http://airquality-station.local/</a>`);
      return;
    }
    if(s.state==="failed"){setBanner("bad","Wi-Fi failed: "+(s.reason||"unknown error")+". AP stays on so you can retry."); return;}
  }
  setBanner("bad","Wi-Fi test timed out. AP stays on so you can retry.");
}
async function saveWifi(ev){
  ev.preventDefault();
  const body={wifi_ssid:$("wifi_ssid").value};
  if($("wifi_password").value) body.wifi_password=$("wifi_password").value;
  setBanner("wait","Saving and testing Wi-Fi…");
  const r=await fetch("/api/settings",{method:"POST",headers:{"Content-Type":"application/json"},body:JSON.stringify(body)});
  if(!r.ok){setBanner("bad","Save failed"); return;}
  pollWifi();
}
async function refreshEpd(){await fetch("/api/refresh",{method:"POST"});}
const drop=$("drop"), fw=$("fw");
drop.ondragover=e=>{e.preventDefault();drop.classList.add("hl")};
drop.ondragleave=()=>drop.classList.remove("hl");
drop.ondrop=e=>{e.preventDefault();drop.classList.remove("hl"); if(e.dataTransfer.files[0]){otaFile=e.dataTransfer.files[0]; $("otaMsg").textContent=otaFile.name;}};
fw.onchange=()=>{if(fw.files[0]){otaFile=fw.files[0]; $("otaMsg").textContent=otaFile.name;}};
function uploadFw(){
  const f=otaFile||fw.files[0]; if(!f){$("otaMsg").textContent="Choose firmware.ota.bin first."; return;}
  const xhr=new XMLHttpRequest();
  xhr.open("POST","/update");
  xhr.upload.onprogress=e=>{if(e.lengthComputable){$("otaBar").style.width=(e.loaded/e.total*100)+"%"; $("otaMsg").textContent="Uploading "+Math.round(e.loaded/e.total*100)+"%";}};
  xhr.onload=()=>{$("otaMsg").textContent=xhr.responseText||("HTTP "+xhr.status)};
  xhr.onerror=()=>{$("otaMsg").textContent="Upload failed"};
  const fd=new FormData(); fd.append("firmware", f); xhr.send(fd);
}
renderThresholdCards();
loadStatus(); loadSettings(); loadHistory();
setInterval(()=>{ if(!pauseBackgroundPoll()) loadStatus(); }, 5000);
setInterval(()=>{ if(!pauseBackgroundPoll()) loadHistory(); }, 60000);
</script>
</body>
</html>
)HTML";

static const char PORTAL_HTML[] PROGMEM = R"HTML(
<!DOCTYPE html><html lang="en"><head>
<meta charset="utf-8"/><meta name="viewport" content="width=device-width,initial-scale=1"/>
<meta http-equiv="Cache-Control" content="no-store"/>
<title>AirQuality Station — Wi-Fi Setup</title>
<style>
*{box-sizing:border-box}body{margin:0;font-family:system-ui,sans-serif;background:#0b1220;color:#e8eef8;min-height:100vh;display:flex;align-items:center;justify-content:center;padding:16px;touch-action:manipulation}
form{width:100%;max-width:420px;background:#152033;border:1px solid #24344d;border-radius:16px;padding:18px}
h1{margin:0 0 4px;font-size:1.1rem}p{color:#93a4bd;font-size:.82rem;margin:0 0 12px}
label{display:block;margin:.5rem 0 .12rem;color:#93a4bd;font-size:.82rem}
input,select,button{width:100%;padding:10px;border-radius:8px;border:1px solid #24344d;background:#0e1728;color:#e8eef8;font-size:16px;touch-action:manipulation}
button{cursor:pointer;border:0;font-weight:700;margin-top:10px}.pri{background:#3b82f6}.sec{background:#1d2b44}
#b{display:none;margin:10px 0;padding:10px;border-radius:10px;font-weight:600}#b.s{display:block}
.ok{background:#14532d;color:#dcfce7}.bad{background:#7f1d1d;color:#fee2e2}.wait{background:#1e3a5f;color:#dbeafe}
.f{margin:12px 0 0;text-align:center}.f a{color:#93a4bd;font-size:.8rem}#m{display:none}
.pwrow{display:flex;gap:8px;align-items:stretch}.pwrow input{flex:1;width:auto}.pwrow button{width:auto;margin-top:0;padding:10px 12px;white-space:nowrap}
.hint{margin:6px 0 0;font-size:.75rem;color:#93a4bd}
</style></head><body>
<form onsubmit="save(event)">
<h1>AirQuality Station — Wi-Fi Setup</h1>
<p>Firmware v2.2.1</p>
<label>Network</label>
<select id="sel" onchange="pick()"></select>
<button class="sec" type="button" onclick="scan(1)">Rescan</button>
<div id="m"><label>Manual SSID</label></div>
<label>SSID / Username</label>
<input type="text" name="username" id="ssid" autocomplete="username" autocapitalize="off" spellcheck="false">
<label>Password</label>
<div class="pwrow">
<input type="password" name="password" id="pw" autocomplete="current-password">
<button class="sec" type="button" id="pwToggle" onclick="togglePw()">Show</button>
</div>
<p class="hint">iOS tip: copy the Wi-Fi password from your password manager and paste it here (iOS blocks AutoFill on local http:// setup pages).</p>
<div id="b" class="wait"></div>
<button class="pri" type="submit">Save &amp; Connect</button>
<p class="f"><a href="/?full=1">Open full WebUI</a></p>
</form>
<script>
const $=i=>document.getElementById(i);
function bars(r){return r>=-55?"▂▄▆":r>=-67?"▂▄":r>=-75?"▂":"·"}
function pick(){const v=$("sel").value;if(v==="__manual__"){$("m").style.display="block"}else{$("m").style.display="none";if(v)$("ssid").value=v}}
function togglePw(){const p=$("pw"),b=$("pwToggle");if(p.type==="password"){p.type="text";b.textContent="Hide"}else{p.type="password";b.textContent="Show"}}
function fill(nets){const cur=$("ssid").value;let h=(nets||[]).map(n=>`<option value="${String(n.ssid).replace(/"/g,"&quot;")}">${n.ssid} ${bars(n.rssi)} ${n.rssi} dBm ${n.secure?"🔒":""}</option>`).join("");h+=`<option value="__manual__">Manual SSID...</option>`;$("sel").innerHTML=h;if(cur&&[...$("sel").options].some(o=>o.value===cur))$("sel").value=cur;else if(!cur&&$("sel").options.length){$("sel").selectedIndex=0;pick()}}
async function pollScan(){for(let i=0;i<40;i++){await new Promise(r=>setTimeout(r,400));const s=await fetch("/api/wifi/scan?status=1").then(r=>r.json());if(!s.scanning)return s.networks||[]}return[]}
async function scan(re){$("sel").innerHTML="<option>Scanning…</option>";try{if(re){await fetch("/api/wifi/scan?rescan=1");fill(await pollScan());return}const n=await fetch("/api/wifi/scan").then(r=>r.json());fill(Array.isArray(n)?n:(n.networks||[]))}catch(e){$("sel").innerHTML=`<option value="__manual__">Manual SSID...</option>`;$("m").style.display="block"}}
function ban(c,t){const b=$("b");b.className="s "+c;b.innerHTML=t}
async function poll(){for(let i=0;i<20;i++){await new Promise(r=>setTimeout(r,1000));const s=await fetch("/api/wifi/status").then(r=>r.json());if(s.state==="connecting"){ban("wait","Connecting to Wi-Fi…");continue}if(s.state==="connected"){const ip=s.ip||"";ban("ok",`Connected. LAN IP ${ip}<br>Open <a href="http://${ip}/" style="color:#dcfce7">http://${ip}/</a><br><a href="http://airquality-station.local/" style="color:#dcfce7">http://airquality-station.local/</a>`);return}if(s.state==="failed"){ban("bad","Wi-Fi failed: "+(s.reason||"unknown error"));return}}ban("bad","Wi-Fi failed: Connection timeout")}
async function save(ev){ev.preventDefault();const ssid=$("ssid").value.trim();if(!ssid){ban("bad","Enter an SSID first.");return}ban("wait","Saving and connecting…");const r=await fetch("/api/settings",{method:"POST",headers:{"Content-Type":"application/json"},body:JSON.stringify({wifi_ssid:ssid,wifi_password:$("pw").value})});if(!r.ok){ban("bad","Save failed");return}poll()}
scan(0);
</script></body></html>
)HTML";
