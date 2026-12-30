/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (AKN) Arduino Knob
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  ARDUINO_BACKUP
 *
 *  \brief    Public definitions and declarations for the Arduino Knob module
 */

#pragma once
#include <pgmspace.h>

const char WebPage[] PROGMEM = R"HTML(<!doctype html>
<meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>SmartKnob</title>
<style>
body{font-family:system-ui,sans-serif;max-width:26rem;margin:auto;padding:1rem}
#air{padding:.6rem;border-radius:.5rem;background:#ddd;font-weight:600}
button,input,select{font-size:1rem;padding:.45rem;margin:.2rem 0}
button.on{background:#0a7;color:#fff}
fieldset{margin:1rem 0}
</style>
<h2>SmartKnob</h2>
<div id="air">loading…</div>
<p id="readings"></p>
<div id="speeds"></div>
<p><button id="auto">Auto</button>
target <input id="target" type="number" min="18" max="35" step="0.5" style="width:5rem"> °C</p>
<fieldset><legend>Fan type</legend>
<select id="fanType"><option value="0">Normal fan (capacitor)</option><option value="1">IR remote fan</option>
<option value="2">433 MHz remote fan</option><option value="3">Atomberg Wi-Fi fan</option></select>
<br>Speeds on your remote <input id="remoteLevels" type="number" min="1" max="6" style="width:4rem">
<br>Atomberg IP <input id="atombergIp" placeholder="auto-detect"><button id="saveIp">Save</button></fieldset>
<fieldset><legend>Wi-Fi</legend><input id="ssid" placeholder="network name">
<input id="pass" type="password" placeholder="password"><button id="saveWifi">Save</button></fieldset>
<fieldset><legend>MQTT (Home Assistant)</legend><input id="mhost" placeholder="broker address">
<input id="muser" placeholder="user"><input id="mpass" type="password" placeholder="password">
<button id="saveMqtt">Save</button></fieldset>
<script>
const $ = id => document.getElementById(id);
async function send(body) {
  await fetch('/api', {method: 'POST', headers: {'Content-Type': 'application/json', 'X-SmartKnob': '1'},
                       body: JSON.stringify(body)});
  refresh();
}
async function refresh() {
  const s = await (await fetch('/api')).json();
  $('air').textContent = s.openWindows ? `OPEN THE WINDOWS – CO2 ${s.co2} ppm`
      : `Air: ${s.air}` + (s.co2 ? ` (CO2 ${s.co2} ppm)` : '');
  $('air').style.background = s.openWindows ? '#e55' : (s.air === 'STUFFY' ? '#fc6' : '#ddd');
  $('readings').textContent = s.podOnline ? `${s.temp ?? '–'} °C, ${s.humidity ?? '–'} % RH` : 'Room pod offline';
  $('speeds').replaceChildren(...Array.from({length: s.levels + 1}, (_, i) => {
    const b = document.createElement('button');
    b.textContent = i || 'Off';
    b.className = i === s.level ? 'on' : '';
    b.onclick = () => send({level: i});
    return b;
  }));
  $('auto').className = s.auto ? 'on' : '';
  $('auto').onclick = () => send({auto: !s.auto});
  if (document.activeElement !== $('target')) $('target').value = s.target;
  if (document.activeElement !== $('fanType')) $('fanType').value = s.fanType;
  $('remoteLevels').disabled = s.fanType !== 1 && s.fanType !== 2;
  if (document.activeElement !== $('remoteLevels')) $('remoteLevels').value = s.levels;
}
$('remoteLevels').onchange = e => send({remoteLevels: Number(e.target.value)});
$('target').onchange = e => send({target: Number(e.target.value)});
$('fanType').onchange = e => send({fanType: Number(e.target.value)});
$('saveIp').onclick = () => send({atombergIp: $('atombergIp').value.trim()});
$('saveWifi').onclick = () => send({wifi: {ssid: $('ssid').value, pass: $('pass').value}});
$('saveMqtt').onclick = () => send({mqtt: {host: $('mhost').value.trim(), user: $('muser').value, pass: $('mpass').value}});
refresh();
setInterval(refresh, 3000);
</script>
)HTML";
