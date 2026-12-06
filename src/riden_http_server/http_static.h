// SPDX-FileCopyrightText: 2024 Peder Toftegaard Olsen
//
// SPDX-License-Identifier: MIT

#pragma once

#include <pgmspace.h>

static const char HTML_HEADER[] PROGMEM = R"==(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Riden Multi-Purpose WiFi Dongle</title>
<script>
(function(){var t;try{t=localStorage.getItem('rd_theme');}catch(e){}
if(!t)t=matchMedia('(prefers-color-scheme:dark)').matches?'dark':'light';
document.documentElement.dataset.theme=t;})();
</script>
<style>
:root{
  --bg:#0d1117;--panel:#161b22;--surface:#21262d;--border:#30363d;
  --fg:#f0f6fc;--muted:#8b949e;--accent:#3b82f6;--on-accent:#fff;
  --ok:#22c55e;--warn:#f59e0b;--danger:#ef4444;
  --volt:#facc15;--curr:#22d3ee;--pow:#d946ef;--plot:#07090d;--grid:#262c36;
  color-scheme:dark;
}
[data-theme='light']{
  --bg:#eef1f5;--panel:#ffffff;--surface:#f4f6f9;--border:#d2d9e3;
  --fg:#101828;--muted:#525f73;--accent:#1f5fd0;--on-accent:#fff;
  --ok:#10703a;--warn:#b45309;--danger:#c11f2c;
  --volt:#8a6500;--curr:#006d86;--pow:#9d17aa;--plot:#ffffff;--grid:#e2e8f0;
  color-scheme:light;
}
*{box-sizing:border-box}
body{
  margin:0;background:var(--bg);color:var(--fg);
  font:14px/1.5 system-ui,-apple-system,Segoe UI,Roboto,sans-serif;
}
a{color:var(--accent);text-decoration:none}
a:hover{text-decoration:underline}
.topbar{
  position:sticky;top:0;z-index:10;
  display:flex;flex-wrap:wrap;align-items:center;gap:8px 14px;
  padding:10px 18px;background:var(--panel);border-bottom:1px solid var(--border);
}
.brand{font-weight:700;font-size:15px;display:flex;align-items:center;gap:7px;color:var(--fg);margin-right:4px}
.brand svg{color:var(--accent)}
.nav{display:flex;flex-wrap:wrap;gap:4px;background:var(--bg);padding:3px;border-radius:8px;border:1px solid var(--border)}
.nav a{
  padding:5px 12px;border-radius:6px;font-size:13px;font-weight:500;
  color:var(--muted);text-decoration:none;transition:background .15s,color .15s;
}
.nav a:hover{color:var(--fg);background:var(--surface)}
.nav a.active{background:var(--accent);color:var(--on-accent)}
.topbar-right{margin-left:auto;display:flex;align-items:center;gap:8px}
.theme-btn{
  background:var(--surface);color:var(--fg);border:1px solid var(--border);
  border-radius:6px;padding:5px 10px;font-size:12px;font-weight:600;cursor:pointer;
}
.theme-btn:hover{border-color:var(--muted)}
.wrap{max-width:980px;margin:18px auto 32px;padding:0 16px}
.box{
  background:var(--panel);border:1px solid var(--border);border-radius:10px;
  padding:16px 18px;margin-bottom:16px;
}
.box h2{
  margin:0 0 12px;font-size:15px;font-weight:600;
  display:flex;align-items:center;justify-content:space-between;gap:8px;
}
.box.danger{border-color:color-mix(in srgb,var(--danger) 55%,var(--border));background:color-mix(in srgb,var(--danger) 8%,var(--panel))}
.box.danger h2{color:var(--danger)}
.box.danger a{
  display:inline-block;margin:4px 8px 4px 0;padding:7px 14px;border-radius:6px;
  background:var(--danger);color:#fff;font-size:13px;font-weight:600;text-decoration:none;
}
.box.danger a:hover{filter:brightness(1.1)}
table.info,table.clients{width:100%;border-collapse:collapse;font-size:13px}
table.info tr,table.clients tr{border-bottom:1px solid color-mix(in srgb,var(--border) 65%,transparent)}
table.info tr:last-child,table.clients tr:last-child{border-bottom:none}
table.info th{
  text-align:left;color:var(--muted);font-weight:500;padding:7px 12px 7px 0;width:42%;
}
table.info td{
  text-align:left;padding:7px 0;font-family:ui-monospace,SFMono-Regular,Consolas,monospace;
  word-break:break-word;
}
table.clients th{text-align:left;color:var(--muted);font-weight:600;padding:7px 8px 7px 0}
table.clients td{padding:7px 8px 7px 0;font-family:ui-monospace,SFMono-Regular,Consolas,monospace}
table.clients form{display:inline}
select,input[type="number"],input[type="text"],input[type="file"]{
  background:var(--bg);color:var(--fg);border:1px solid var(--border);
  border-radius:6px;padding:6px 10px;font-size:13px;
  font-family:ui-monospace,SFMono-Regular,Consolas,monospace;max-width:100%;
}
select:focus,input:focus{outline:none;border-color:var(--accent)}
input[type="submit"],button,.btn{
  background:var(--surface);color:var(--fg);border:1px solid var(--border);
  border-radius:6px;padding:6px 14px;font-size:13px;font-weight:600;cursor:pointer;
  transition:border-color .15s,background .15s,filter .15s;
}
input[type="submit"]:hover,button:hover,.btn:hover{border-color:var(--muted)}
input[type="submit"],.btn-primary{background:var(--accent);border-color:var(--accent);color:var(--on-accent)}
input[type="submit"]:hover,.btn-primary:hover{filter:brightness(1.1)}
/* Control page */
.ctrl-grid{display:grid;gap:14px;grid-template-columns:1fr}
@media(min-width:740px){.ctrl-grid{grid-template-columns:1fr 300px}}
.digits{display:grid;gap:10px;grid-template-columns:repeat(auto-fit,minmax(160px,1fr))}
.digit{
  background:var(--bg);border:1px solid var(--border);border-radius:8px;padding:12px 14px;
}
.digit-lbl{font-size:11px;font-weight:600;letter-spacing:.06em;color:var(--muted);display:flex;justify-content:space-between}
.digit-val{
  margin-top:4px;font:700 32px/1.1 ui-monospace,SFMono-Regular,Consolas,monospace;
  font-variant-numeric:tabular-nums;text-align:right;color:var(--muted);
}
.digit-val small{font-size:16px;font-weight:600;color:var(--muted);margin-left:3px}
.on .digit-val.v{color:var(--volt)}
.on .digit-val.i{color:var(--curr)}
.on .digit-val.p{color:var(--pow)}
.badges{display:flex;flex-wrap:wrap;gap:6px;align-items:center}
.badge{
  font:700 11px/1 ui-monospace,SFMono-Regular,Consolas,monospace;
  padding:4px 8px;border-radius:5px;border:1px solid var(--border);
  background:var(--surface);color:var(--muted);
}
.badge.ok{border-color:color-mix(in srgb,var(--ok) 60%,transparent);background:color-mix(in srgb,var(--ok) 15%,transparent);color:var(--ok)}
.badge.warn{border-color:color-mix(in srgb,var(--warn) 60%,transparent);background:color-mix(in srgb,var(--warn) 15%,transparent);color:var(--warn)}
.badge.danger{border-color:color-mix(in srgb,var(--danger) 65%,transparent);background:color-mix(in srgb,var(--danger) 18%,transparent);color:var(--danger)}
.badge.accent{border-color:color-mix(in srgb,var(--accent) 60%,transparent);background:color-mix(in srgb,var(--accent) 16%,transparent);color:var(--accent)}
.badge.btn-pill{cursor:pointer;opacity:.55}
.badge.btn-pill.active{opacity:1;border-color:var(--accent);background:var(--accent);color:var(--on-accent)}
.meta-strip{
  display:flex;flex-wrap:wrap;gap:10px 18px;margin-top:12px;padding-top:10px;
  border-top:1px solid var(--border);font-size:12px;color:var(--muted);
}
.meta-strip b{font-family:ui-monospace,SFMono-Regular,Consolas,monospace;color:var(--fg);margin-left:4px}
.set-row{display:flex;align-items:center;gap:8px;margin-bottom:10px}
.set-row label{width:62px;font-size:12px;color:var(--muted);font-weight:600}
.set-row input{flex:1;min-width:0;text-align:right;font-size:15px;font-weight:700}
.rails{display:flex;flex-wrap:wrap;gap:5px;margin-bottom:12px}
.rails button{padding:3px 8px;font-size:11px;font-family:ui-monospace,SFMono-Regular,Consolas,monospace}
.out-btn{
  width:100%;padding:12px;font-size:14px;font-weight:700;letter-spacing:.04em;
  border-radius:8px;margin-bottom:14px;
}
.out-btn.is-on{background:var(--ok);border-color:var(--ok);color:#000}
.chart-bar{display:flex;flex-wrap:wrap;align-items:center;justify-content:space-between;gap:8px;margin-bottom:10px}
.seg{display:inline-flex;background:var(--bg);border:1px solid var(--border);border-radius:6px;padding:2px;gap:2px}
.seg button{border:none;background:transparent;color:var(--muted);padding:4px 9px;font-size:11px;border-radius:4px}
.seg button.active{background:var(--accent);color:var(--on-accent)}
.chart-wrap{position:relative;height:240px;background:var(--plot);border:1px solid var(--border);border-radius:8px;overflow:hidden}
canvas#chart{width:100%;height:100%;display:block}
.chart-tip{
  position:absolute;top:8px;right:10px;pointer-events:none;
  font:11px/1.4 ui-monospace,SFMono-Regular,Consolas,monospace;
  background:color-mix(in srgb,var(--panel) 88%,transparent);
  border:1px solid var(--border);border-radius:5px;padding:4px 8px;color:var(--fg);
}
</style>
</head>
<body>
<header class="topbar">
  <div class="brand">
    <svg width="17" height="17" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.4" stroke-linecap="round" stroke-linejoin="round"><path d="M13 2 3 14h9l-1 8 10-12h-9l1-8z"/></svg>
    <span>Riden Dongle</span>
  </div>
  <nav class="nav" id="main-nav">
    <a id="home" href="/">Home</a>
    <a id="control" href="/control/">Control</a>
    <a id="details" href="/psu/">Details</a>
    <a id="configure" href="/config/">Configure</a>
  </nav>
  <div class="topbar-right">
    <button type="button" class="theme-btn" id="theme-toggle" title="Toggle Dark/Light Theme">Theme</button>
  </div>
</header>
<script>
(function(){
  var p=location.pathname;
  document.querySelectorAll('#main-nav a').forEach(function(a){
    var h=a.getAttribute('href');
    if((h==='/'&&p==='/')||(h!=='/'&&p.indexOf(h)===0))a.classList.add('active');
  });
  var b=document.getElementById('theme-toggle');
  function sync(){b.textContent=document.documentElement.dataset.theme==='dark'?'Light':'Dark';}
  sync();
  b.addEventListener('click',function(){
    var n=document.documentElement.dataset.theme==='dark'?'light':'dark';
    document.documentElement.dataset.theme=n;
    try{localStorage.setItem('rd_theme',n);}catch(e){}
    sync();
    window.dispatchEvent(new Event('rd-theme'));
  });
})();
</script>
<main class="wrap">
)==";

static const char HTML_FOOTER[] PROGMEM = R"==(</main></body></html>)==";

static const char HTML_HOME_BODY[] PROGMEM = R"==(
<div id="home-root"><div class="box"><p style="color:var(--muted);margin:0">Loading device status…</p></div></div>
<script>
(async function(){
  const esc = s => String(s ?? '').replace(/[&<>"]/g, c => ({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]));
  const rows = list => list.map(([k,v]) => '<tr><th>'+esc(k)+'</th><td>'+esc(v)+'</td></tr>').join('');
  async function load(){
    try{
      const d = await (await fetch('/api/info', {cache:'no-store'})).json();
      if(!d.connected){
        document.getElementById('home-root').innerHTML =
          '<div class="box danger"><h2>Unable to communicate with power supply</h2>' +
          '<p>Make sure you have configured the power supply for TTL at the <a href="/config/">configured</a> baudrate.</p>' +
          '<p>Power-cycle the power supply if you modified its configuration.</p></div>' +
          '<div class="box"><h2>Riden Dongle</h2><table class="info"><tbody>' +
          rows([['Version',d.version],['Build Time',d.build_time||'—'],['IP',d.ip],['Hostname',d.hostname]]) +
          '</tbody></table></div>';
        return;
      }
      const netRows = [['Hostname',d.hostname],['mDNS',d.hostname+'.local'],['WiFi Network',d.ssid],['IP',d.ip],['Subnet',d.subnet],['Default Gateway',d.gateway]];
      (d.dns||[]).forEach(x => netRows.push(['DNS',x]));
      const clHtml = (d.clients && d.clients.length)
        ? d.clients.map(c => '<tr><td>'+esc(c.ip)+'</td><td>'+esc(c.protocol)+'</td><td><button type="button" data-ip="'+esc(c.ip)+'" data-proto="'+esc(c.protocol)+'">Disconnect</button></td></tr>').join('')
        : '<tr><td colspan="3" style="color:var(--muted)">No active remote clients</td></tr>';
      document.getElementById('home-root').innerHTML =
        '<div class="box"><h2>Riden Dongle</h2><table class="info"><tbody>'+rows([['Version',d.version],['Build Time',d.build_time||'—']])+'</tbody></table></div>' +
        '<div class="box"><h2><span>Power Supply</span><a href="/psu/" style="font-size:12px">Details &rarr;</a></h2><table class="info"><tbody>'+rows([['Model',d.model],['Firmware',d.firmware],['Serial Number',d.serial]])+'</tbody></table></div>' +
        '<div class="box"><h2>Network Configuration</h2><table class="info"><tbody>'+rows(netRows)+'</tbody></table></div>' +
        '<div class="box"><h2>Network Services</h2><table class="info"><tbody>'+rows([
          ['Web Server Port',d.http_port],['Modbus TCP Port',d.modbus_port],['VXI-11 Port',d.vxi_port],['SCPI RAW Port',d.scpi_port],
          ['VISA (VXI-11)',d.visa_vxi],['VISA (SCPI RAW)',d.visa_raw]
        ])+'</tbody></table></div>' +
        '<div class="box"><h2>Connected Clients</h2><table class="clients"><thead><tr><th>IP Address</th><th>Protocol</th><th></th></tr></thead><tbody>'+clHtml+'</tbody></table></div>';
      document.querySelectorAll('#home-root button[data-ip]').forEach(b => {
        b.onclick = async () => {
          await fetch('/disconnect_client/', {method:'POST', headers:{'Content-Type':'application/x-www-form-urlencoded'},
            body: 'ip='+encodeURIComponent(b.dataset.ip)+'&protocol='+encodeURIComponent(b.dataset.proto)});
          load();
        };
      });
    }catch(e){
      document.getElementById('home-root').innerHTML = '<div class="box danger"><h2>Failed to load device info</h2><p>'+esc(e)+'</p></div>';
    }
  }
  load();
})();
</script>
)==";

static const char HTML_PSU_BODY[] PROGMEM = R"==(
<div id="psu-root"><div class="box"><p style="color:var(--muted);margin:0">Reading power supply registers…</p></div></div>
<script>
(async function(){
  const esc = s => String(s ?? '').replace(/[&<>"]/g, c => ({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]));
  const rows = list => list.map(([k,v]) => '<tr><th>'+esc(k)+'</th><td>'+esc(v)+'</td></tr>').join('');
  const fv = v => v < 1 ? (v*1000).toFixed(0)+' mV' : v.toFixed(3)+' V';
  const fi = v => v < 1 ? (v*1000).toFixed(0)+' mA' : v.toFixed(3)+' A';
  const fp = v => v < 1 ? (v*1000).toFixed(0)+' mW' : v.toFixed(3)+' W';
  async function load(){
    const root = document.getElementById('psu-root');
    try{
      const r = await fetch('/api/psu', {cache:'no-store'});
      if(!r.ok) throw new Error('HTTP '+r.status);
      const d = await r.json();
      const pRows = (d.presets||[]).map((p,idx) =>
        '<tr><th colspan="2" style="color:var(--fg);padding-top:12px">Preset '+(idx+1)+' (M'+(idx+1)+')</th></tr>' +
        rows([['Voltage',fv(p.v)],['Current',fi(p.i)],['OVP',fv(p.ovp)],['OCP',fi(p.ocp)]])
      ).join('');
      root.innerHTML =
        '<div class="box"><h2><span>Power Supply Details</span><button type="button" id="psu-ref">Refresh</button></h2><table class="info"><tbody>'+rows([
          ['Output',d.out_on?'On':'Off'],
          ['Set',fv(d.set_v)+' / '+fi(d.set_c)],
          ['Out',fv(d.out_v)+' / '+fi(d.out_c)+' / '+fp(d.out_p)],
          ['Protection',d.prot],['Output Mode',d.mode],['Current Range',d.i_range],
          ['Battery Mode',d.batt_mode?'Yes':'No'],['Voltage Battery',fv(d.batt_v)],
          ['Ah',d.ah.toFixed(3)+' Ah'],['Wh',d.wh.toFixed(3)+' Wh']
        ])+'</tbody></table></div>' +
        '<div class="box"><h2>Environment</h2><table class="info"><tbody>'+rows([
          ['Voltage In',fv(d.in_v)],
          ['System Temperature',d.int_t_c.toFixed(0)+' °C / '+d.int_t_f.toFixed(0)+' °F'],
          ['Probe Temperature',d.ext_t_c < -50 ? '—' : (d.ext_t_c.toFixed(0)+' °C / '+d.ext_t_f.toFixed(0)+' °F')]
        ])+'</tbody></table></div>' +
        '<div class="box"><h2>Settings</h2><table class="info"><tbody>'+rows([
          ['Keypad Locked',d.keypad?'Yes':'No'],['Time',d.clock],
          ['Take OK',d.take_ok?'Yes':'No'],['Take Out',d.take_out?'Yes':'No'],
          ['Power on Boot',d.power_on_boot?'Yes':'No'],['Buzzer',d.buzzer?'Yes':'No'],
          ['Logo',d.logo?'Yes':'No'],['Language',d.language],['Brightness',d.brightness]
        ])+'</tbody></table></div>' +
        '<div class="box"><h2>Calibration</h2><table class="info"><tbody>'+rows([
          ['V_OUT_ZERO',d.cal[0]],['V_OUT_SCALE',d.cal[1]],['V_BACK_ZERO',d.cal[2]],['V_BACK_SCALE',d.cal[3]],
          ['I_OUT_ZERO',d.cal[4]],['I_OUT_SCALE',d.cal[5]],['I_BACK_ZERO',d.cal[6]],['I_BACK_SCALE',d.cal[7]]
        ])+'</tbody></table></div>' +
        '<div class="box"><h2>Presets</h2><table class="info"><tbody>'+pRows+'</tbody></table></div>';
      document.getElementById('psu-ref').onclick = load;
    }catch(e){
      root.innerHTML = '<div class="box danger"><h2>Unable to read power supply</h2><p>'+esc(e)+'</p></div>';
    }
  }
  load();
})();
</script>
)==";

static const char HTML_CONFIG_BODY[] PROGMEM = R"==(
<form id="cfg-form">
  <div class="box">
    <h2><span>Dongle Configuration</span><span id="cfg-msg" class="badge" style="display:none"></span></h2>
    <table class="info">
      <tbody>
        <tr><th>Time Zone</th><td><select name="timezone" id="tz-sel"></select></td></tr>
        <tr><th>UART Baudrate</th><td><select name="uart_baudrate" id="baud-sel"></select></td></tr>
        <tr><th></th><td><button type="submit" class="btn-primary">Save Configuration</button></td></tr>
      </tbody>
    </table>
  </div>
</form>
<form method="post" action="/firmware/update/" enctype="multipart/form-data">
  <div class="box">
    <h2>Firmware Update</h2>
    <table class="info">
      <tbody>
        <tr><th>Firmware .bin file</th><td><input type="file" name="firmware" accept=".bin,.gz"></td></tr>
        <tr><th></th><td><input type="submit" value="Update Firmware"></td></tr>
      </tbody>
    </table>
  </div>
</form>
<div class="box danger">
  <h2>Danger Zone</h2>
  <a href="/reboot/dongle/">Reboot Dongle</a>
  <a href="/reboot/dongle/?config_portal=true">Reboot to WiFi Setup Portal</a>
</div>
<script>
(async function(){
  const d = await (await fetch('/api/config', {cache:'no-store'})).json();
  const tzSel = document.getElementById('tz-sel');
  const frag = document.createDocumentFragment();
  for(const tz of d.timezones){
    const o = document.createElement('option');
    o.value = tz; o.textContent = tz;
    if(tz === d.timezone) o.selected = true;
    frag.appendChild(o);
  }
  tzSel.appendChild(frag);
  const bSel = document.getElementById('baud-sel');
  for(const b of d.baudrates){
    const o = document.createElement('option');
    o.value = b; o.textContent = b;
    if(b === d.uart_baudrate) o.selected = true;
    bSel.appendChild(o);
  }
  document.getElementById('cfg-form').onsubmit = async e => {
    e.preventDefault();
    const body = new URLSearchParams(new FormData(e.target)).toString();
    const msg = document.getElementById('cfg-msg');
    msg.style.display = ''; msg.textContent = 'Saving…'; msg.className = 'badge';
    const r = await fetch('/config/', {method:'POST', headers:{'Content-Type':'application/x-www-form-urlencoded'}, body});
    if(r.ok){ msg.textContent = 'Saved'; msg.className = 'badge ok'; }
    else { msg.textContent = 'Error'; msg.className = 'badge danger'; }
  };
})();
</script>
)==";

static const char HTML_REBOOTING_DONGLE_BODY[] PROGMEM =
    "<div class='box'>"
    "    <h2>Dongle is Rebooting</h2>"
    "    <div><p>Redirecting to main page in <span id='counter'>10</span> seconds.</p>"
    "    <p><a href='/'>Return to main page</a></p>"
    "    </div>"
    "</div>"
    "<script>"
    "    setInterval(function() {"
    "        var div = document.querySelector('#counter');"
    "        var count = div.textContent * 1 - 1;"
    "        div.textContent = count;"
    "        if (count <= 0) { window.location.replace('/'); }"
    "    }, 1000);"
    "</script>";

static const char HTML_REBOOTING_DONGLE_UPDATE_BODY[] PROGMEM =
    "<div class='box'>"
    "    <h2>Updated Dongle Firmware</h2>"
    "    <div><p>The dongle is now rebooting.</p>"
    "    <p>Redirecting to main page in <span id='counter'>20</span> seconds.</p>"
    "    <p><a href='/'>Return to main page</a></p>"
    "    </div>"
    "</div>"
    "<script>"
    "    setInterval(function() {"
    "        var div = document.querySelector('#counter');"
    "        var count = div.textContent * 1 - 1;"
    "        div.textContent = count;"
    "        if (count <= 0) { window.location.replace('/'); }"
    "    }, 1000);"
    "</script>";

static const char HTML_DONGLE_UPDATE_1[] PROGMEM =
    "<div class='box danger'>"
    "    <h2>Dongle Firmware Failed to Update</h2>"
    "    <div><p>The failure is: <b>";

static const char HTML_DONGLE_UPDATE_2[] PROGMEM =
    "</b>.</p></div></div>";

static const char HTML_REBOOTING_DONGLE_CONFIG_PORTAL_BODY_1[] PROGMEM =
    "<div class='box'>"
    "    <h2>Dongle is Rebooting</h2>"
    "    <div>An access point named <b>";

static const char HTML_REBOOTING_DONGLE_CONFIG_PORTAL_BODY_2[] PROGMEM =
    "</b> should show up shortly.</div>"
    "    <p>Connect to it and the config portal will show up.</p></div>";

static const char HTML_NO_CONNECTION_BODY[] PROGMEM =
    "<div class='box danger'>"
    "    <h2>Unable to communicate with power supply</h2>"
    "    <p>Make sure you have configured the power supply for TTL"
    " at the <a href='/config/'>configured</a> baudrate.</p>"
    "    <p>You must power-cycle the power supply if you modified"
    " its configuration.</p>"
    "</div>";

static const char HTML_CONTROL_BODY[] PROGMEM = R"==(
<div class="ctrl-grid">
  <div>
    <div class="box" id="out-card">
      <h2>
        <span>Output Telemetry</span>
        <span class="badges">
          <span class="badge" id="b-mode">OFF</span>
          <span class="badge danger" id="b-prot" style="display:none"></span>
          <span class="badge accent" id="b-batt" style="display:none">BATT</span>
          <span class="badge btn-pill" id="b-r0" style="display:none">6A</span>
          <span class="badge btn-pill" id="b-r1" style="display:none">12A</span>
          <span class="badge" id="b-conn">Connecting…</span>
        </span>
      </h2>
      <div class="digits">
        <div class="digit">
          <div class="digit-lbl"><span>VOLTAGE</span><span id="lbl-setv">Set —</span></div>
          <div class="digit-val v"><span id="out_v">-.--</span><small>V</small></div>
        </div>
        <div class="digit">
          <div class="digit-lbl"><span>CURRENT</span><span id="lbl-seti">Lim —</span></div>
          <div class="digit-val i"><span id="out_i">-.--</span><small>A</small></div>
        </div>
        <div class="digit">
          <div class="digit-lbl"><span>POWER</span><span id="lbl-load">Load ∞ Ω</span></div>
          <div class="digit-val p"><span id="out_p">-.--</span><small>W</small></div>
        </div>
      </div>
      <div class="meta-strip">
        <span>Ah<b id="ah">0.000</b></span>
        <span>Wh<b id="wh">0.000</b></span>
        <span>Int<b id="int_t_c">—</b></span>
        <span>Probe<b id="ext_t_c">—</b></span>
        <span>Batt<b id="batt_v">0.00 V</b></span>
      </div>
    </div>

    <div class="box">
      <div class="chart-bar">
        <div class="seg" id="win-seg">
          <button type="button" data-w="0" class="active">All</button>
          <button type="button" data-w="3600">1h</button>
          <button type="button" data-w="300">5m</button>
          <button type="button" data-w="30">30s</button>
        </div>
        <div style="display:flex;gap:6px">
          <button type="button" id="btn-pause">Pause</button>
          <button type="button" id="btn-clear">Clear</button>
          <button type="button" id="btn-csv">CSV</button>
        </div>
      </div>
      <div class="chart-wrap">
        <canvas id="chart"></canvas>
        <div class="chart-tip" id="chart-tip">Hover chart to inspect</div>
      </div>
    </div>
  </div>

  <div>
    <div class="box">
      <h2>Control</h2>
      <button type="button" class="out-btn" id="toggle">OUTPUT OFF</button>
      <div class="set-row">
        <label for="set_v">Voltage</label>
        <input type="number" id="set_v" min="0" max="60" step="0.01" placeholder="0.00">
        <button type="button" class="btn-primary" id="btn-setv">Set</button>
      </div>
      <div class="rails" id="rails">
        <button type="button" data-v="3.3">3.3V</button>
        <button type="button" data-v="5">5V</button>
        <button type="button" data-v="9">9V</button>
        <button type="button" data-v="12">12V</button>
        <button type="button" data-v="15">15V</button>
        <button type="button" data-v="24">24V</button>
      </div>
      <div class="set-row">
        <label for="set_c">Current</label>
        <input type="number" id="set_c" min="0" max="30" step="0.01" placeholder="0.00">
        <button type="button" class="btn-primary" id="btn-seti">Set</button>
      </div>
    </div>
  </div>
</div>

<script>
(function(){
  const $ = id => document.getElementById(id);
  const samples = [];
  let winSec = 0, paused = false, hoverX = null, prec = 2, initDone = false;

  async function postText(url, body) {
    const r = await fetch(url, { method: 'POST', headers: { 'Content-Type': 'text/plain' }, body: String(body) });
    if (!r.ok) throw new Error('HTTP ' + r.status);
  }

  function applyStatus(d) {
    prec = d.precision || 2;
    const step = (1 / Math.pow(10, prec)).toFixed(prec);
    $('set_v').max = d.max_v; $('set_v').step = step;
    $('set_c').max = d.max_c; $('set_c').step = step;
    if (!initDone) {
      $('set_v').value = Number(d.set_v).toFixed(prec);
      $('set_c').value = Number(d.set_c).toFixed(prec);
      initDone = true;
    }
    const pwr = d.out_v * d.out_c;
    $('out_v').textContent = Number(d.out_v).toFixed(prec);
    $('out_i').textContent = Number(d.out_c).toFixed(prec);
    $('out_p').textContent = pwr.toFixed(2);
    $('lbl-setv').textContent = 'Set ' + Number(d.set_v).toFixed(prec) + ' V';
    $('lbl-seti').textContent = 'Lim ' + Number(d.set_c).toFixed(prec) + ' A';
    $('lbl-load').textContent = (d.out_on && d.out_c > 0.002) ? ('Load ' + (d.out_v / d.out_c).toFixed(2) + ' Ω') : 'Load ∞ Ω';
    $('ah').textContent = Number(d.ah).toFixed(3) + ' Ah';
    $('wh').textContent = Number(d.wh).toFixed(3) + ' Wh';
    $('int_t_c').textContent = Number(d.int_t_c).toFixed(1) + ' °C';
    $('ext_t_c').textContent = d.ext_t_c === null ? '—' : Number(d.ext_t_c).toFixed(1) + ' °C';
    $('batt_v').textContent = Number(d.batt_v).toFixed(2) + ' V';

    $('out-card').classList.toggle('on', !!d.out_on);
    const tbtn = $('toggle');
    tbtn.classList.toggle('is-on', !!d.out_on);
    tbtn.textContent = d.out_on ? 'OUTPUT ON — CLICK TO STOP' : 'OUTPUT OFF — CLICK TO ENABLE';

    const bm = $('b-mode');
    if (!d.out_on) { bm.textContent = 'OFF'; bm.className = 'badge'; }
    else if (d.cvmode) { bm.textContent = 'CV'; bm.className = 'badge ok'; }
    else { bm.textContent = 'CC'; bm.className = 'badge warn'; }

    const bp = $('b-prot');
    if (d.prot && d.prot !== 'None') { bp.textContent = d.prot; bp.style.display = ''; }
    else { bp.style.display = 'none'; }

    $('b-batt').style.display = d.batt_mode ? '' : 'none';

    if (d.range_button && d.ranges) {
      $('b-r0').style.display = ''; $('b-r1').style.display = '';
      $('b-r0').textContent = d.ranges[0]; $('b-r1').textContent = d.ranges[1];
      $('b-r0').classList.toggle('active', d.i_range === 0);
      $('b-r1').classList.toggle('active', d.i_range === 1);
    }

    const bc = $('b-conn');
    bc.textContent = 'Live'; bc.className = 'badge ok';

    if (!paused) {
      samples.push({ t: Date.now(), v: d.out_v, i: d.out_c, p: pwr });
      if (samples.length > 7200) samples.shift();
      drawChart();
    }
  }

  async function poll() {
    try {
      const r = await fetch('/status', { cache: 'no-store' });
      if (!r.ok) throw new Error('HTTP ' + r.status);
      applyStatus(await r.json());
    } catch (e) {
      const bc = $('b-conn');
      bc.textContent = 'Offline'; bc.className = 'badge danger';
    }
    setTimeout(poll, 900);
  }

  async function setV(v) {
    const val = v !== undefined ? v : parseFloat($('set_v').value);
    if (!Number.isFinite(val)) return;
    $('set_v').value = val.toFixed(prec);
    await postText('/set_v', val.toFixed(prec));
  }
  async function setI() {
    const val = parseFloat($('set_c').value);
    if (!Number.isFinite(val)) return;
    await postText('/set_i', val.toFixed(prec));
  }

  $('btn-setv').onclick = () => setV();
  $('btn-seti').onclick = () => setI();
  $('set_v').onkeydown = e => { if (e.key === 'Enter') setV(); };
  $('set_c').onkeydown = e => { if (e.key === 'Enter') setI(); };
  $('rails').onclick = e => { if (e.target.dataset.v) setV(parseFloat(e.target.dataset.v)); };
  $('toggle').onclick = async () => {
    const r = await fetch('/toggle_out', { cache: 'no-store' });
    if (r.ok) applyStatus(await r.json());
  };
  $('b-r0').onclick = () => postText('/set_i_range', '0');
  $('b-r1').onclick = () => postText('/set_i_range', '1');

  $('win-seg').onclick = e => {
    if (!e.target.dataset.w) return;
    winSec = Number(e.target.dataset.w);
    $('win-seg').querySelectorAll('button').forEach(b => b.classList.toggle('active', b === e.target));
    drawChart();
  };
  $('btn-pause').onclick = () => {
    paused = !paused;
    $('btn-pause').textContent = paused ? 'Resume' : 'Pause';
  };
  $('btn-clear').onclick = () => { samples.length = 0; drawChart(); };
  $('btn-csv').onclick = () => {
    if (!samples.length) return;
    const rows = ['timestamp,voltage_V,current_A,power_W'].concat(
      samples.map(s => new Date(s.t).toISOString() + ',' + s.v.toFixed(3) + ',' + s.i.toFixed(3) + ',' + s.p.toFixed(3))
    );
    const a = document.createElement('a');
    a.href = URL.createObjectURL(new Blob([rows.join('\n')], { type: 'text/csv' }));
    a.download = 'riden-log.csv';
    a.click();
  };

  // Zero-dependency HiDPI Canvas Chart (Voltage + Current)
  const canvas = $('chart');
  const ctx = canvas.getContext('2d');
  canvas.addEventListener('mousemove', e => { hoverX = e.offsetX; drawChart(); });
  canvas.addEventListener('mouseleave', () => { hoverX = null; $('chart-tip').textContent = 'Hover chart to inspect'; drawChart(); });
  window.addEventListener('resize', drawChart);
  window.addEventListener('rd-theme', drawChart);

  function drawChart() {
    const dpr = window.devicePixelRatio || 1;
    const W = canvas.clientWidth || 500, H = canvas.clientHeight || 240;
    if (canvas.width !== Math.round(W * dpr) || canvas.height !== Math.round(H * dpr)) {
      canvas.width = Math.round(W * dpr); canvas.height = Math.round(H * dpr);
    }
    ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
    const cs = getComputedStyle(document.documentElement);
    const cPlot = cs.getPropertyValue('--plot').trim();
    const cGrid = cs.getPropertyValue('--grid').trim();
    const cMuted = cs.getPropertyValue('--muted').trim();
    const cV = cs.getPropertyValue('--volt').trim();
    const cI = cs.getPropertyValue('--curr').trim();

    ctx.fillStyle = cPlot;
    ctx.fillRect(0, 0, W, H);

    const now = samples.length ? samples[samples.length - 1].t : Date.now();
    const data = winSec ? samples.filter(s => s.t >= now - winSec * 1000) : samples;
    const pad = { l: 48, r: 48, t: 18, b: 24 };
    const pw = W - pad.l - pad.r, ph = H - pad.t - pad.b;

    if (data.length < 2) {
      ctx.fillStyle = cMuted; ctx.font = '12px ui-monospace,monospace'; ctx.textAlign = 'center';
      ctx.fillText('Waiting for telemetry samples…', W / 2, H / 2);
      return;
    }

    const t0 = data[0].t, t1 = Math.max(data[data.length - 1].t, t0 + 1000);
    let vMin = Infinity, vMax = -Infinity, iMin = Infinity, iMax = -Infinity;
    for (const s of data) {
      if (s.v < vMin) vMin = s.v; if (s.v > vMax) vMax = s.v;
      if (s.i < iMin) iMin = s.i; if (s.i > iMax) iMax = s.i;
    }
    const vPad = Math.max(0.25, (vMax - vMin) * 0.15);
    vMin = Math.max(0, vMin - vPad); vMax += vPad;
    const iPad = Math.max(0.1, (iMax - iMin) * 0.15);
    iMin = Math.max(0, iMin - iPad); iMax += iPad;

    const xOf = t => pad.l + ((t - t0) / (t1 - t0)) * pw;
    const yV = v => pad.t + ph - ((v - vMin) / (vMax - vMin)) * ph;
    const yI = i => pad.t + ph - ((i - iMin) / (iMax - iMin)) * ph;

    // Grid & Y labels
    ctx.strokeStyle = cGrid; ctx.lineWidth = 1; ctx.font = '10px ui-monospace,monospace';
    for (let k = 0; k <= 4; k++) {
      const y = pad.t + (ph * k) / 4;
      ctx.beginPath(); ctx.moveTo(pad.l, y); ctx.lineTo(W - pad.r, y); ctx.stroke();
      const vv = vMax - ((vMax - vMin) * k) / 4;
      const ii = iMax - ((iMax - iMin) * k) / 4;
      ctx.fillStyle = cV; ctx.textAlign = 'right'; ctx.fillText(vv.toFixed(1) + 'V', pad.l - 5, y + 3);
      ctx.fillStyle = cI; ctx.textAlign = 'left'; ctx.fillText(ii.toFixed(2) + 'A', W - pad.r + 5, y + 3);
    }
    // X time ticks
    ctx.fillStyle = cMuted; ctx.textAlign = 'center';
    for (let k = 0; k <= 4; k++) {
      const tt = t0 + ((t1 - t0) * k) / 4;
      ctx.fillText(new Date(tt).toTimeString().slice(0, 8), xOf(tt), H - 7);
    }

    // Voltage line
    ctx.strokeStyle = cV; ctx.lineWidth = 2; ctx.beginPath();
    data.forEach((s, idx) => { const x = xOf(s.t), y = yV(s.v); idx ? ctx.lineTo(x, y) : ctx.moveTo(x, y); });
    ctx.stroke();

    // Current line
    ctx.strokeStyle = cI; ctx.lineWidth = 2; ctx.beginPath();
    data.forEach((s, idx) => { const x = xOf(s.t), y = yI(s.i); idx ? ctx.lineTo(x, y) : ctx.moveTo(x, y); });
    ctx.stroke();

    // Hover crosshair
    if (hoverX !== null && hoverX >= pad.l && hoverX <= W - pad.r) {
      const ht = t0 + ((hoverX - pad.l) / pw) * (t1 - t0);
      let best = data[0], bd = Infinity;
      for (const s of data) { const d = Math.abs(s.t - ht); if (d < bd) { bd = d; best = s; } }
      const cx = xOf(best.t);
      ctx.strokeStyle = cMuted; ctx.lineWidth = 1; ctx.setLineDash([3, 3]);
      ctx.beginPath(); ctx.moveTo(cx, pad.t); ctx.lineTo(cx, pad.t + ph); ctx.stroke();
      ctx.setLineDash([]);
      $('chart-tip').textContent = new Date(best.t).toTimeString().slice(0, 8) +
        '  ' + best.v.toFixed(prec) + 'V  ' + best.i.toFixed(prec) + 'A  ' + best.p.toFixed(2) + 'W';
    }
  }

  poll();
})();
</script>
)==";

/**
 * @brief LXI identification document template.
 *
 * Substitution variables:
 *
 * 0 = Model
 * 1 = Serial Number
 * 2 = Firmware Revision
 * 3 = Hostname
 * 4 = IP Address
 * 5 = Subnet mask
 * 6 = MAC Address
 * 7 = IP Gateway
 * 8 = VISA Resource Address 1
 * 9 = VISA Resource Address 2
 */
static const char *LXI_IDENTIFICATION_TEMPLATE = R"==(<?xml version="1.0" encoding="UTF-8" ?>
<LXIDevice xmlns="http://www.lxistandard.org/InstrumentIdentification/1.0" xmlns:xsi="http://www.w3.org/2001/XMLSchema-instance" xsi:schemaLocation="http://www.lxistandard.org/InstrumentIdentification/1.0/LXIIdentification.xsd">
    <Manufacturer>Riden</Manufacturer>
    <Model>${0}</Model>
    <SerialNumber>${1}</SerialNumber>
    <FirmwareRevision>${2}</FirmwareRevision>
    <ManufacturerDescription>Power Supply</ManufacturerDescription>
    <IdentificationURL>http://${3}.local/lxi/identification</IdentificationURL>
    <Interface xsi:type="NetworkInformation" InterfaceType="LXI" IPType="IPv4">
        <InstrumentAddressString>${8}</InstrumentAddressString>
        <InstrumentAddressString>${9}</InstrumentAddressString>
        <Hostname>${3}</Hostname>
        <IPAddress>${4}</IPAddress>
        <SubnetMask>${5}</SubnetMask>
        <MACAddress>${6}</MACAddress>
        <Gateway>${7}</Gateway>
        <DHCPEnabled>true</DHCPEnabled>
        <AutoIPEnabled>true</AutoIPEnabled>
    </Interface>
    <LXIVersion>1.5</LXIVersion>
</LXIDevice>
)==";
