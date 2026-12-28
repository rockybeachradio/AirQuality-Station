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
.wifiicon{display:inline-flex;align-items:center;justify-content:center;width:32px;height:32px;border-radius:10px;background:#1d2b44;color:#93a4bd;flex:0 0 auto}
.wifiicon.on{color:#bbf7d0;background:#14532d}
.wifiicon.off{color:#fecaca;background:#7f1d1d}
.wifiicon.warn{color:#bfdbfe;background:#1e3a5f}
.wifiicon svg{display:block;width:22px;height:22px}
.wifiicon .wifislash{display:none}
.wifiicon.off .wifislash{display:block}
#mqttPill,#whPill{display:none}
nav{display:flex;gap:8px;margin-top:10px}
nav button{flex:1;border:0;border-radius:10px;padding:10px;background:#1d2b44;color:var(--txt);font-weight:700;cursor:pointer}
nav button.act{background:var(--acc)}
main{padding:16px;max-width:1440px;margin:auto}
.tab{display:none}.tab.act{display:block}
.grid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:18px}
.thgrid{display:grid;grid-template-columns:repeat(auto-fill,minmax(290px,1fr));gap:12px}
.card{background:var(--card);border:1px solid var(--line);border-radius:14px;padding:14px;position:relative;overflow:visible}
.card h2{margin:0 0 10px;font-size:1rem}
.lbl{color:var(--mut);font-size:.8rem}.val{font-size:1.7rem;font-weight:800;margin:4px 0}
.meta{display:flex;justify-content:space-between;gap:8px;flex-wrap:wrap;color:var(--mut);font-size:.75rem;margin-top:6px}
.badge{font-size:13px;padding:4px 12px;border-radius:999px;font-weight:700;flex-shrink:0;line-height:1.2}
.aqhead{display:flex;justify-content:space-between;align-items:center;gap:10px;margin:0 0 10px}
.aqhead .mhead{min-width:0;flex:1}
.card h2.aqtitle,.aqtitle{margin:0;font-size:18px;font-weight:700;color:#ffffff;line-height:1.2;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.ok{background:#14532d;color:#bbf7d0}.info{background:#78350f;color:#fde68a}.alert{background:#7f1d1d;color:#fecaca}
svg.chart{width:100%;height:200px;display:block;margin-top:8px;background:#0e1728;border-radius:8px;touch-action:none}
svg.chart.aqoverall{height:180px;margin-top:10px}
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
#otaVer{font-size:13px;font-weight:500;color:var(--mut);margin:0 0 12px}
#ghOtaMsg.otaerr,#ghOtaMsg{display:block}
#ghOtaMsg.otaerr{color:#ef4444;font-weight:700}
small{color:var(--mut)}
.scale{color:var(--mut);font-size:.75rem;min-height:1.1em;margin-top:-2px}
.legend{display:flex;gap:12px;flex-wrap:wrap;color:var(--mut);font-size:.78rem;margin:14px 0 0}
.legend i{display:inline-block;width:18px;border-top:2px dashed;margin-right:6px;vertical-align:middle}
.legend .info-line{border-color:#f59e0b}.legend .warn-line{border-color:#ef4444}
.thcard{min-width:0;padding:12px 14px}
.thhead{display:flex;justify-content:space-between;align-items:center;gap:8px;margin:0 0 6px}
.thhead h2{margin:0;font-size:.95rem}
.unitbadge{font-size:.72rem;padding:3px 8px;border-radius:999px;background:#1d2b44;color:#93c5fd;font-weight:700;white-space:nowrap}
.optpill{display:inline-block;color:var(--mut);font-size:.75rem;background:#0e1728;border:1px solid var(--line);border-radius:999px;padding:2px 8px;margin:0 0 8px}
.thmx{display:grid;gap:8px 10px;align-items:center;justify-content:start;min-width:0;width:max-content;max-width:100%}
.thmx.mm{grid-template-columns:46px 112px 112px}
.thmx.mx{grid-template-columns:46px 112px}
.thcol{color:var(--mut);font-size:.72rem;font-weight:700;letter-spacing:.04em;text-transform:uppercase;text-align:center}
.thlvl{display:inline-flex;align-items:center;justify-content:center;height:32px;border-radius:8px;font-size:.72rem;font-weight:800;letter-spacing:.02em}
.thlvl.th-info{background:rgba(251,191,36,.16);color:#fbbf24;border:1px solid rgba(251,191,36,.38)}
.thlvl.th-warn{background:rgba(248,113,113,.16);color:#f87171;border:1px solid rgba(248,113,113,.38)}
.thval{display:inline-flex;align-items:center;justify-content:center;gap:4px;min-width:0;width:100%}
.thunit{color:var(--mut);font-size:.72rem;font-weight:700;white-space:nowrap}
.thmx input,.thval input,.thcard input[type=number]{width:72px;max-width:78px;min-width:0;padding:7px 4px;text-align:center;font-size:16px}
.mhead{display:flex;align-items:center;gap:8px;position:relative;min-width:0}
.infobtn{width:22px;height:22px;padding:0;border-radius:50%;border:1.5px solid #93c5fd;background:#1d2b44;color:#dbeafe;font-size:13px;font-weight:800;line-height:22px;text-align:center;cursor:pointer;flex:0 0 auto;touch-action:manipulation;display:inline-flex;align-items:center;justify-content:center}
.infobtn[aria-expanded="true"]{background:#1e3a5f;border-color:#3b82f6;color:#dbeafe}
.mpop{display:none;position:absolute;left:0;top:28px;z-index:9;width:min(300px,calc(100vw - 48px));padding:8px 10px;border-radius:10px;background:#0b1220;border:1px solid #3b82f6;color:#e8eef8;font-size:.8rem;line-height:1.45;box-shadow:0 10px 24px rgba(0,0,0,.45)}
.mpop.show{display:block}
.chartwrap{position:relative}
.charttip{display:none;position:absolute;z-index:6;min-width:148px;max-width:280px;padding:8px 10px;border-radius:10px;background:#0b1220;border:1px solid #334155;color:#e8eef8;font-size:.75rem;line-height:1.4;pointer-events:none;box-shadow:0 8px 20px rgba(0,0,0,.45)}
.charttip.show{display:block}
.charttip b{display:block;font-size:.82rem}
.thactions{display:flex;flex-direction:column;gap:10px;margin-top:12px;max-width:420px}
.thactions button.btn{width:100%;max-width:100%;margin-top:0}
.thactions #thMsg{display:block;min-height:1.2em}
input[type=checkbox]{appearance:auto;-webkit-appearance:checkbox;width:18px;height:18px;min-width:18px;padding:0;margin:0;border-radius:3px;accent-color:var(--acc);flex:0 0 auto;vertical-align:middle;background:transparent}
.chkrow{display:flex;align-items:center;gap:8px;margin:.55rem 0 .2rem;color:var(--txt);font-size:.9rem}
.authstat{display:flex;align-items:center;justify-content:space-between;gap:8px;margin:0 0 8px}
button.danger{background:#b91c1c}
.modal{display:none;position:fixed;inset:0;z-index:40;background:rgba(2,6,23,.72);align-items:center;justify-content:center;padding:16px}
.modal.show{display:flex}
.modalbox{width:min(420px,100%);background:#152033;border:1px solid #7f1d1d;border-radius:14px;padding:16px}
.modalbox h2{margin:0 0 8px;color:#fecaca}
.modalbox p{margin:0 0 14px;color:var(--txt);line-height:1.45}
.modalbtns{display:flex;flex-direction:column;gap:10px}
.modalbtns button.btn{margin-top:0}
.aqtop{display:flex;gap:12px;align-items:flex-start;flex-wrap:wrap;margin:0 0 22px}
.aqstatus{flex:1 1 280px;padding:12px 14px;border-radius:14px;line-height:1.35;border:1px solid var(--line);background:#1d2b44;color:var(--txt)}
.aqstatustxt{font-weight:700}
.aqstatus.ok{background:#1d2b44;color:#e8eef8;border-color:#3b82f6}
.aqstatus.info{background:#78350f;color:#fde68a;border-color:#92400e}
.aqstatus.warn{background:#7f1d1d;color:#fee2e2;border-color:#991b1b}
.touchbtn{display:inline-flex;align-items:center;justify-content:center;gap:6px;height:32px;padding:0 10px;border:0;border-radius:999px;background:#1e3a5f;color:#bfdbfe;font-size:.78rem;font-weight:700;cursor:pointer;flex:0 0 auto}
.touchbtn.on{background:#14532d;color:#bbf7d0}
.touchbtn svg{width:16px;height:16px;display:block}
.sysgrid{display:grid;grid-template-columns:1fr 1fr;gap:8px 12px}
.sysitem{background:#0e1728;border:1px solid var(--line);border-radius:10px;padding:8px 10px}
.sysitem b{display:block;font-size:1.05rem;margin-top:2px}
.roval{padding:9px;border-radius:8px;border:1px solid var(--line);background:#0e1728;color:var(--mut)}
#ipv6Box{display:none}
#netIpv6{display:block;white-space:pre-wrap;word-break:break-all;font-weight:700}
.zoomseg{display:flex;background:#152033;border:1px solid var(--line);border-radius:12px;overflow:hidden;flex:0 0 auto;align-self:flex-start;height:auto}
.zoomseg button{width:auto;margin:0;border:0;border-radius:0;background:transparent;color:var(--txt);padding:10px 14px;font-weight:700;cursor:pointer}
.zoomseg button.act{background:var(--acc)}
.derived{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:12px;margin:0 0 14px}
.derived .card{padding:12px 14px}
.derived .val{font-size:1.35rem;margin:2px 0 0}
.statline{color:var(--mut);font-size:.78rem;margin-top:8px}
@media(max-width:900px){
  .grid,.derived{grid-template-columns:1fr}
}
@media(max-width:640px){
  .row{grid-template-columns:1fr}
  .top{flex-direction:column;align-items:stretch}
  .pills{width:100%}
  nav button{padding:10px 6px;font-size:.9rem}
}
</style>
</head>
<body>
<header>
  <div class="top">
    <h1 id="brandTitle">AirQuality Station</h1>
    <div class="pills">
      <span class="wifiicon off" id="wifiPill" title="Wi-Fi" aria-label="Wi-Fi">
        <svg viewBox="0 0 24 24" aria-hidden="true">
          <circle cx="12" cy="18.2" r="1.7" fill="currentColor"/>
          <path d="M8.15 14.35a5.45 5.45 0 0 1 7.7 0" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round"/>
          <path d="M5.35 11.15a9.4 9.4 0 0 1 13.3 0" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round"/>
          <path d="M2.55 7.95a13.35 13.35 0 0 1 18.9 0" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round"/>
          <path class="wifislash" d="M5 5.2 L19 19.2" fill="none" stroke="currentColor" stroke-width="2.2" stroke-linecap="round"/>
        </svg>
      </span>
      <span class="pill off" id="mqttPill">MQTT</span>
      <span class="pill off" id="whPill">Webhook</span>
      <button type="button" class="touchbtn" id="touchBtn" onclick="digitalTouchPress()" title="Touch" aria-label="Touch">
        <svg viewBox="0 0 24 24" aria-hidden="true"><path d="M12 3.5a2 2 0 0 1 2 2V11h1.2a2.3 2.3 0 0 1 2.3 2.3V16a5 5 0 0 1-5 5h-.8A5.2 5.2 0 0 1 6.5 15.8V13A2 2 0 0 1 8.5 11H10V5.5a2 2 0 0 1 2-2z" fill="currentColor"/></svg>
        <span data-i18n="touchShort">Touch</span>
      </button>
      <button class="btn" style="width:auto;margin:0;padding:8px 12px" onclick="refreshEpd()" data-i18n="refreshEpd">Refresh E-Paper</button>
    </div>
  </div>
  <nav>
    <button id="tabAq" class="act" onclick="showTab('aq')" data-i18n="tabAq">AirQuality</button>
    <button id="tabTh" onclick="showTab('th')" data-i18n="tabTh">Thresholds</button>
    <button id="tabSet" onclick="showTab('set')" data-i18n="tabSet">Settings</button>
  </nav>
</header>
<main>
  <section id="aq" class="tab act">
    <div class="aqtop">
      <div class="aqstatus ok" id="aqStatus">
        <div class="aqstatustxt" id="aqStatusText">Air Quality: Good — All metrics optimal</div>
        <div class="chartwrap" id="aqOverallWrap"><svg class="chart aqoverall" id="aqOverallChart" data-key="overall" viewBox="0 0 640 180" preserveAspectRatio="none"></svg><div class="charttip"></div></div>
      </div>
      <div class="zoomseg" id="zoomSeg" role="group" aria-label="Chart zoom">
        <button type="button" data-h="1">1 h</button>
        <button type="button" data-h="6">6 h</button>
        <button type="button" data-h="24" class="act">24 h</button>
      </div>
    </div>
    <p class="lbl" id="derivedTitle" data-i18n="derived">Derived Climate</p>
    <div class="derived" id="derived"></div>
    <div class="grid" id="cards"></div>
    <p class="legend"><span><i class="info-line"></i><span data-i18n="info">Info</span></span><span><i class="warn-line"></i><span data-i18n="warnEpd">Warn (e-paper alerts)</span></span></p>
  </section>
  <section id="th" class="tab">
    <form id="thForm" onsubmit="saveThresholds(event)">
      <div class="thgrid" id="thCards"></div>
      <div class="card thactions">
        <button class="btn" type="submit" data-i18n="saveTh">Save Thresholds</button>
        <button class="btn sec" type="button" onclick="resetThresholdDefaults()" data-i18n="resetTh">Reset to Recommended Defaults</button>
        <small id="thMsg"></small>
      </div>
    </form>
  </section>
  <section id="set" class="tab">
    <div class="grid">
      <form class="card" id="langForm" onsubmit="saveLangUnits(event)">
        <h2 data-i18n="langCard">Device, Language &amp; Units</h2>
        <label data-i18n="deviceName">Device Name</label>
        <input id="device_name" maxlength="39" autocomplete="off">
        <label data-i18n="language">Language</label>
        <select id="ui_lang"><option value="en">English</option><option value="de">Deutsch</option></select>
        <label data-i18n="tempUnit">Temperature Unit</label>
        <select id="temp_unit"><option value="C">°C (Celsius)</option><option value="F">°F (Fahrenheit)</option></select>
        <button class="btn" type="submit" data-i18n="saveLang">Save device, language &amp; units</button>
        <small id="langMsg"></small>
      </form>

      <form class="card" id="wifiForm" onsubmit="saveWifi(event)">
        <h2 data-i18n="wifiCard">Wi-Fi Settings</h2>
        <label data-i18n="network">Network</label>
        <select id="ssidSel" onchange="onSsidSel()"></select>
        <button class="btn sec" type="button" onclick="scanWifi(true)" data-i18n="rescan">Rescan</button>
        <div id="manualWrap" style="display:none">
          <label data-i18n="manualSsid">Manual SSID</label>
        </div>
        <label data-i18n="ssidUser">SSID / Username</label>
        <input type="text" name="username" id="wifi_ssid" autocomplete="username" autocapitalize="off" spellcheck="false">
        <label data-i18n="password">Password</label>
        <input type="password" name="password" id="wifi_password" autocomplete="current-password" data-i18n-placeholder="unchangedEmpty" placeholder="unchanged if empty">
        <div class="banner wait" id="wifiBanner"></div>
        <button class="btn" type="submit" data-i18n="saveWifi">Save Wi-Fi</button>
      </form>

      <form class="card" onsubmit="saveNet(event)">
        <h2 data-i18n="netCard">IP / Network Settings</h2>
        <div class="meta"><span>IP</span><b id="netIp">--</b></div>
        <div class="meta"><span>MAC</span><b id="netMac">--</b></div>
        <div class="meta"><span>RSSI</span><b id="netRssi">--</b></div>
        <div class="meta"><span>mDNS</span><b id="netMdns">airquality-station.local</b></div>
        <div class="meta"><span>IPv6</span><b id="netIpv6">--</b></div>
        <label data-i18n="webUrl">WebUI URL</label>
        <input id="web_url" maxlength="128" placeholder="https://airqualitystation.example" autocomplete="off">
        <small data-i18n="webUrlHint">Optional public/proxy URL used by the E-Paper QR code. Leave empty to use the station IP.</small>
        <label data-i18n="ipv6Mode">IPv6</label>
        <select id="ipv6_mode" onchange="toggleIpv6()">
          <option value="auto" data-i18n="ipv6Auto">Auto (SLAAC)</option>
          <option value="static" data-i18n="ipv6Static">Static</option>
          <option value="off" data-i18n="off">Off</option>
        </select>
        <div id="ipv6Box">
          <label data-i18n="ipv6Addr">IPv6 address</label>
          <input id="ipv6_addr" placeholder="fd00:dead:beef:20::50" autocomplete="off">
          <div class="row">
            <div><label data-i18n="ipv6Prefix">Prefix length</label><input id="ipv6_prefix" type="number" min="1" max="128" value="64"></div>
            <div><label data-i18n="ipv6Gw">IPv6 gateway</label><input id="ipv6_gw" placeholder="" autocomplete="off"></div>
          </div>
          <label data-i18n="ipv6Dns">IPv6 DNS</label>
          <input id="ipv6_dns" placeholder="" autocomplete="off">
        </div>
        <label data-i18n="addressing">Addressing</label>
        <select id="use_dhcp" onchange="toggleStatic()"><option value="1">DHCP</option><option value="0" data-i18n="staticIp">Static IP</option></select>
        <div id="staticBox">
          <div class="row">
            <div><label>IP</label><input id="static_ip" placeholder="192.168.1.50"></div>
            <div><label data-i18n="gateway">Gateway</label><input id="gateway" placeholder="192.168.1.1"></div>
          </div>
          <div class="row">
            <div><label data-i18n="subnet">Subnet</label><input id="subnet" placeholder="255.255.255.0"></div>
            <div><label>DNS</label><input id="dns" placeholder="192.168.1.1"></div>
          </div>
        </div>
        <button class="btn" type="submit" data-i18n="saveNet">Save network</button>
        <small id="netMsg"></small>
      </form>

      <form class="card" onsubmit="saveAuth(event)">
        <h2 data-i18n="authCard">WebUI Security</h2>
        <div class="authstat"><span data-i18n="authStatus">Protection</span><span class="pill" id="authStatus">Off</span></div>
        <label data-i18n="username">Username</label>
        <input id="web_user" autocomplete="username">
        <label data-i18n="password">Password</label>
        <input id="web_password" type="password" autocomplete="new-password" data-i18n-placeholder="authPh" placeholder="empty keeps current; blank+save with clear">
        <label class="chkrow" id="webClearWrap" style="display:none"><input type="checkbox" id="web_clear"> <span data-i18n="disableAuth">Disable password protection</span></label>
        <button class="btn" type="submit" data-i18n="saveAuth">Save security</button>
        <small id="authMsg"></small>
      </form>

      <form class="card" onsubmit="saveMqtt(event)">
        <h2 data-i18n="mqttCard">MQTT Settings (Home Assistant)</h2>
        <label data-i18n="enable">Enable</label>
        <select id="mqtt_enabled"><option value="0" data-i18n="off">Off</option><option value="1" data-i18n="on">On</option></select>
        <label data-i18n="broker">Broker</label><input id="mqtt_host">
        <div class="row">
          <div><label data-i18n="port">Port</label><input id="mqtt_port" type="number"></div>
          <div><label data-i18n="username">Username</label><input id="mqtt_user"></div>
        </div>
        <label data-i18n="password">Password</label><input id="mqtt_password" type="password" data-i18n-placeholder="unchangedEmpty" placeholder="unchanged if empty">
        <button class="btn" type="submit" data-i18n="saveMqtt">Save MQTT</button>
        <small id="mqttMsg"></small>
      </form>

      <form class="card" onsubmit="saveWebhook(event)">
        <h2 data-i18n="whCard">Webhook Settings (Homey Pro)</h2>
        <label data-i18n="enable">Enable</label>
        <select id="webhook_enabled"><option value="0" data-i18n="off">Off</option><option value="1" data-i18n="on">On</option></select>
        <label>URL</label><input id="webhook_url">
        <label data-i18n="intervalS">Interval (seconds)</label><input id="webhook_interval" type="number" min="10" max="3600">
        <button class="btn" type="submit" data-i18n="saveWh">Save webhook</button>
        <small id="whMsg"></small>
      </form>

      <form class="card" onsubmit="saveDisplay(event)">
        <h2 data-i18n="dispCard">Display &amp; Calibration</h2>
        <label data-i18n="tempOffset">Temp software offset (°C)</label>
        <input id="temp_offset" type="number" step="0.1" min="-10" max="10">
        <label data-i18n="fullRefresh">Full-refresh interval (updates)</label>
        <input id="full_refresh_every" type="number" min="1" max="120">
        <label data-i18n="dispInterval">E-Paper update interval</label>
        <div class="roval" id="dispIntervalVal">60 s</div>
        <label data-i18n="fanAuto">Automatic SEN55 fan cleaning</label>
        <select id="fan_auto_clean"><option value="1" data-i18n="fanOn">On (every 7 days)</option><option value="0" data-i18n="off">Off</option></select>
        <button class="btn" type="submit" data-i18n="saveDisp">Save display</button>
        <button class="btn sec" type="button" onclick="cleanFan()" data-i18n="cleanFan">Clean SEN55 Fan Now</button>
        <div class="meta" style="margin-top:12px;align-items:center">
          <span data-i18n="touchBtn">Touch Button (GPIO3)</span>
          <span class="pill" id="touchPill">Idle · LOW</span>
        </div>
        <small id="dispMsg"></small>
      </form>

      <div class="card" id="sysCard">
        <h2 data-i18n="sysCard">System Info</h2>
        <div class="sysgrid">
          <div class="sysitem"><span class="lbl" data-i18n="cpuLoad">CPU load</span><b id="sysCpu">--</b></div>
          <div class="sysitem"><span class="lbl" data-i18n="heapUse">RAM / heap</span><b id="sysHeap">--</b></div>
          <div class="sysitem"><span class="lbl" data-i18n="appUse">App partition</span><b id="sysApp">--</b></div>
          <div class="sysitem"><span class="lbl" data-i18n="fsUse">LittleFS</span><b id="sysFs">--</b></div>
        </div>
      </div>

      <div class="card">
        <h2 data-i18n="histCard">History Export</h2>
        <p class="lbl" data-i18n="histDesc">Download the last 24 hours of sensor history as a CSV file.</p>
        <button class="btn" type="button" onclick="exportCsv()" data-i18n="exportCsv">CSV 24h</button>
      </div>

      <div class="card">
        <h2 data-i18n="cfgCard">Configuration Backup</h2>
        <button class="btn" type="button" onclick="exportConfig()" data-i18n="exportCfg">Export Config (JSON)</button>
        <label data-i18n="importCfg">Import Config (JSON)</label>
        <input type="file" id="cfgFile" accept=".json,application/json">
        <button class="btn sec" type="button" onclick="importConfig()" data-i18n="importCfg">Import Config (JSON)</button>
        <small id="cfgMsg"></small>
      </div>

      <div class="card">
        <h2 data-i18n="otaCard">Firmware Update (OTA)</h2>
        <div class="fwver" id="otaVer">Current Version: --</div>
        <div class="lbl" id="otaLastCheck">Last checked: --</div>
        <button class="btn" type="button" onclick="checkGithubOta()" data-i18n="checkOta">Check for Update on GitHub</button>
        <small id="ghOtaMsg" data-i18n="otaHint">GitHub release status will appear here.</small>
        <div id="ghUpdateBox" style="display:none;margin-top:10px">
          <div class="fwver" id="otaLatest">Update available: --</div>
          <button class="btn" type="button" onclick="installGithubOta()" data-i18n="updateNow">Update Now</button>
        </div>
        <div class="bar"><i id="ghOtaBar"></i></div>
        <p class="lbl" style="margin-top:14px" data-i18n="manualOta">Manual firmware.ota.bin upload</p>
        <div class="drop" id="drop" onclick="fw.click()" data-i18n="dropFw">Drop firmware.ota.bin here or click to choose</div>
        <input type="file" id="fw" accept=".bin" hidden>
        <div class="bar"><i id="otaBar"></i></div>
        <small id="otaMsg" data-i18n="selectFw">Select a firmware.ota.bin image to upload.</small>
        <button class="btn" type="button" onclick="uploadFw()" data-i18n="uploadFw">Upload firmware</button>
      </div>

      <div class="card">
        <h2 data-i18n="resetCard">Factory Reset</h2>
        <p class="lbl" data-i18n="resetWarn">This erases all settings, including Wi-Fi credentials, and reboots into AP setup mode.</p>
        <button class="btn danger" type="button" onclick="openFactoryReset()" data-i18n="resetBtn">Factory Reset (incl. Wi-Fi)</button>
        <small id="resetMsg"></small>
      </div>
    </div>
  </section>
</main>
<div class="modal" id="resetModal" role="dialog" aria-modal="true" aria-labelledby="resetModalTitle">
  <div class="modalbox">
    <h2 id="resetModalTitle" data-i18n="resetConfirmTitle">Confirm factory reset</h2>
    <p data-i18n="resetConfirmBody">All settings including Wi-Fi credentials will be erased. The device will reboot into AP setup mode. Continue?</p>
    <div class="modalbtns">
      <button class="btn danger" type="button" onclick="confirmFactoryReset()" data-i18n="resetConfirmYes">Yes, erase everything</button>
      <button class="btn sec" type="button" onclick="closeFactoryReset()" data-i18n="resetConfirmNo">Cancel</button>
    </div>
  </div>
</div>
<script>
const METRICS=[
  {k:"temperature",l:"Temperature",t:"Temperature",u:"°C",d:1,scale:"",optC:[19,23],lo:"temp_min",hi:"temp_max",ilo:"temp_info_min",ihi:"temp_info_max"},
  {k:"humidity",l:"Humidity",t:"Humidity",u:"%",d:0,scale:"",opt:"40 – 60 %",lo:"humidity_min",hi:"humidity_max",ilo:"humidity_info_min",ihi:"humidity_info_max"},
  {k:"voc",l:"VOC",t:"VOC",u:"Idx",d:0,scale:"1–500",opt:"1 – 150",hi:"voc_max",ihi:"voc_info_max"},
  {k:"nox",l:"NOx",t:"NOx",u:"Idx",d:0,scale:"1–500",opt:"1 – 20",hi:"nox_max",ihi:"nox_info_max"},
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
const TEMP_TH=["temp_info_min","temp_info_max","temp_min","temp_max"];
const I18N={
en:{
  tabAq:"AirQuality",tabTh:"Thresholds",tabSet:"Settings",refreshEpd:"Refresh E-Paper",exportCsv:"CSV 24h",
  histCard:"History Export",histDesc:"Download the last 24 hours of sensor history as a CSV file.",
  temperature:"Temperature",humidity:"Humidity",
  info:"Info",warn:"Warn",ok:"OK",warnEpd:"Warn (e-paper alerts)",saveTh:"Save Thresholds",resetTh:"Reset to Recommended Defaults",
  langCard:"Device, Language & Units",deviceName:"Device Name",language:"Language",tempUnit:"Temperature Unit",saveLang:"Save device, language & units",
  wifiCard:"Wi-Fi Settings",network:"Network",rescan:"Rescan",manualSsid:"Manual SSID",ssidUser:"SSID / Username",
  password:"Password",unchangedEmpty:"unchanged if empty",saveWifi:"Save Wi-Fi",netCard:"IP / Network Settings",
  addressing:"Addressing",staticIp:"Static IP",gateway:"Gateway",subnet:"Subnet",saveNet:"Save network",
  authCard:"WebUI Security",authStatus:"Protection",authActive:"Active",authOff:"Off",username:"Username",authPh:"empty keeps current; blank+save with clear",
  disableAuth:"Disable password protection",saveAuth:"Save security",mqttCard:"MQTT Settings (Home Assistant)",
  enable:"Enable",off:"Off",on:"On",broker:"Broker",port:"Port",saveMqtt:"Save MQTT",
  whCard:"Webhook Settings (Homey Pro)",intervalS:"Interval (seconds)",saveWh:"Save webhook",
  dispCard:"Display & Calibration",tempOffset:"Temp software offset (°C)",fullRefresh:"Full-refresh interval (updates)",
  fanAuto:"Automatic SEN55 fan cleaning",fanOn:"On (every 7 days)",saveDisp:"Save display",cleanFan:"Clean SEN55 Fan Now",
  touchBtn:"Touch Button (GPIO3)",touchPressed:"Pressed",touchIdle:"Idle",touchNotArmed:"(not armed)",
  cfgCard:"Configuration Backup",exportCfg:"Export Config (JSON)",importCfg:"Import Config (JSON)",
  otaCard:"Firmware Update (OTA)",checkOta:"Check for Update on GitHub",otaHint:"GitHub release status will appear here.",
  updateNow:"Update Now",manualOta:"Manual firmware.ota.bin upload",dropFw:"Drop firmware.ota.bin here or click to choose",
  selectFw:"Select a firmware.ota.bin image to upload.",uploadFw:"Upload firmware",
  resetCard:"Factory Reset",resetWarn:"This erases all settings, including Wi-Fi credentials, and reboots into AP setup mode.",
  resetBtn:"Factory Reset (incl. Wi-Fi)",resetConfirmTitle:"Confirm factory reset",
  resetConfirmBody:"All settings including Wi-Fi credentials will be erased. The device will reboot into AP setup mode. Continue?",
  resetConfirmYes:"Yes, erase everything",resetConfirmNo:"Cancel",resetting:"Resetting and rebooting…",resetFail:"Factory reset failed",
  mqttErr:"MQTT error",whErr:"Webhook error",
  hysteresis:"Hysteresis (%)",hystAria:"What is Hysteresis?",
  hystInfo:"Prevents alerts from flickering on and off when a reading hovers right at a threshold. Once an alert triggers, the value must move back inside the safe range by this percentage (e.g. 2%) before the alert clears.",
  min:"Min",max:"Max",optimal:"Optimal",scale:"Scale",now:"Now",saved:"Saved",saveFailed:"Save failed",
  defaultsLoaded:"Recommended defaults loaded. Click Save Thresholds to apply.",
  wifiOff:"Wi-Fi: Offline",wifiOn:"Wi-Fi connected",apMode:"AP: AirQuality-Station",mqttOn:"MQTT on",mqttOff:"MQTT off",
  currentVer:"Current Version",checking:"Checking...",checkFailed:"Check failed",updateAvail:"Update available",
  upToDate:"Up to date",otaStart:"Starting GitHub update…",otaFail:"GitHub update failed",
  otaRun:"Downloading and flashing — device will reboot when finished.",
  otaProg:"Downloading and flashing ",otaProg2:"% — device will reboot when finished.",
  fanOk:"SEN55 fan cleaning started",fanFail:"Fan clean failed",needJson:"Choose a JSON backup first.",
  imported:"Config imported",importFail:"Import failed",scanning:"Scanning…",manualSsidOpt:"Manual SSID...",
  connecting:"Connecting to Wi-Fi…",connected:"Connected. LAN IP ",openUi:"Open ",
  wifiFail:"Wi-Fi failed: ",retryAp:". AP stays on so you can retry.",wifiTimeout:"Wi-Fi test timed out. AP stays on so you can retry.",
  savingWifi:"Saving and testing Wi-Fi…",needFw:"Choose firmware.ota.bin first.",uploading:"Uploading ",
  uploadFail:"Upload failed",spanMin:"last {n} min",spanH:"last {n} h",agoMin:"{n} min ago",
  infoTemp:"Indoor Temp from the SEN55. Comfort is typically around 20–22 °C. Internal readings stay in °C.",
  infoHum:"Humidity (RH) from the SEN55. Indoor comfort is typically 40–60 % relative humidity.",
  infoVoc:"VOC Index is a Sensirion relative index from 1–500. 100 is the recent average; higher values mean more volatile organic compounds.",
  infoNox:"NOx Index is a Sensirion relative index from 1–500 for nitrogen-oxide events such as combustion. 1 is typical clean indoor air.",
  infoPm1:"PM1.0 counts particles smaller than 1.0 µm. These ultrafine particles can reach deep into the lungs.",
  infoPm25:"PM2.5 counts particles smaller than 2.5 µm. Fine particles are linked to respiratory and cardiovascular health.",
  infoPm4:"PM4.0 counts particles smaller than 4.0 µm. These respirable particles can enter the airways.",
  infoPm10:"PM10 counts particles smaller than 10 µm, including dust and pollen that can irritate the nose and throat.",
  metricInfo:"About this metric",
  derived:"Derived Climate",dewPoint:"Dew Point",absHum:"Absolute Humidity",avg:"Avg",
  infoDew:"Dew point is calculated from temperature and relative humidity. When indoor surfaces cool toward this temperature, condensation and mold risk rise.",
  infoAbs:"Absolute humidity is the water mass in air (g/m³). Unlike relative humidity, it is useful for comparing indoor and outdoor air when deciding whether to ventilate.",
  aqOk:"Air Quality: Good — All metrics optimal",
  aqInfo:"Air Quality: Info — {m} outside optimal range",
  aqWarn:"Air Quality: Warning — {m} above warning threshold",
  aqWait:"Air Quality: Waiting for sensor readings",
  touchShort:"Touch",lastChecked:"Last checked",neverChecked:"never",
  sysCard:"System Info",cpuLoad:"CPU load",heapUse:"RAM / heap",appUse:"App partition",fsUse:"LittleFS",
  peak:"peak",dispInterval:"E-Paper update interval",
  webUrl:"WebUI URL",webUrlHint:"Optional public/proxy URL used by the E-Paper QR code. Leave empty to use the station IP.",
  ipv6Mode:"IPv6",ipv6Auto:"Auto (SLAAC)",ipv6Static:"Static",ipv6Addr:"IPv6 address",ipv6Prefix:"Prefix length",
  ipv6Gw:"IPv6 gateway",ipv6Dns:"IPv6 DNS",invalidUrl:"Enter a valid http:// or https:// URL",
  invalidIpv6:"Enter a valid IPv6 address"
},
de:{
  tabAq:"AirQuality",tabTh:"Schwellenwerte",tabSet:"Einstellungen",refreshEpd:"E-Paper aktualisieren",exportCsv:"CSV 24h",
  histCard:"Verlaufsdaten-Export",histDesc:"Laden Sie die Sensordaten der letzten 24 Stunden als CSV-Datei herunter.",
  temperature:"Temperatur",humidity:"Humidity",
  info:"Info",warn:"Warn",ok:"OK",warnEpd:"Warn (E-Paper-Alarme)",saveTh:"Schwellenwerte speichern",resetTh:"Empfohlene Standardwerte",
  langCard:"Gerät, Sprache & Einheiten",deviceName:"Gerätename",language:"Sprache",tempUnit:"Temperatureinheit",saveLang:"Gerät, Sprache & Einheiten speichern",
  wifiCard:"WLAN-Einstellungen",network:"Netzwerk",rescan:"Neu suchen",manualSsid:"SSID manuell",ssidUser:"SSID / Benutzername",
  password:"Passwort",unchangedEmpty:"leer lassen, um beizubehalten",saveWifi:"WLAN speichern",netCard:"IP- / Netzwerkeinstellungen",
  addressing:"Adressierung",staticIp:"Statische IP",gateway:"Gateway",subnet:"Subnetz",saveNet:"Netzwerk speichern",
  authCard:"WebUI-Sicherheit",authStatus:"Schutz",authActive:"Aktiv",authOff:"Aus",username:"Benutzername",authPh:"leer behält das aktuelle Passwort",
  disableAuth:"Passwortschutz deaktivieren",saveAuth:"Sicherheit speichern",mqttCard:"MQTT-Einstellungen (Home Assistant)",
  enable:"Aktivieren",off:"Aus",on:"Ein",broker:"Broker",port:"Port",saveMqtt:"MQTT speichern",
  whCard:"Webhook-Einstellungen (Homey Pro)",intervalS:"Intervall (Sekunden)",saveWh:"Webhook speichern",
  dispCard:"Display & Kalibrierung",tempOffset:"Temp-Softwareoffset (°C)",fullRefresh:"Vollaktualisierung (Updates)",
  fanAuto:"Automatische SEN55-Lüfterreinigung",fanOn:"Ein (alle 7 Tage)",saveDisp:"Display speichern",cleanFan:"SEN55-Lüfter jetzt reinigen",
  touchBtn:"Touch-Button (GPIO3)",touchPressed:"Gedrückt",touchIdle:"Nicht gedrückt",touchNotArmed:"(nicht bereit)",
  cfgCard:"Konfigurationssicherung",exportCfg:"Konfiguration exportieren (JSON)",importCfg:"Konfiguration importieren (JSON)",
  otaCard:"Firmware-Update (OTA)",checkOta:"Auf GitHub nach Update suchen",otaHint:"Der GitHub-Release-Status erscheint hier.",
  updateNow:"Jetzt aktualisieren",manualOta:"Manueller Upload von firmware.ota.bin",dropFw:"firmware.ota.bin hier ablegen oder klicken",
  selectFw:"Bitte eine firmware.ota.bin-Datei wählen.",uploadFw:"Firmware hochladen",
  resetCard:"Werkseinstellungen",resetWarn:"Löscht alle Einstellungen inklusive WLAN-Zugangsdaten und startet im AP-Einrichtungsmodus neu.",
  resetBtn:"Auf Werkseinstellungen zurücksetzen",resetConfirmTitle:"Sicherheitsabfrage",
  resetConfirmBody:"Alle Einstellungen inklusive WLAN-Zugangsdaten werden gelöscht. Das Gerät startet im AP-Einrichtungsmodus neu. Fortfahren?",
  resetConfirmYes:"Ja, alles löschen",resetConfirmNo:"Abbrechen",resetting:"Zurücksetzen und Neustart…",resetFail:"Zurücksetzen fehlgeschlagen",
  mqttErr:"MQTT-Fehler",whErr:"Webhook-Fehler",
  hysteresis:"Hysteresis (%)",hystAria:"Was ist Hysteresis?",
  hystInfo:"Verhindert, dass Alarme flackern, wenn ein Messwert genau an einer Schwelle liegt. Nach einem Alarm muss der Wert um diesen Prozentsatz (z. B. 2 %) wieder in den sicheren Bereich zurückkehren, bevor der Alarm endet.",
  min:"Min",max:"Max",optimal:"Optimal",scale:"Skala",now:"Jetzt",saved:"Gespeichert",saveFailed:"Speichern fehlgeschlagen",
  defaultsLoaded:"Empfohlene Standardwerte geladen. Zum Übernehmen Schwellenwerte speichern.",
  wifiOff:"WLAN: Offline",wifiOn:"WLAN verbunden",apMode:"AP: AirQuality-Station",mqttOn:"MQTT ein",mqttOff:"MQTT aus",
  currentVer:"Aktuelle Version",checking:"Prüfe...",checkFailed:"Prüfung fehlgeschlagen",updateAvail:"Update verfügbar",
  upToDate:"Aktuell",otaStart:"GitHub-Update wird gestartet…",otaFail:"GitHub-Update fehlgeschlagen",
  otaRun:"Download und Flash — das Gerät startet danach neu.",
  otaProg:"Download und Flash ",otaProg2:"% — das Gerät startet danach neu.",
  fanOk:"SEN55-Lüfterreinigung gestartet",fanFail:"Lüfterreinigung fehlgeschlagen",needJson:"Bitte zuerst eine JSON-Sicherung wählen.",
  imported:"Konfiguration importiert",importFail:"Import fehlgeschlagen",scanning:"Suche…",manualSsidOpt:"SSID manuell...",
  connecting:"Verbinde mit WLAN…",connected:"Verbunden. LAN-IP ",openUi:"Öffnen ",
  wifiFail:"WLAN fehlgeschlagen: ",retryAp:". Der AP bleibt aktiv, damit Sie es erneut versuchen können.",
  wifiTimeout:"WLAN-Test abgelaufen. Der AP bleibt aktiv, damit Sie es erneut versuchen können.",
  savingWifi:"WLAN wird gespeichert und geprüft…",needFw:"Bitte zuerst firmware.ota.bin wählen.",uploading:"Hochladen ",
  uploadFail:"Upload fehlgeschlagen",spanMin:"letzte {n} Min.",spanH:"letzte {n} h",agoMin:"vor {n} Min.",
  infoTemp:"Innenraum-Temp vom SEN55. Komfort liegt typischerweise bei 20–22 °C. Interne Werte bleiben in °C.",
  infoHum:"Humidity (RH) vom SEN55. Innenraumkomfort liegt typischerweise bei 40–60 % relativer Feuchte.",
  infoVoc:"VOC Index ist ein relativer Sensirion-Index von 1–500. 100 entspricht dem jüngsten Mittelwert; höhere Werte bedeuten mehr flüchtige organische Verbindungen.",
  infoNox:"NOx Index ist ein relativer Sensirion-Index von 1–500 für Stickoxid-Ereignisse wie Verbrennung. 1 entspricht typischer sauberer Innenraumluft.",
  infoPm1:"PM1.0 erfasst Partikel kleiner als 1,0 µm. Diese ultrafeinen Partikel können tief in die Lunge gelangen.",
  infoPm25:"PM2.5 erfasst Partikel kleiner als 2,5 µm. Feinstaub ist mit Atemwegs- und Herz-Kreislauf-Belastung verbunden.",
  infoPm4:"PM4.0 erfasst Partikel kleiner als 4,0 µm. Diese lungengängigen Partikel können in die Atemwege gelangen.",
  infoPm10:"PM10 erfasst Partikel kleiner als 10 µm, darunter Staub und Pollen, die Nase und Rachen reizen können.",
  metricInfo:"Info zu diesem Messwert",
  derived:"Berechnete Raumluft-Werte",dewPoint:"Taupunkt",absHum:"Absolute Feuchte",avg:"Ø",
  infoDew:"Der Taupunkt wird aus Temperatur und relativer Feuchte berechnet. Kühlen Oberflächen in diesen Bereich ab, steigen Kondensations- und Schimmelrisiko.",
  infoAbs:"Die absolute Feuchte ist die Wassermenge in der Luft (g/m³). Anders als die relative Feuchte eignet sie sich zum Vergleich von Innen- und Außenluft beim Lüften.",
  aqOk:"Raumluft: Gut — Alle Werte im optimalen Bereich",
  aqInfo:"Raumluft: Hinweis — {m} außerhalb des Optimalbereichs",
  aqWarn:"Raumluft: Warnung — {m} über Warnschwelle",
  aqWait:"Raumluft: Warte auf Sensormesswerte",
  touchShort:"Touch",lastChecked:"Zuletzt geprüft",neverChecked:"nie",
  sysCard:"Systeminfo",cpuLoad:"CPU-Last",heapUse:"RAM / Heap",appUse:"App-Partition",fsUse:"LittleFS",
  peak:"Spitze",dispInterval:"E-Paper-Aktualisierungsintervall",
  webUrl:"WebUI-URL",webUrlHint:"Optionale öffentliche/Proxy-URL für den E-Paper-QR-Code. Leer lassen, um die Stations-IP zu verwenden.",
  ipv6Mode:"IPv6",ipv6Auto:"Auto (SLAAC)",ipv6Static:"Statisch",ipv6Addr:"IPv6-Adresse",ipv6Prefix:"Präfixlänge",
  ipv6Gw:"IPv6-Gateway",ipv6Dns:"IPv6-DNS",invalidUrl:"Bitte eine gültige http:// oder https:// URL eingeben",
  invalidIpv6:"Bitte eine gültige IPv6-Adresse eingeben"
}};
let status={}, settings={}, history=[], otaFile=null, apTabApplied=false, wifiScannedOnce=false, charts={}, otaCheckBusy=false;
const ZOOM_KEY="aqs_chart_zoom";
let chartZoomH=24;
try{const z=Number(localStorage.getItem(ZOOM_KEY)); if(z===1||z===6||z===24) chartZoomH=z;}catch(e){}
const $=id=>document.getElementById(id);
function lang(){const v=settings.ui_lang||status.ui_lang||"en"; return v==="de"?"de":"en"}
function t(k){const d=I18N[lang()]||I18N.en; return d[k]||I18N.en[k]||k}
function isF(){return (settings.temp_unit||status.temp_unit||"C")==="F"}
function cToF(c){return Math.round((Number(c)*9/5+32)*10)/10}
function fToC(f){return Math.round(((Number(f)-32)*5/9)*10)/10}
function dispVal(m,v){if(v===null||v===undefined||Number.isNaN(Number(v))) return v; return (m.k==="temperature"&&isF())?cToF(v):Number(v)}
function unitOf(m){return m.k==="temperature"?(isF()?"°F":"°C"):m.u}
function metricLabel(m){
  if(m.k==="temperature") return t("temperature");
  if(m.k==="humidity") return t("humidity");
  return m.l;
}
function optOf(m){
  if(m.k==="temperature"){
    const a=isF()?cToF(m.optC[0]):m.optC[0], b=isF()?cToF(m.optC[1]):m.optC[1];
    return a+" – "+b+" "+unitOf(m);
  }
  return m.opt;
}
function fmt(v,d){return (v===null||v===undefined||Number.isNaN(v))?"--":Number(v).toFixed(d)}
function setTxt(id,val){const el=$(id); if(!el) return; val=String(val); if(el.textContent!==val) el.textContent=val;}
function setDisp(el,val){if(el && el.style.display!==val) el.style.display=val;}
function pauseBackgroundPoll(){return $("th").classList.contains("act")||$("set").classList.contains("act")}
function thSrc(){return Object.assign({}, settings, status.thresholds||{})}
function deviceTitle(){return settings.device_name||status.device_name||"AirQuality Station"}
function applyDeviceName(){
  const name=deviceTitle();
  document.title=name;
  setTxt("brandTitle", name);
}
function mdnsHost(name){
  const slug=String(name||"").toLowerCase().replace(/[^a-z0-9]+/g,"-").replace(/^-+|-+$/g,"");
  return slug||"airquality-station";
}
function applyI18n(){
  document.documentElement.lang=lang();
  document.querySelectorAll("[data-i18n]").forEach(el=>{el.textContent=t(el.getAttribute("data-i18n"));});
  document.querySelectorAll("[data-i18n-placeholder]").forEach(el=>{el.setAttribute("placeholder", t(el.getAttribute("data-i18n-placeholder")));});
  applyDeviceName();
  fillAuthStatus();
}
function showTab(id){
  $("aq").classList.toggle("act",id==="aq");
  $("th").classList.toggle("act",id==="th");
  $("set").classList.toggle("act",id==="set");
  $("tabAq").classList.toggle("act",id==="aq");
  $("tabTh").classList.toggle("act",id==="th");
  $("tabSet").classList.toggle("act",id==="set");
  closePops();
  if(id==="aq"){ loadStatus(); renderCards(); }
  if(id==="th"){ renderThresholdCards(); fillThresholds(); }
  if(id==="set"){
    if(!wifiScannedOnce){ wifiScannedOnce=true; scanWifi(false); }
    checkGithubOta();
    refreshSysInfo();
    startSysPoll();
  }else{
    stopSysPoll();
  }
}
let touchTimer=null;
let lastPressCount=null;
let touchGreenUntil=0;
let sysTimer=null;
function setTouchBtn(on){
  const btn=$("touchBtn");
  if(!btn) return;
  const cls="touchbtn"+(on?" on":"");
  if(btn.className!==cls) btn.className=cls;
}
function startTouchPoll(){
  if(touchTimer) return;
  pollTouch();
  touchTimer=setInterval(pollTouch, 400);
}
function stopSysPoll(){
  if(sysTimer){ clearInterval(sysTimer); sysTimer=null; }
}
function startSysPoll(){
  stopSysPoll();
  sysTimer=setInterval(refreshSysInfo, 3000);
}
async function pollTouch(){
  try{
    const s=await fetch("/api/touch").then(r=>r.json());
    const pressed=!!s.pressed;
    const count=Number(s.press_count||0);
    if(lastPressCount===null) lastPressCount=count;
    if(count>lastPressCount){
      lastPressCount=count;
      touchGreenUntil=Date.now()+1000;
    }
    const green=pressed || Date.now()<touchGreenUntil;
    setTouchBtn(green);
    const pill=$("touchPill");
    if(pill && $("set").classList.contains("act")){
      const raw=Number(s.raw)===1?"HIGH":"LOW";
      let txt=(pressed?t("touchPressed"):t("touchIdle"))+" · "+raw;
      if(s.armed===false) txt+=" "+t("touchNotArmed");
      setTxt("touchPill", txt);
      const cls="pill"+(pressed?" on":"");
      if(pill.className!==cls) pill.className=cls;
    }
  }catch(e){}
}
async function digitalTouchPress(){
  touchGreenUntil=Date.now()+1000;
  setTouchBtn(true);
  try{
    await fetch("/api/touch/press",{method:"POST"});
  }catch(e){}
}
function fmtSys(){
  const sys=status.system||{};
  const pct=v=>(v===null||v===undefined||Number.isNaN(Number(v)))?"--":(Number(v).toFixed(1)+"%");
  setTxt("sysCpu", pct(sys.cpu_pct)+" · "+t("peak")+" "+pct(sys.cpu_peak_pct));
  setTxt("sysHeap", pct(sys.heap_pct)+" · "+t("peak")+" "+pct(sys.heap_peak_pct)+" · "+(sys.heap_used_kb??"--")+"/"+(sys.heap_total_kb??"--")+" KB");
  setTxt("sysApp", pct(sys.app_pct)+" · "+(sys.app_used_mb??"--")+"/"+(sys.app_total_mb??"--")+" MB");
  setTxt("sysFs", pct(sys.fs_pct)+" · "+(sys.fs_used_kb??"--")+"/"+(sys.fs_total_kb??"--")+" KB");
}
async function refreshSysInfo(){
  if(!$("set") || !$("set").classList.contains("act")) return;
  try{
    status=await fetch("/api/status").then(r=>r.json());
    fmtSys();
    renderNetLive();
    renderGithubOta(status.ota||{});
  }catch(e){}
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
function levelForValue(m,v){
  const th=thSrc();
  if(beyond(v, m.lo?th[m.lo]:null, m.hi?th[m.hi]:null)) return "warn";
  if(beyond(v, m.ilo?th[m.ilo]:null, m.ihi?th[m.ihi]:null)) return "info";
  return "ok";
}
function visibleHistory(){
  const n=history.length;
  if(!n) return [];
  const last=history[n-1];
  const windowS=chartZoomH*3600;
  if(ntpTs(last.ts)){
    const t1=Number(last.ts);
    const sliced=history.filter(s=>ntpTs(s.ts) && (t1-Number(s.ts))<=windowS && Number(s.ts)<=t1);
    if(sliced.length) return sliced;
  }
  const count=Math.min(n, chartZoomH*60);
  return history.slice(n-count);
}
function seriesOf(key){return visibleHistory().map(s=>s[key]).filter(v=>v!==null&&v!==undefined&&!Number.isNaN(v))}
function minMax(arr){
  if(!arr.length) return ["--","--"];
  return [Math.min(...arr), Math.max(...arr)];
}
function statsOf(m){
  const arr=seriesOf(m.k).map(x=>dispVal(m,x)).filter(v=>v!==null&&v!==undefined&&!Number.isNaN(Number(v))).map(Number);
  if(!arr.length) return {min:"--",max:"--",avg:"--"};
  const min=Math.min(...arr), max=Math.max(...arr);
  const avg=arr.reduce((a,b)=>a+b,0)/arr.length;
  return {min,max,avg};
}
function ntpTs(ts){return Number(ts)>=1700000000}
function histMeta(){
  const vis=visibleHistory();
  const n=vis.length;
  if(n<1) return {ntp:false,spanS:0,t0:0,t1:0,n:0};
  const first=vis[0], last=vis[n-1];
  if(ntpTs(first.ts) && ntpTs(last.ts) && Number(last.ts)>=Number(first.ts)){
    return {ntp:true,spanS:Math.max(60, Number(last.ts)-Number(first.ts)), t0:Number(first.ts), t1:Number(last.ts), n};
  }
  return {ntp:false,spanS:Math.max(60,(n-1)*60), t0:0, t1:n-1, n};
}
function zoomSpanLabel(){
  const meta=histMeta();
  const want=chartZoomH*3600;
  if(meta.n<2 || meta.spanS+30<want) return spanLabel(meta.spanS||60);
  return t("spanH").replace("{n}", String(chartZoomH));
}
function spanLabel(spanS){
  const mins=Math.max(1, Math.round(spanS/60));
  if(mins<90) return t("spanMin").replace("{n}", String(mins));
  let h=Math.round((spanS/3600)*10)/10;
  if(h>24) h=24;
  const hs=(Math.abs(h-Math.round(h))<0.05)?String(Math.round(h)):h.toFixed(1);
  return t("spanH").replace("{n}", hs);
}
function pad2(n){return String(n).padStart(2,"0")}
function formatAbs(ts){
  const d=new Date(Number(ts)*1000);
  if(lang()==="de") return pad2(d.getDate())+"."+pad2(d.getMonth()+1)+"."+d.getFullYear()+", "+pad2(d.getHours())+":"+pad2(d.getMinutes())+" Uhr";
  return d.getFullYear()+"-"+pad2(d.getMonth()+1)+"-"+pad2(d.getDate())+", "+pad2(d.getHours())+":"+pad2(d.getMinutes());
}
function formatTick(meta, frac){
  if(meta.ntp){
    const ts=meta.t0 + (meta.t1-meta.t0)*frac;
    const d=new Date(ts*1000);
    if(frac>=0.999) return t("now");
    return pad2(d.getHours())+":"+pad2(d.getMinutes());
  }
  if(frac>=0.999) return t("now");
  const ago=Math.round((1-frac)*meta.spanS/60);
  return "-"+ago+"m";
}
function tooltipTime(sample, idx, meta){
  if(meta.ntp && ntpTs(sample.ts)) return formatAbs(sample.ts);
  const ago=Math.max(0, meta.n-1-idx);
  if(ago===0) return t("now");
  return t("agoMin").replace("{n}", String(ago));
}
function thSummary(m){
  const th=thSrc();
  const u=unitOf(m);
  const fv=v=>fmt(dispVal(m,v), m.k==="temperature"?1:m.d);
  if(m.ilo) return t("info")+" "+fv(th[m.ilo])+"–"+fv(th[m.ihi])+" "+u+" · "+t("warn")+" "+fv(th[m.lo])+"–"+fv(th[m.hi])+" "+u;
  return t("info")+" "+fv(th[m.ihi])+" "+u+" · "+t("warn")+" "+fv(th[m.hi])+" "+u;
}
function metricInfo(m){
  return t({temperature:"infoTemp",humidity:"infoHum",voc:"infoVoc",nox:"infoNox",pm1:"infoPm1",pm25:"infoPm25",pm4:"infoPm4",pm10:"infoPm10"}[m.k])+"<br><br>"+thSummary(m);
}
function sampleOverall(sample){
  const warn=[], info=[];
  METRICS.forEach(m=>{
    const raw=sample[m.k];
    if(raw===null||raw===undefined||Number.isNaN(Number(raw))) return;
    const lv=levelForValue(m, Number(raw));
    if(lv==="warn") warn.push(metricLabel(m));
    else if(lv==="info") info.push(metricLabel(m));
  });
  if(warn.length) return {level:"warn", n:2, causes:warn};
  if(info.length) return {level:"info", n:1, causes:info};
  return {level:"ok", n:0, causes:[]};
}
function overallColor(level){
  return level==="warn"?"#ef4444":(level==="info"?"#f59e0b":"#22c55e");
}
function overallChart(){
  const w=640,h=180,pl=52,pr=12,pt=16,pb=28;
  const meta=histMeta();
  const vis=visibleHistory();
  const pts=[];
  vis.forEach((s,i)=>{
    const ov=sampleOverall(s);
    let frac=vis.length<2?0:i/(vis.length-1);
    if(meta.ntp && ntpTs(s.ts) && meta.t1>meta.t0) frac=(Number(s.ts)-meta.t0)/(meta.t1-meta.t0);
    pts.push({i,s,frac,level:ov.level,n:ov.n,causes:ov.causes});
  });
  const svg=$("aqOverallChart");
  if(!svg) return;
  if(pts.length<2){
    charts.overall=null;
    svg.setAttribute("viewBox", `0 0 ${w} ${h}`);
    svg.innerHTML="";
    return;
  }
  const xOf=frac=>pl+frac*(w-pl-pr);
  const yOf=n=>pt+(1-(n/2))*(h-pt-pb);
  pts.forEach(p=>{p.x=xOf(p.frac); p.y=yOf(p.n);});
  const levels=[{n:2,label:t("warn"),color:"#ef4444"},{n:1,label:t("info"),color:"#f59e0b"},{n:0,label:t("ok"),color:"#22c55e"}];
  const grid=levels.map(lv=>{
    const y=yOf(lv.n);
    return `<line x1="${pl}" y1="${y.toFixed(1)}" x2="${w-pr}" y2="${y.toFixed(1)}" stroke="#24344d" stroke-width="1"/>
      <text x="${pl-6}" y="${(y+4).toFixed(1)}" text-anchor="end" fill="${lv.color}" font-size="13">${lv.label}</text>`;
  }).join("");
  let steps="", areas="";
  for(let i=0;i<pts.length;i++){
    const p=pts[i];
    const x1=(i<pts.length-1)?pts[i+1].x:p.x;
    const col=overallColor(p.level);
    areas+=`<rect x="${p.x.toFixed(1)}" y="${p.y.toFixed(1)}" width="${Math.max(0,x1-p.x).toFixed(1)}" height="${(h-pb-p.y).toFixed(1)}" fill="${col}" fill-opacity="0.22"/>`;
    if(i>0){
      steps+=`<line x1="${p.x.toFixed(1)}" y1="${pts[i-1].y.toFixed(1)}" x2="${p.x.toFixed(1)}" y2="${p.y.toFixed(1)}" stroke="${col}" stroke-width="2"/>`;
    }
    steps+=`<line x1="${p.x.toFixed(1)}" y1="${p.y.toFixed(1)}" x2="${x1.toFixed(1)}" y2="${p.y.toFixed(1)}" stroke="${col}" stroke-width="2.2"/>`;
  }
  const ticks=[0,1/3,2/3,1].map(frac=>{
    const x=xOf(frac);
    return `<text x="${x.toFixed(1)}" y="${h-6}" text-anchor="${frac===0?"start":(frac===1?"end":"middle")}" fill="#93a4bd" font-size="11">${formatTick(meta,frac)}</text>`;
  }).join("");
  charts.overall={w,h,pl,pr,pt,pb,pts,meta,overall:true};
  svg.setAttribute("viewBox", `0 0 ${w} ${h}`);
  svg.innerHTML=`${grid}${areas}${steps}<g class="cross"></g>${ticks}`;
}
function chart(key,m){
  const w=640,h=200,pl=42,pr=10,pt=10,pb=24;
  const meta=histMeta();
  const vis=visibleHistory();
  const pts=[];
  vis.forEach((s,i)=>{
    const raw=s[key];
    if(raw===null||raw===undefined||Number.isNaN(Number(raw))) return;
    const v=dispVal(m, raw);
    let frac=vis.length<2?0:i/(vis.length-1);
    if(meta.ntp && ntpTs(s.ts) && meta.t1>meta.t0) frac=(Number(s.ts)-meta.t0)/(meta.t1-meta.t0);
    pts.push({i,s,raw:Number(raw),v,frac});
  });
  if(pts.length<2){
    charts[key]=null;
    return `<svg class="chart" data-key="${key}" viewBox="0 0 ${w} ${h}"></svg>`;
  }
  let lo=Math.min(...pts.map(p=>p.v)), hi=Math.max(...pts.map(p=>p.v));
  const th=thSrc();
  const lines=[];
  const add=(val,color)=>{
    if(val==null||val==="") return;
    const n=dispVal(m, Number(val));
    if(Number.isNaN(n)) return;
    lines.push({n,color});
    lo=Math.min(lo,n); hi=Math.max(hi,n);
  };
  if(m.ilo) add(th[m.ilo],"#f59e0b");
  if(m.ihi) add(th[m.ihi],"#f59e0b");
  if(m.lo) add(th[m.lo],"#ef4444");
  if(m.hi) add(th[m.hi],"#ef4444");
  if(hi-lo<0.1) hi=lo+0.1;
  const pad=(hi-lo)*0.08; lo-=pad; hi+=pad;
  const xOf=frac=>pl+frac*(w-pl-pr);
  const yOf=v=>pt+(1-(v-lo)/(hi-lo))*(h-pt-pb);
  pts.forEach(p=>{p.x=xOf(p.frac); p.y=yOf(p.v);});
  let d="", area="";
  pts.forEach((p,idx)=>{ d+=(idx?" L":"M")+p.x.toFixed(1)+" "+p.y.toFixed(1); });
  area=d+" L"+pts[pts.length-1].x.toFixed(1)+" "+(h-pb).toFixed(1)+" L"+pts[0].x.toFixed(1)+" "+(h-pb).toFixed(1)+" Z";
  const grid=[];
  for(let g=0;g<4;g++){
    const vv=hi-(hi-lo)*g/3;
    const y=yOf(vv);
    grid.push(`<line x1="${pl}" y1="${y.toFixed(1)}" x2="${w-pr}" y2="${y.toFixed(1)}" stroke="#24344d" stroke-width="1"/>`);
    grid.push(`<text x="${pl-6}" y="${(y+3).toFixed(1)}" text-anchor="end" fill="#93a4bd" font-size="11">${fmt(vv, m.k==="temperature"?1:m.d)}</text>`);
  }
  const dashes=lines.map(ln=>{
    if(ln.n<lo || ln.n>hi) return "";
    const y=yOf(ln.n);
    return `<line x1="${pl}" y1="${y.toFixed(1)}" x2="${w-pr}" y2="${y.toFixed(1)}" stroke="${ln.color}" stroke-dasharray="5 4" stroke-width="1.2"/>`;
  }).join("");
  const ticks=[0,1/3,2/3,1].map(frac=>{
    const x=xOf(frac);
    return `<text x="${x.toFixed(1)}" y="${h-6}" text-anchor="${frac===0?"start":(frac===1?"end":"middle")}" fill="#93a4bd" font-size="11">${formatTick(meta,frac)}</text>`;
  }).join("");
  charts[key]={w,h,pl,pr,pt,pb,pts,meta,m};
  const gid="g"+key;
  return `<svg class="chart" data-key="${key}" viewBox="0 0 ${w} ${h}">
    <defs><linearGradient id="${gid}" x1="0" y1="0" x2="0" y2="1"><stop offset="0%" stop-color="#3b82f6" stop-opacity="0.38"/><stop offset="100%" stop-color="#3b82f6" stop-opacity="0.02"/></linearGradient></defs>
    ${grid.join("")}${dashes}
    <path d="${area}" fill="url(#${gid})" stroke="none"/>
    <path d="${d}" fill="none" stroke="#60a5fa" stroke-width="2"/>
    <g class="cross"></g>${ticks}
  </svg>`;
}
function closePops(){
  document.querySelectorAll(".mpop.show").forEach(p=>p.classList.remove("show"));
  document.querySelectorAll(".mhead .infobtn[aria-expanded='true']").forEach(b=>b.setAttribute("aria-expanded","false"));
}
function placePop(pop, card){
  pop.style.left="0"; pop.style.right="auto";
  const pr=pop.getBoundingClientRect(), cr=card.getBoundingClientRect();
  if(pr.right>cr.right-4){ pop.style.left="auto"; pop.style.right="0"; }
  if(pop.getBoundingClientRect().left<8){ pop.style.left="0"; pop.style.right="auto"; }
}
function bindMetricInfo(){
  document.querySelectorAll(".mhead .infobtn").forEach(btn=>{
    const pop=btn.parentElement.querySelector(".mpop");
    const card=btn.closest(".card");
    const open=()=>{ closePops(); pop.classList.add("show"); btn.setAttribute("aria-expanded","true"); placePop(pop, card); };
    btn.onclick=e=>{
      e.preventDefault();
      e.stopPropagation();
      // A tap also fires mouseenter on some browsers; keep the popover open.
      if(btn.dataset.hoverOpen==="1"){ btn.dataset.hoverOpen="0"; open(); return; }
      if(pop.classList.contains("show")) closePops(); else open();
    };
    btn.onmouseenter=()=>{
      if(window.matchMedia("(hover:hover)").matches){ btn.dataset.hoverOpen="1"; open(); }
    };
    btn.parentElement.onmouseleave=()=>{
      btn.dataset.hoverOpen="0";
      if(window.matchMedia("(hover:hover)").matches) closePops();
    };
  });
}
function hideTip(wrap){
  const tip=wrap.querySelector(".charttip"); if(tip) tip.classList.remove("show");
  const cross=wrap.querySelector(".cross"); if(cross) cross.innerHTML="";
}
function showTip(svg, ev){
  const key=svg.dataset.key, st=charts[key]; if(!st) return;
  const wrap=svg.closest(".chartwrap");
  const rect=svg.getBoundingClientRect();
  const clientX=(ev.touches&&ev.touches[0])?ev.touches[0].clientX:ev.clientX;
  const x=(clientX-rect.left)/rect.width*st.w;
  let best=st.pts[0], bd=1e9;
  st.pts.forEach(p=>{const d=Math.abs(p.x-x); if(d<bd){bd=d; best=p;}});
  const cross=svg.querySelector(".cross");
  const col=st.overall?overallColor(best.level):"#60a5fa";
  cross.innerHTML=`<line x1="${best.x.toFixed(1)}" y1="${st.pt}" x2="${best.x.toFixed(1)}" y2="${st.h-st.pb}" stroke="#93c5fd" stroke-dasharray="4 3" stroke-width="1"/>
    <circle cx="${best.x.toFixed(1)}" cy="${best.y.toFixed(1)}" r="5" fill="${col}" stroke="#dbeafe" stroke-width="2"/>`;
  const tip=wrap.querySelector(".charttip");
  const when=tooltipTime(best.s, best.i, st.meta);
  if(st.overall){
    const label=best.level==="warn"?t("warn"):(best.level==="info"?t("info"):t("ok"));
    const cause=best.causes&&best.causes.length?(" · "+best.causes.join(", ")):"";
    tip.innerHTML=`<b>${when}</b>${label}${cause}`;
  }else{
    const level=levelForValue(st.m, best.raw);
    const label=level==="warn"?t("warn"):(level==="info"?t("info"):t("ok"));
    tip.innerHTML=`<b>${when}</b>${fmt(best.v, st.m.d)} ${unitOf(st.m)} · ${label}<br>${thSummary(st.m)}`;
  }
  tip.classList.add("show");
  const px=(best.x/st.w)*rect.width, py=(best.y/st.h)*rect.height;
  let left=px+12, top=Math.max(8, py-18);
  tip.style.left=left+"px"; tip.style.top=top+"px";
  const tw=tip.offsetWidth, th=tip.offsetHeight;
  if(left+tw>rect.width-4) left=Math.max(4, px-tw-12);
  if(top+th>rect.height-4) top=Math.max(4, rect.height-th-4);
  tip.style.left=left+"px"; tip.style.top=top+"px";
}
function bindCharts(){
  document.querySelectorAll("svg.chart").forEach(svg=>{
    const wrap=svg.closest(".chartwrap");
    svg.onmousemove=e=>showTip(svg,e);
    svg.onmouseleave=()=>hideTip(wrap);
    svg.ontouchstart=e=>{showTip(svg,e);};
    svg.ontouchmove=e=>{showTip(svg,e);};
  });
}
function metricFlagNames(flags){
  const keys=[["temp",t("temperature")],["humidity","Humidity"],["voc","VOC"],["nox","NOx"],["pm1","PM1.0"],["pm25","PM2.5"],["pm4","PM4.0"],["pm10","PM10"]];
  if(!flags) return "";
  return keys.filter(k=>flags[k[0]]).map(k=>k[1]).join(", ");
}
function renderAqChrome(){
  const box=$("aqStatus");
  if(box){
    let cls="aqstatus ok", text=t("aqOk");
    if(!status.valid){ cls="aqstatus"; text=t("aqWait"); }
    else if(status.overall_status==="warn" || (status.alerts&&status.alerts.any)){
      cls="aqstatus warn";
      text=t("aqWarn").replace("{m}", metricFlagNames(status.alerts)||"—");
    }else if(status.overall_status==="info" || (status.info_alerts&&status.info_alerts.any)){
      cls="aqstatus info";
      text=t("aqInfo").replace("{m}", metricFlagNames(status.info_alerts)||"—");
    }
    if(box.className!==cls) box.className=cls;
    setTxt("aqStatusText", text);
    overallChart();
  }
  document.querySelectorAll("#zoomSeg button").forEach(btn=>{
    btn.classList.toggle("act", Number(btn.dataset.h)===chartZoomH);
  });
  const dew=status.dew_point;
  const dewShown=(dew===null||dew===undefined||Number.isNaN(Number(dew)))?"--":fmt(isF()?cToF(dew):dew,1);
  const dewUnit=isF()?"°F":"°C";
  const ah=status.abs_humidity;
  const ahShown=(ah===null||ah===undefined||Number.isNaN(Number(ah)))?"--":fmt(ah,1);
  const derived=$("derived");
  if(derived){
    derived.innerHTML=`<div class="card"><div class="aqhead"><div class="mhead"><h2 class="aqtitle">${t("dewPoint")}</h2>
      <button type="button" class="infobtn" aria-label="${t("metricInfo")}" aria-expanded="false">i</button>
      <div class="mpop" role="note">${t("infoDew")}</div></div></div>
      <div class="val">${dewShown} <small>${dewUnit}</small></div></div>
      <div class="card"><div class="aqhead"><div class="mhead"><h2 class="aqtitle">${t("absHum")}</h2>
      <button type="button" class="infobtn" aria-label="${t("metricInfo")}" aria-expanded="false">i</button>
      <div class="mpop" role="note">${t("infoAbs")}</div></div></div>
      <div class="val">${ahShown} <small>g/m³</small></div></div>`;
  }
}
function setChartZoom(h){
  h=Number(h);
  if(h!==1&&h!==6&&h!==24) h=24;
  chartZoomH=h;
  try{localStorage.setItem(ZOOM_KEY, String(h));}catch(e){}
  renderCards();
}
function renderCards(){
  closePops();
  renderAqChrome();
  $("cards").innerHTML=METRICS.map(m=>{
    const v=status[m.k];
    const shown=dispVal(m,v);
    const level=levelFor(m,v);
    const stt=statsOf(m);
    const badge=level==="warn"?"alert":(level==="info"?"info":"ok");
    const label=level==="warn"?t("warn"):(level==="info"?t("info"):t("ok"));
    const d=m.k==="temperature"?1:m.d;
    return `<div class="card"><div class="aqhead"><div class="mhead"><h2 class="aqtitle">${metricLabel(m)}</h2>
      <button type="button" class="infobtn" aria-label="${t("metricInfo")}" aria-expanded="false">i</button>
      <div class="mpop" role="note">${metricInfo(m)}</div></div>
      <span class="badge ${badge}">${label}</span></div>
      <div class="val">${fmt(shown,m.d)} <small>${unitOf(m)}</small></div>
      <div class="scale">${m.scale?`${t("scale")} ${m.scale}`:"&nbsp;"}</div>
      <div class="chartwrap">${chart(m.k,m)}<div class="charttip"></div></div>
      <div class="statline">${t("min")} ${fmt(stt.min,d)} · ${t("max")} ${fmt(stt.max,d)} · ${t("avg")} ${fmt(stt.avg,d)} ${unitOf(m)}</div></div>`;
  }).join("");
  bindMetricInfo();
  bindCharts();
}
function thDisplay(k,v){
  if(v==null) return "";
  if(isF() && TEMP_TH.includes(k)) return cToF(v).toFixed(1);
  return String(v);
}
function thInput(id, step, aria, unit){
  return `<span class="thval"><input id="${id}" type="number" step="${step}" aria-label="${aria}"><span class="thunit">${unit}</span></span>`;
}
function renderThresholdCards(){
  const hyst=`<div class="card thcard">
    <div class="thhead"><div class="mhead"><h2>${t("hysteresis")}</h2>
      <button type="button" class="infobtn" id="hystInfoBtn" aria-label="${t("hystAria")}" aria-expanded="false">i</button>
      <div class="mpop" id="hystInfo" role="note">${t("hystInfo")}</div></div></div>
    <span class="thval"><input id="hysteresis_pct" type="number" step="0.1" min="0" max="20"><span class="thunit">%</span></span>
  </div>`;
  $("thCards").innerHTML=METRICS.map(m=>{
    const step=(m.k==="temperature"||m.d)? "0.1":"1";
    const dual=!!m.ilo;
    const unit=unitOf(m);
    const name=metricLabel(m);
    const head=dual
      ? `<span></span><span class="thcol">${t("min")}</span><span class="thcol">${t("max")}</span>`
      : "";
    const info=dual
      ? `<span class="thlvl th-info">${t("info")}</span>${thInput(m.ilo, step, name+" Info min", unit)}${thInput(m.ihi, step, name+" Info max", unit)}`
      : `<span class="thlvl th-info">${t("info")}</span>${thInput(m.ihi, step, name+" Info max", unit)}`;
    const warn=dual
      ? `<span class="thlvl th-warn">${t("warn")}</span>${thInput(m.lo, step, name+" Warn min", unit)}${thInput(m.hi, step, name+" Warn max", unit)}`
      : `<span class="thlvl th-warn">${t("warn")}</span>${thInput(m.hi, step, name+" Warn max", unit)}`;
    const badge=m.scale?`<span class="unitbadge">${m.scale}</span>`:"";
    return `<div class="card thcard">
      <div class="thhead"><h2>${name}</h2>${badge}</div>
      <p class="optpill">${t("optimal")}: ${optOf(m)}</p>
      <div class="thmx ${dual?"mm":"mx"}">${head}${info}${warn}</div>
    </div>`;
  }).join("")+hyst;
  bindMetricInfo();
}
function setVal(id,val){const el=$(id); if(!el||document.activeElement===el) return; val=val==null?"":String(val); if(el.value!==val) el.value=val;}
function fillThresholds(){
  TH_IDS.forEach(k=>{if(settings[k]!=null) setVal(k, thDisplay(k, settings[k]));});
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
  setVal("ui_lang", settings.ui_lang==="de"?"de":"en");
  setVal("temp_unit", settings.temp_unit==="F"?"F":"C");
  setVal("device_name", settings.device_name||"AirQuality Station");
  setVal("web_url", settings.web_url||"");
  setVal("ipv6_mode", settings.ipv6_mode||"auto");
  setVal("ipv6_addr", settings.ipv6_addr||"");
  setVal("ipv6_prefix", settings.ipv6_prefix||64);
  setVal("ipv6_gw", settings.ipv6_gw||"");
  setVal("ipv6_dns", settings.ipv6_dns||"");
  setTxt("dispIntervalVal", String(settings.display_interval_s||status.display_interval_s||60)+" s");
  fillAuthStatus();
  applyDeviceName();
  setTxt("netMdns", mdnsHost(settings.device_name||status.device_name)+".local");
  toggleStatic();
  toggleIpv6();
}
function toggleIpv6(){
  const box=$("ipv6Box");
  if(box) box.style.display=($("ipv6_mode")&&$("ipv6_mode").value==="static")?"block":"none";
}
function ipv6ListText(){
  const list=status.ipv6;
  if(!Array.isArray(list) || !list.length) return "--";
  return list.map(x=>x.addr+(x.type?(" ("+x.type+")"):"")).join("\n");
}
function renderNetLive(){
  setTxt("netIp", status.ip||"--");
  setTxt("netMac", status.mac||"--");
  setTxt("netRssi", (status.rssi??"--")+" dBm");
  const el=$("netIpv6");
  if(el) el.textContent=ipv6ListText();
  const ver=String(status.firmware||"").replace(/^v/,"");
  setTxt("otaVer", t("currentVer")+": v"+(ver||"--"));
  const ota=status.ota||{};
  let checked=t("neverChecked");
  if(ota.last_check_unix){
    checked=formatAbs(ota.last_check_unix);
  }else if(ota.last_check){
    checked=ota.last_check;
  }
  setTxt("otaLastCheck", t("lastChecked")+": "+checked);
  fmtSys();
}
function fillAuthStatus(){
  const on=!!settings.web_password_set;
  const pill=$("authStatus");
  if(pill){
    setTxt("authStatus", on?t("authActive"):t("authOff"));
    const cls="pill"+(on?" on":"");
    if(pill.className!==cls) pill.className=cls;
  }
  const wrap=$("webClearWrap");
  if(wrap) wrap.style.display=on?"flex":"none";
  if(!on && $("web_clear")) $("web_clear").checked=false;
}
function toggleStatic(){$("staticBox").style.display=$("use_dhcp").value==="1"?"none":"block"}
async function loadStatus(){
  const startedOnEdit=pauseBackgroundPoll();
  status=await fetch("/api/status").then(r=>r.json());
  if(status.ui_lang && !settings.ui_lang) settings.ui_lang=status.ui_lang;
  if(status.temp_unit && !settings.temp_unit) settings.temp_unit=status.temp_unit;
  if(status.device_name && !settings.device_name) settings.device_name=status.device_name;
  applyDeviceName();
  const wifiEl=$("wifiPill");
  let wifiTitle=t("wifiOff"), wifiCls="wifiicon off";
  if(status.wifi){
    const rssi=(status.rssi??"--")+" dBm";
    const ssid=String(status.ssid||"").trim();
    wifiTitle=ssid?(ssid+" ("+rssi+")"):(t("wifiOn")+" ("+rssi+")");
    wifiCls="wifiicon on";
  }else if(status.ap){
    wifiTitle=t("apMode");
    wifiCls="wifiicon warn";
  }
  if(wifiEl){
    if(wifiEl.className!==wifiCls) wifiEl.className=wifiCls;
    if(wifiEl.getAttribute("title")!==wifiTitle) wifiEl.setAttribute("title", wifiTitle);
    wifiEl.setAttribute("aria-label", wifiTitle);
  }
  const mqttErr=!!status.mqtt_enabled && !status.mqtt;
  const mqttEl=$("mqttPill");
  if(mqttEl){
    setDisp(mqttEl, mqttErr?"inline-flex":"none");
    if(mqttErr){
      setTxt("mqttPill", t("mqttErr"));
      if(mqttEl.className!=="pill off") mqttEl.className="pill off";
    }
  }
  const whErr=!!status.webhook_error;
  const whEl=$("whPill");
  if(whEl){
    setDisp(whEl, whErr?"inline-flex":"none");
    if(whErr){
      setTxt("whPill", t("whErr"));
      if(whEl.className!=="pill off") whEl.className="pill off";
    }
  }
  const onEdit=pauseBackgroundPoll();
  if(!onEdit || startedOnEdit){
    renderNetLive();
    renderGithubOta(status.ota||{});
  }
  if(status.ap && !apTabApplied){showTab("set"); apTabApplied=true;}
  if($("aq").classList.contains("act")) renderCards();
}
function setOtaMsg(text, isErr){
  const el=$("ghOtaMsg");
  if(!el) return;
  el.textContent=text||"";
  el.classList.toggle("otaerr", !!isErr);
}
async function readJsonSafe(r){
  try{ return await r.json(); }catch(e){ return {}; }
}
function otaErrorText(data){
  if(!data) return "";
  return data.error || data.message || "";
}
function renderGithubOta(ota){
  const latest=String(ota.latest_version||"").replace(/^v/,"");
  const box=$("ghUpdateBox");
  if(ota.updating){
    setOtaMsg(t("otaProg")+(ota.progress||0)+t("otaProg2"), false);
    const w=(ota.progress||0)+"%";
    if($("ghOtaBar").style.width!==w) $("ghOtaBar").style.width=w;
    setDisp(box,"block");
    if(latest) setTxt("otaLatest", t("updateAvail")+": v"+latest);
    return;
  }
  if(ota.checking){setOtaMsg(t("checking"), false); return;}
  if(ota.error){setOtaMsg(ota.error, true); setDisp(box,"none"); return;}
  if(ota.update_available){
    setOtaMsg(t("updateAvail"), false);
    setTxt("otaLatest", t("updateAvail")+": v"+(latest||"--"));
    setDisp(box,"block");
    if($("ghOtaBar").style.width!=="0px" && $("ghOtaBar").style.width!=="0") $("ghOtaBar").style.width="0";
    return;
  }
  setDisp(box,"none");
  if($("ghOtaBar").style.width!=="0px" && $("ghOtaBar").style.width!=="0") $("ghOtaBar").style.width="0";
  if(ota.latest_version) setOtaMsg(t("upToDate"), false);
}
async function pollOtaUntilIdle(){
  for(let i=0;i<40;i++){
    await new Promise(res=>setTimeout(res,500));
    await loadStatus();
    if(!(status.ota&&status.ota.checking)) break;
  }
}
async function checkGithubOta(){
  if(otaCheckBusy) return;
  if(status.ota && status.ota.updating) return;
  otaCheckBusy=true;
  try{
    if(status.ota && status.ota.checking){
      setOtaMsg(t("checking"), false);
      await pollOtaUntilIdle();
      if(status.ota && status.ota.error) setOtaMsg(status.ota.error, true);
      return;
    }
    setOtaMsg(t("checking"), false);
    const r=await fetch("/api/ota/check",{method:"POST"});
    const data=await readJsonSafe(r);
    if(!r.ok){ setOtaMsg(otaErrorText(data)||t("checkFailed"), true); return; }
    await pollOtaUntilIdle();
    if(status.ota && status.ota.error) setOtaMsg(status.ota.error, true);
  }catch(e){
    setOtaMsg(t("checkFailed"), true);
  }finally{
    otaCheckBusy=false;
  }
}
async function installGithubOta(){
  setOtaMsg(t("otaStart"), false);
  const r=await fetch("/api/ota/install",{method:"POST"});
  const data=await readJsonSafe(r);
  if(!r.ok){
    setOtaMsg(otaErrorText(data)||(status.ota&&status.ota.error)||t("otaFail"), true);
    return;
  }
  setOtaMsg(t("otaRun"), false);
  for(let i=0;i<240;i++){
    await new Promise(res=>setTimeout(res,500));
    await loadStatus();
    if(status.ota && status.ota.error){ setOtaMsg(status.ota.error, true); return; }
    if(status.ota && status.ota.updating){
      setOtaMsg(t("otaProg")+(status.ota.progress||0)+t("otaProg2"), false);
      continue;
    }
    break;
  }
}
async function loadSettings(){
  settings=await fetch("/api/settings").then(r=>r.json());
  applyI18n();
  fillSettings();
  renderThresholdCards();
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
  if(msgId) $(msgId).textContent=r.ok?t("saved"):t("saveFailed");
  if(r.ok) await loadSettings();
  return r.ok;
}
function saveThresholds(ev){
  ev.preventDefault();
  const body={};
  TH_IDS.forEach(k=>{
    let v=+($(k).value)||0;
    if(isF() && TEMP_TH.includes(k)) v=fToC(v);
    body[k]=v;
  });
  postSettings(body,"thMsg");
}
function resetThresholdDefaults(){
  TH_IDS.forEach(k=>{ if($(k)) $(k).value=thDisplay(k, TH_DEFAULTS[k]); });
  $("thMsg").textContent=t("defaultsLoaded");
}
async function saveLangUnits(ev){
  ev.preventDefault();
  const body={ui_lang:$("ui_lang").value, temp_unit:$("temp_unit").value, device_name:$("device_name").value};
  const ok=await postSettings(body,"langMsg");
  if(ok){
    applyI18n();
    renderThresholdCards();
    fillThresholds();
    if($("aq").classList.contains("act")) renderCards();
    await fetch("/api/refresh",{method:"POST"});
  }
}
function validWebUrl(v){
  v=String(v||"").trim();
  if(!v) return true;
  return /^https?:\/\/[^\s\/$.?#].[^\s]*$/i.test(v);
}
function validIpv6(v){
  v=String(v||"").trim().replace(/^\[/,"").replace(/\]$/,"");
  if(!v) return false;
  return /^[0-9a-fA-F:]+$/.test(v) && v.includes(":");
}
function saveNet(ev){
  ev.preventDefault();
  const web_url=($("web_url").value||"").trim();
  if(!validWebUrl(web_url)){ $("netMsg").textContent=t("invalidUrl"); return; }
  const ipv6_mode=$("ipv6_mode").value||"auto";
  const body={
    use_dhcp:$("use_dhcp").value==="1",static_ip:$("static_ip").value,gateway:$("gateway").value,subnet:$("subnet").value,dns:$("dns").value,
    web_url, ipv6_mode, ipv6_addr:($("ipv6_addr").value||"").trim(), ipv6_prefix:+$("ipv6_prefix").value||64,
    ipv6_gw:($("ipv6_gw").value||"").trim(), ipv6_dns:($("ipv6_dns").value||"").trim()
  };
  if(ipv6_mode==="static"){
    if(!validIpv6(body.ipv6_addr) || body.ipv6_prefix<1 || body.ipv6_prefix>128){ $("netMsg").textContent=t("invalidIpv6"); return; }
    if(body.ipv6_gw && !validIpv6(body.ipv6_gw)){ $("netMsg").textContent=t("invalidIpv6"); return; }
    if(body.ipv6_dns && !validIpv6(body.ipv6_dns)){ $("netMsg").textContent=t("invalidIpv6"); return; }
  }
  postSettings(body,"netMsg");
}
function saveAuth(ev){ev.preventDefault();
  const body={web_user:$("web_user").value};
  if($("web_clear") && $("web_clear").checked) body.web_password_clear=true;
  else if($("web_password").value) body.web_password=$("web_password").value;
  postSettings(body,"authMsg");
}
function openFactoryReset(){ $("resetModal").classList.add("show"); }
function closeFactoryReset(){ $("resetModal").classList.remove("show"); }
async function confirmFactoryReset(){
  closeFactoryReset();
  $("resetMsg").textContent=t("resetting");
  try{
    const r=await fetch("/api/factory-reset",{method:"POST"});
    if(!r.ok){ $("resetMsg").textContent=t("resetFail"); return; }
    $("resetMsg").textContent=t("resetting");
  }catch(e){ $("resetMsg").textContent=t("resetting"); }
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
  $("dispMsg").textContent=r.ok?t("fanOk"):t("fanFail");
}
function exportCsv(){location.href="/api/history.csv"}
function exportConfig(){location.href="/api/config/export"}
async function importConfig(){
  const f=$("cfgFile").files[0];
  if(!f){$("cfgMsg").textContent=t("needJson"); return;}
  const text=await f.text();
  const r=await fetch("/api/config/import",{method:"POST",headers:{"Content-Type":"application/json"},body:text});
  $("cfgMsg").textContent=r.ok?t("imported"):t("importFail");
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
  let html=(nets||[]).map(n=>`<option value="${String(n.ssid).replace(/"/g,"&quot;")}">${n.ssid}&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;${rssiBars(n.rssi)} ${n.rssi} dBm ${n.secure?"🔒":""}</option>`).join("");
  html+=`<option value="__manual__">${t("manualSsidOpt")}</option>`;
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
  $("ssidSel").innerHTML=`<option>${t("scanning")}</option>`;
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
  }catch(e){$("ssidSel").innerHTML=`<option value="__manual__">${t("manualSsidOpt")}</option>`;}
}
function setBanner(cls,text){
  const b=$("wifiBanner"); b.className="banner show "+cls; b.innerHTML=text;
}
async function pollWifi(){
  for(let i=0;i<20;i++){
    await new Promise(r=>setTimeout(r,1000));
    const s=await fetch("/api/wifi/status").then(r=>r.json());
    if(s.state==="connecting"){setBanner("wait", t("connecting")); continue;}
    if(s.state==="connected"){
      const host=mdnsHost(settings.device_name||status.device_name);
      setBanner("ok",`${t("connected")}${s.ip}<br>${t("openUi")}<a href="http://${host}.local/" style="color:#dcfce7">http://${host}.local/</a>`);
      return;
    }
    if(s.state==="failed"){setBanner("bad", t("wifiFail")+(s.reason||"unknown error")+t("retryAp")); return;}
  }
  setBanner("bad", t("wifiTimeout"));
}
async function saveWifi(ev){
  ev.preventDefault();
  const body={wifi_ssid:$("wifi_ssid").value};
  if($("wifi_password").value) body.wifi_password=$("wifi_password").value;
  setBanner("wait", t("savingWifi"));
  const r=await fetch("/api/settings",{method:"POST",headers:{"Content-Type":"application/json"},body:JSON.stringify(body)});
  if(!r.ok){setBanner("bad", t("saveFailed")); return;}
  pollWifi();
}
async function refreshEpd(){await fetch("/api/refresh",{method:"POST"});}
const drop=$("drop"), fw=$("fw");
drop.ondragover=e=>{e.preventDefault();drop.classList.add("hl")};
drop.ondragleave=()=>drop.classList.remove("hl");
drop.ondrop=e=>{e.preventDefault();drop.classList.remove("hl"); if(e.dataTransfer.files[0]){otaFile=e.dataTransfer.files[0]; $("otaMsg").textContent=otaFile.name;}};
fw.onchange=()=>{if(fw.files[0]){otaFile=fw.files[0]; $("otaMsg").textContent=otaFile.name;}};
function uploadFw(){
  const f=otaFile||fw.files[0]; if(!f){$("otaMsg").textContent=t("needFw"); return;}
  const xhr=new XMLHttpRequest();
  xhr.open("POST","/update");
  xhr.upload.onprogress=e=>{if(e.lengthComputable){$("otaBar").style.width=(e.loaded/e.total*100)+"%"; $("otaMsg").textContent=t("uploading")+Math.round(e.loaded/e.total*100)+"%";}};
  xhr.onload=()=>{$("otaMsg").textContent=xhr.responseText||("HTTP "+xhr.status)};
  xhr.onerror=()=>{$("otaMsg").textContent=t("uploadFail")};
  const fd=new FormData(); fd.append("firmware", f); xhr.send(fd);
}
document.addEventListener("click", e=>{ if(!e.target.closest(".mhead")) closePops(); });
document.querySelectorAll("#zoomSeg button").forEach(btn=>{ btn.onclick=()=>setChartZoom(btn.dataset.h); });
renderThresholdCards();
applyI18n();
loadStatus(); loadSettings(); loadHistory();
startTouchPoll();
setInterval(()=>{ if(!pauseBackgroundPoll()) loadStatus(); }, 5000);
setInterval(()=>{ if(!pauseBackgroundPoll()) loadHistory(); }, 60000);
setInterval(()=>{ if(Date.now()>=touchGreenUntil){ const btn=$("touchBtn"); if(btn && !btn.classList.contains("on")) return; pollTouch(); } }, 250);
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
<p>Firmware v2.5.0</p>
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
function fill(nets){const cur=$("ssid").value;let h=(nets||[]).map(n=>`<option value="${String(n.ssid).replace(/"/g,"&quot;")}">${n.ssid}&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;${bars(n.rssi)} ${n.rssi} dBm ${n.secure?"🔒":""}</option>`).join("");h+=`<option value="__manual__">Manual SSID...</option>`;$("sel").innerHTML=h;if(cur&&[...$("sel").options].some(o=>o.value===cur))$("sel").value=cur;else if(!cur&&$("sel").options.length){$("sel").selectedIndex=0;pick()}}
async function pollScan(){for(let i=0;i<40;i++){await new Promise(r=>setTimeout(r,400));const s=await fetch("/api/wifi/scan?status=1").then(r=>r.json());if(!s.scanning)return s.networks||[]}return[]}
async function scan(re){$("sel").innerHTML="<option>Scanning…</option>";try{if(re){await fetch("/api/wifi/scan?rescan=1");fill(await pollScan());return}const n=await fetch("/api/wifi/scan").then(r=>r.json());fill(Array.isArray(n)?n:(n.networks||[]))}catch(e){$("sel").innerHTML=`<option value="__manual__">Manual SSID...</option>`;$("m").style.display="block"}}
function ban(c,t){const b=$("b");b.className="s "+c;b.innerHTML=t}
async function poll(){for(let i=0;i<20;i++){await new Promise(r=>setTimeout(r,1000));const s=await fetch("/api/wifi/status").then(r=>r.json());if(s.state==="connecting"){ban("wait","Connecting to Wi-Fi…");continue}if(s.state==="connected"){const ip=s.ip||"";ban("ok",`Connected. LAN IP ${ip}<br>Open <a href="http://${ip}/" style="color:#dcfce7">http://${ip}/</a><br><a href="http://airquality-station.local/" style="color:#dcfce7">http://airquality-station.local/</a>`);return}if(s.state==="failed"){ban("bad","Wi-Fi failed: "+(s.reason||"unknown error"));return}}ban("bad","Wi-Fi failed: Connection timeout")}
async function save(ev){ev.preventDefault();const ssid=$("ssid").value.trim();if(!ssid){ban("bad","Enter an SSID first.");return}ban("wait","Saving and connecting…");const body={wifi_ssid:ssid};if($("pw").value) body.wifi_password=$("pw").value;const r=await fetch("/api/settings",{method:"POST",headers:{"Content-Type":"application/json"},body:JSON.stringify(body)});if(!r.ok){ban("bad","Save failed");return}poll()}
scan(0);
</script></body></html>
)HTML";
