/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (APP) SmartKnob Studio
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  APP
 *
 *  \brief    SmartKnob Studio source file
 */

import { h, icon, busy, toast } from '../ui.js';

const bars = (rssi) => (rssi > -55 ? 4 : rssi > -65 ? 3 : rssi > -75 ? 2 : 1);

function signal(rssi) {
  return h('span', { class: 'bars', title: `${rssi} dBm` },
    [1, 2, 3, 4].map((i) => h('i', { class: i <= bars(rssi) ? 'on' : '' })));
}

export default {
  id: 'wifi',
  title: 'Wi-Fi',

  render(root, app) {
    const title = h('h2', {}, 'Not connected');
    const detail = h('p', { class: 'muted' });
    const forget = h('button', { class: 'button ghost danger', onclick: () => busy(forget, async () => {
      await app.link.request('wifiForget');
      toast('Network forgotten');
    }) }, 'Forget network');
    const current = h('section', { class: 'card wifi-current' }, h('div', { class: 'big-icon' }, icon('wifi', 34)),
      h('div', { class: 'grow' }, title, detail), forget);

    const list = h('div', { class: 'networks' }, h('p', { class: 'muted' }, 'Press Scan to see the networks near the knob.'));
    let waiting = null;

    const connect = async (ssid, password) => {
      await app.link.request('wifiConnect', { ssid, password });
      waiting = { ssid, since: Date.now() };
      toast(`Connecting to ${ssid}…`);
    };

    const row = (network) => {
      const password = h('input', { type: 'password', placeholder: 'Wi-Fi password', autocomplete: 'off', maxLength: 64 });
      const show = h('input', { type: 'checkbox', onchange: () => (password.type = show.checked ? 'text' : 'password') });
      const submit = h('button', { class: 'button primary', type: 'submit' }, 'Connect');
      const form = h('form', { class: 'connect-form', hidden: true, onsubmit: (e) => {
        e.preventDefault();
        if (network.secure && password.value.length < 8) return toast('Wi-Fi passwords have at least 8 characters.', 'error');
        busy(submit, async () => {
          await connect(network.ssid, password.value);
          form.hidden = true;
          password.value = '';
        });
      } }, network.secure ? [password, h('label', { class: 'check' }, show, 'show')] : h('span', { class: 'muted' }, 'Open network (no password)'), submit);
      const button = h('button', { class: 'network', onclick: () => {
        for (const other of list.querySelectorAll('.connect-form')) if (other !== form) other.hidden = true;
        form.hidden = !form.hidden;
        if (!form.hidden) password.focus();
      } }, signal(network.rssi), h('span', { class: 'ssid' }, network.ssid),
        h('span', { class: 'muted' }, network.secure ? '🔒 secured' : 'open'));
      return h('div', { class: 'network-item' }, button, form);
    };

    const scan = h('button', { class: 'button primary', onclick: () => busy(scan, async () => {
      list.replaceChildren(h('p', { class: 'muted' }, 'Scanning…'));
      try {
        const { networks } = await app.link.request('wifiScan', {}, 20000);
        app.networks = networks;
      } finally {
        show();
      }
    }) }, 'Scan for networks');

    const show = () => {
      if (!app.networks) return;
      list.replaceChildren(...app.networks.map(row));
      if (!app.networks.length) list.append(h('p', { class: 'muted' }, 'No networks found. The ESP32 only sees 2.4 GHz networks.'));
    };

    const hidden = h('input', { placeholder: 'Network name (hidden network)', maxLength: 32 });
    const hiddenPassword = h('input', { type: 'password', placeholder: 'Password', maxLength: 64 });
    const hiddenForm = h('form', { class: 'connect-form', onsubmit: (e) => {
      e.preventDefault();
      if (hidden.value) busy(e.submitter, () => connect(hidden.value, hiddenPassword.value));
    } }, hidden, hiddenPassword, h('button', { class: 'button', type: 'submit' }, 'Connect'));

    root.append(current,
      h('section', { class: 'card' }, h('div', { class: 'card-head' }, h('h2', {}, 'Available networks'), scan), list),
      h('details', { class: 'card' }, h('summary', {}, 'Join a hidden network'), hiddenForm),
      h('p', { class: 'muted' }, 'The password is sent over the paired (encrypted) Bluetooth link and stored only on the knob. Only 2.4 GHz networks work.'));

    this.update = (s) => {
      if (!s) return;
      const w = s.wifi;
      title.textContent = { none: 'Not set up', connecting: `Connecting to ${w.ssid}…`, connected: `Connected to ${w.ssid}`,
        failed: `Could not join ${w.ssid}` }[w.state];
      detail.textContent = w.state === 'connected' ? `IP address ${w.ip} · signal ${w.rssi} dBm`
        : w.state === 'failed' ? `${w.error}. The knob retries every 30 seconds.`
          : w.state === 'none' ? 'Pick a network below. Wi-Fi gives the knob the correct time and faster updates.' : '';
      current.dataset.state = w.state;
      forget.hidden = w.state === 'none';
      // Skip the first second: the status may still describe the previous network.
      if (waiting && w.ssid === waiting.ssid && Date.now() - waiting.since > 1000) {
        if (w.state === 'connected') toast(`Connected to ${w.ssid}`, 'ok');
        else if (w.state === 'failed') toast(`${w.ssid}: ${w.error}`, 'error');
        if (w.state !== 'connecting') waiting = null;
      }
    };
    this.update(app.status);
    show();
  },
};
