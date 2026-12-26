// A simulated knob that speaks the same protocol, so the app can be tried without hardware.
import { parseImage } from './firmware.js';

const PIECE = 100; // small on purpose, so messages arrive in several pieces
const AIR = [[2000, 'VERY POOR'], [1400, 'POOR'], [1000, 'STUFFY'], [0, 'GOOD']];
const NETWORKS = [
  { ssid: 'Home_2.4G', rssi: -48, secure: true },
  { ssid: 'Neighbour', rssi: -71, secure: true },
  { ssid: 'Cafe Guest', rssi: -80, secure: false },
];

export function ruleActive(rules, weekday, minute) {
  const yesterday = (weekday + 6) % 7;
  return rules.findIndex(([enabled, days, start, end]) => {
    if (!enabled) return false;
    const today = days & (1 << weekday);
    if (start === end) return today;
    if (start < end) return today && minute >= start && minute < end;
    return (today && minute >= start) || (days & (1 << yesterday) && minute < end);
  });
}

export class DemoTransport {
  constructor() {
    this.name = 'Demo knob';
    this.onStatus = this.onEvent = this.onDisconnect = () => {};
    this.state = {
      t: 29.2, h: 61, co2: 720, speed: 2, mode: 'manual', target: 27, kind: 'ordinary', learned: 0,
      offOutside: true, override: false, rule: -1, snoozedUntil: 0,
      wifi: { state: 'none', ssid: '', ip: '', rssi: 0, error: '' },
      rules: [[1, 127, 22 * 60, 6 * 60, 2, 2, 260]],
    };
    this.version = '1.1.0';
    this.booted = Date.now();
    this.ticks = 0;
    this.upload = null;
  }

  async connect() {
    await delay(300);
    clearInterval(this.timer);
    this.timer = setInterval(() => this.tick(), 1000);
    this.tick();
  }

  disconnect() {
    clearInterval(this.timer);
  }

  restart() {
    setTimeout(() => {
      clearInterval(this.timer);
      this.booted = Date.now();
      this.onDisconnect();
    }, 1200);
  }

  send(deliver, message) {
    const bytes = new TextEncoder().encode(JSON.stringify(message));
    for (let at = 0; at < bytes.length; at += PIECE) {
      const part = bytes.slice(at, at + PIECE);
      const piece = new Uint8Array(part.length + 1);
      piece[0] = at + PIECE >= bytes.length ? 1 : 0;
      piece.set(part, 1);
      deliver(piece);
    }
  }

  tick() {
    this.advance();
    this.publish();
  }

  advance() {
    const s = this.state;
    this.ticks++;
    // A closed room: CO2 climbs, then someone opens the window for a while.
    const windowOpen = this.ticks % 240 > 180;
    s.co2 = Math.round(Math.max(480, s.co2 + (windowOpen ? -22 : 7) + (Math.random() - 0.5) * 8));
    s.t += ((30 - s.speed * 1.1) - s.t) * 0.02 + (Math.random() - 0.5) * 0.05;
    s.h = Math.round(58 + Math.sin(this.ticks / 40) * 4);
  }

  publish() {
    const s = this.state;
    this.automate();
    const air = AIR.find(([limit]) => s.co2 >= limit)[1];
    const now = new Date();
    this.send((b) => this.onStatus(b), {
      t: Math.round(s.t * 10) / 10, h: s.h, co2: s.co2, air,
      open: air === 'POOR' || air === 'VERY POOR', speed: s.speed, max: 4, mode: s.mode, target: s.target,
      rule: s.mode === 'schedule' ? Math.max(-1, s.rule) : -1, override: s.override, offOutside: s.offOutside,
      kind: s.kind, learned: s.learned, wifi: s.wifi,
      time: `${now.getFullYear()}-${two(now.getMonth() + 1)}-${two(now.getDate())} ${two(now.getHours())}:${two(now.getMinutes())}`,
      up: Math.round((Date.now() - this.booted) / 1000),
    });
  }

  automate() {
    const s = this.state;
    const auto = (target) => Math.max(0, Math.min(4, Math.ceil((s.t - target) / 0.75)));
    if (s.mode === 'auto') s.speed = auto(s.target);
    if (s.mode !== 'schedule') return;
    const now = new Date();
    const rule = ruleActive(s.rules, now.getDay(), now.getHours() * 60 + now.getMinutes());
    if (rule !== s.rule) {
      s.rule = rule;
      s.override = false;
      if (rule < 0 && s.offOutside) s.speed = 0;
    }
    if (rule < 0 || s.override) return;
    const [, , , , action, speed, target] = s.rules[rule];
    s.speed = action === 0 ? 0 : action === 1 ? speed : auto(target / 10);
  }

  async writeCommand(bytes) {
    const command = JSON.parse(new TextDecoder().decode(bytes));
    await delay(40);
    const reply = { id: command.id, ok: true };
    try {
      Object.assign(reply, await this.run(command));
    } catch (error) {
      reply.ok = false;
      reply.error = error.message;
    }
    this.send((b) => this.onEvent(b), reply);
    if (!this.upload) this.publish();
  }

  async run(c) {
    const s = this.state;
    switch (c.cmd) {
      case 'hello':
        return { info: { project: 'smartknob_poc', version: this.version, built: 'demo', idf: 'v6.0', mac: 'DE:MO:00:00:00:01' } };
      case 'set':
        if (c.kind) Object.assign(s, { kind: c.kind, speed: 0 });
        if (c.mode) Object.assign(s, { mode: c.mode, rule: -2, override: false }); // -2: apply the schedule afresh
        if (c.speed !== undefined) {
          if (s.mode === 'auto') s.mode = 'manual';
          if (s.mode === 'schedule') s.override = true;
          s.speed = Math.max(0, Math.min(4, c.speed));
        }
        if (c.target !== undefined) s.target = Math.max(18, Math.min(35, c.target));
        if (c.offOutside !== undefined) Object.assign(s, { offOutside: c.offOutside, rule: -2 });
        break;
      case 'snooze':
        break;
      case 'getRules':
        return { rules: s.rules };
      case 'setRules':
        Object.assign(s, { rules: c.rules, rule: -2, override: false });
        return { rules: s.rules };
      case 'wifiScan':
        await delay(1200);
        return { networks: NETWORKS };
      case 'wifiConnect':
        this.joinWifi(c.ssid, c.password);
        break;
      case 'wifiForget':
        s.wifi = { state: 'none', ssid: '', ip: '', rssi: 0, error: '' };
        break;
      case 'learn':
        await delay(2500);
        s.learned |= 1 << c.key;
        return { learned: s.learned };
      case 'sendKey':
        if (!(s.learned & (1 << c.key))) throw new Error('key not learned');
        break;
      case 'otaBegin':
        this.upload = { bytes: new Uint8Array(c.size), at: 0 };
        break;
      case 'otaEnd':
        this.install(this.upload);
        break;
      case 'otaAbort':
        this.upload = null;
        break;
      case 'otaToken':
        if (s.wifi.state !== 'connected') throw new Error('Wi-Fi not connected');
        return { url: `http://${s.wifi.ip}/ota`, token: 'demo' };
      case 'reboot':
        this.restart();
        break;
      default:
        throw new Error('unknown command');
    }
    return {};
  }

  joinWifi(ssid, password) {
    const network = NETWORKS.find((n) => n.ssid === ssid);
    this.state.wifi = { state: 'connecting', ssid, ip: '', rssi: 0, error: '' };
    setTimeout(() => {
      const ok = network && (!network.secure || password.length >= 8);
      this.state.wifi = ok
        ? { state: 'connected', ssid, ip: '192.168.1.42', rssi: network.rssi, error: '' }
        : { state: 'failed', ssid, ip: '', rssi: 0, error: network ? 'wrong password' : 'network not found' };
    }, 2000);
  }

  install(upload) {
    this.upload = null;
    if (!upload || upload.at !== upload.bytes.length) throw new Error('incomplete upload');
    const image = parseImage(upload.bytes.buffer);
    if (image.project !== 'smartknob_poc') throw new Error('this file is for a different project');
    this.version = image.version;
    this.restart();
  }

  async writeOta(chunk) {
    if (!this.upload) throw new Error('no update running');
    this.upload.bytes.set(chunk, this.upload.at);
    this.upload.at += chunk.length;
    await delay(5);
  }

  async uploadHttp(buffer, onProgress, signal) {
    for (let sent = 0; sent < buffer.byteLength; ) {
      signal.throwIfAborted();
      sent = Math.min(buffer.byteLength, sent + 16384);
      await delay(60);
      onProgress(sent);
    }
    this.install({ bytes: new Uint8Array(buffer), at: buffer.byteLength });
  }
}

const delay = (ms) => new Promise((resolve) => setTimeout(resolve, ms));
const two = (n) => String(n).padStart(2, '0');
