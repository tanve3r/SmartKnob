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

// SmartKnob Studio: connection handling and page switching.
import { Link } from './link.js';
import { BleTransport } from './ble.js';
import { DemoTransport } from './demo.js';
import { History } from './history.js';
import { h, icon, toast, busy } from './ui.js';
import dashboard from './views/dashboard.js';
import automation from './views/automation.js';
import wifi from './views/wifi.js';
import firmware from './views/firmware.js';
import remote from './views/remote.js';
import settings from './views/settings.js';

const VIEWS = [dashboard, automation, wifi, firmware, remote, settings];

const main = document.getElementById('view');
const nav = document.getElementById('nav');
const pill = document.getElementById('pill');
const action = document.getElementById('action');
const heading = document.getElementById('heading');

const app = {
  link: null,
  status: null,
  info: null,
  connected: false,
  demo: false,
  updating: false,
  reconnecting: false,
  log: [],
  history: null,
  restartWaiter: null,

  // While firmware is being sent, stay on the update page and connected.
  setUpdating(updating) {
    this.updating = updating;
    document.body.classList.toggle('updating', updating);
    action.disabled = updating;
  },

  async hello() {
    const reply = await this.link.request('hello',
      { time: Math.floor(Date.now() / 1000), tz: -new Date().getTimezoneOffset() }, 60000);
    this.info = reply.info || this.info;
  },

  // Resolves with the firmware version once the knob has restarted and reconnected.
  awaitRestart() {
    return new Promise((resolve, reject) => {
      const timer = setTimeout(() => reject(new Error('The knob did not come back. Connect again.')), 60000);
      this.restartWaiter = (version) => {
        clearTimeout(timer);
        resolve(version);
      };
    });
  },
};

const current = () => VIEWS.find((v) => `#${v.id}` === location.hash) || dashboard;

function note(text) {
  app.log.unshift(`${new Date().toLocaleTimeString()}  ${text}`);
  app.log.length = Math.min(app.log.length, 100);
}

function setPill(state, text) {
  pill.className = `pill ${state}`;
  pill.textContent = text;
}

function show() {
  const view = current();
  for (const link of nav.children) link.classList.toggle('active', link.hash === `#${view.id}`);
  heading.textContent = app.connected ? view.title : 'Welcome';
  action.textContent = app.connected ? 'Disconnect' : 'Connect';
  document.body.classList.toggle('offline', !app.connected);
  document.body.classList.toggle('demo', app.demo);
  for (const v of VIEWS) v.update = () => {};
  main.replaceChildren();
  if (app.connected) view.render(main, app);
  else main.append(welcome());
}

function welcome() {
  const supported = !!navigator.bluetooth;
  const connectButton = h('button', { class: 'button primary large', disabled: !supported,
    onclick: () => busy(connectButton, () => connect(new BleTransport())) }, icon('bluetooth'), 'Connect over Bluetooth');
  const demoButton = h('button', { class: 'button large', onclick: () => busy(demoButton, () => connect(new DemoTransport(), true)) }, 'Try the demo');
  const reconnect = app.link && !app.demo
    ? h('button', { class: 'button large', onclick: () => busy(reconnect, () => connect(app.link.transport, false, app.link)) }, `Reconnect to ${app.link.transport.name}`)
    : null;
  return h('section', { class: 'welcome card' },
    h('div', { class: 'hero' }, icon('fan', 96)),
    h('h2', {}, 'Your fan, made smart'),
    h('p', { class: 'muted' }, 'Control speed and temperature, plan schedules, set up Wi-Fi and update the firmware from this laptop.'),
    h('div', { class: 'toolbar centre' }, reconnect, connectButton, demoButton),
    supported ? null : h('p', { class: 'bad-text' }, 'This browser has no Web Bluetooth. Open the app in Microsoft Edge or Google Chrome.'),
    h('ol', { class: 'steps' },
      h('li', {}, 'Power the knob and keep it within a few metres.'),
      h('li', {}, 'Turn Bluetooth on in Windows, then press Connect and pick SmartKnob.'),
      h('li', {}, 'The first time, type the 6-digit code shown on the knob screen (or serial monitor) into the pairing prompt.')));
}

async function connect(transport, demo = false, link = null) {
  app.demo = demo;
  setPill('wait', 'Connecting…');
  link = link || createLink(transport);
  try {
    await transport.connect();
    app.link = link;
    await app.hello();
  } catch (error) {
    transport.disconnect();
    setPill('off', 'Not connected');
    if (error.name === 'NotFoundError') return; // the picker was closed
    if (/GATT|auth|pair|not permitted/i.test(error.message)) {
      throw new Error(`${error.message}. If pairing failed, remove the SmartKnob in Windows Bluetooth settings and try again.`);
    }
    throw error;
  }
  if (!app.history || app.history.persist === demo) app.history = new History(!demo);
  app.connected = true;
  app.rules = app.networks = null;
  app.rulesDirty = false;
  setPill('on', demo ? 'Demo (simulated knob)' : `Connected · ${transport.name}`);
  note(`Connected to ${transport.name}`);
  show();
}

function createLink(transport) {
  const link = new Link(transport);
  link.addEventListener('status', ({ detail }) => {
    if (link !== app.link) return;
    app.status = detail;
    app.history?.add(detail);
    if (app.connected) current().update(detail);
  });
  link.addEventListener('log', ({ detail }) => note(`→ ${detail.cmd}`));
  link.addEventListener('event', ({ detail }) => note(`← ${detail.event}${detail.error ? `: ${detail.error}` : ''}`));
  link.addEventListener('disconnect', () => {
    if (link === app.link && app.connected) lost(link);
  });
  return link;
}

async function lost(link) {
  if (app.reconnecting) return;
  app.reconnecting = true;
  try {
    await reconnect(link);
  } finally {
    app.reconnecting = false;
  }
}

async function reconnect(link) {
  note('Connection lost');
  setPill('wait', 'Reconnecting…');
  for (let attempt = 0; attempt < 10 && app.link === link && app.connected; attempt++) {
    await new Promise((resolve) => setTimeout(resolve, attempt ? 3000 : 1500));
    if (app.link !== link || !app.connected) return;
    try {
      await link.transport.connect();
      await app.hello();
      setPill('on', app.demo ? 'Demo (simulated knob)' : `Connected · ${link.transport.name}`);
      note('Reconnected');
      app.restartWaiter?.(app.info.version);
      app.restartWaiter = null;
      return;
    } catch (error) {
      note(`Reconnect failed: ${error.message}`);
    }
  }
  if (app.link === link && app.connected) disconnect('Lost the connection to the knob.');
}

function disconnect(message) {
  app.connected = false;
  app.status = null;
  app.history?.persist && app.history.save();
  app.link?.transport.disconnect();
  setPill('off', 'Not connected');
  if (message) toast(message, 'error');
  show();
}

for (const view of VIEWS) {
  nav.append(h('a', { href: `#${view.id}`, title: view.title }, icon(view.id), h('span', {}, view.title)));
}
action.addEventListener('click', () => {
  if (app.connected) disconnect();
  else busy(action, () => connect(new BleTransport()));
});
window.addEventListener('hashchange', () => {
  if (app.updating && app.connected) history.replaceState(null, '', '#firmware');
  else show();
});
window.addEventListener('pagehide', () => app.history?.persist && app.history.save());
window.addEventListener('beforeunload', (event) => {
  if (app.updating || app.rulesDirty) event.preventDefault();
});
show();

if (new URLSearchParams(location.search).has('demo')) connect(new DemoTransport(), true);
