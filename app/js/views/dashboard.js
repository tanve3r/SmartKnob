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

import { h, icon, svg, segmented, toast } from '../ui.js';

const RADIUS = 108;
const SWEEP = 270;

function arc(from, to) {
  const point = (deg) => {
    const rad = ((deg - 225) * Math.PI) / 180;
    return `${(130 + RADIUS * Math.sin(rad + Math.PI / 2)).toFixed(2)} ${(130 - RADIUS * Math.cos(rad + Math.PI / 2)).toFixed(2)}`;
  };
  return `M ${point(from)} A ${RADIUS} ${RADIUS} 0 ${to - from > 180 ? 1 : 0} 1 ${point(to)}`;
}

export default {
  id: 'dashboard',
  title: 'Dashboard',

  render(root, app) {
    const set = (params) => app.link.request('set', params).catch((e) => toast(e.message, 'error'));

    const segments = [];
    const ring = svg('svg', { viewBox: '0 0 260 260' });
    const fan = icon('fan', 46);
    const temperature = h('div', { class: 'dial-temp' }, '–');
    const caption = h('div', { class: 'dial-caption' }, 'waiting for data');
    const dial = h('div', { class: 'dial' }, ring,
      h('div', { class: 'dial-centre' }, fan, temperature, caption));

    // The number of speeds depends on the fan type, so the ring and buttons are built from the status.
    const speedBox = h('div');
    let speeds = null;
    let max = 0;
    const setMax = (next) => {
      if (next === max) return;
      max = next;
      segments.splice(0, segments.length, ...Array.from({ length: max }, (_, i) =>
        svg('path', { d: arc(i * (SWEEP / max) + 2, (i + 1) * (SWEEP / max) - 2), class: 'segment' })));
      ring.replaceChildren(...segments);
      speeds = segmented([[0, 'Off'], ...Array.from({ length: max }, (_, i) => [i + 1, String(i + 1)])],
        (speed) => set({ speed: Number(speed) }));
      speedBox.replaceChildren(speeds);
    };
    setMax(app.status?.max || 4);
    const modes = segmented([['manual', 'Manual'], ['auto', 'Auto'], ['schedule', 'Schedule']], (mode) => set({ mode }));
    const target = h('output', {}, '–');
    const step = (delta) => {
      if (!app.status) return;
      app.status.target = Math.max(18, Math.min(35, app.status.target + delta)); // so quick taps add up
      target.textContent = `${app.status.target.toFixed(1)} °C`;
      set({ target: app.status.target });
    };
    const hint = h('p', { class: 'muted hint' });

    const banner = h('div', { class: 'banner' });
    const bannerText = h('div');
    const snooze = h('button', { class: 'button ghost', onclick: () => app.link.request('snooze').then(() => toast('Alarm silenced for 15 minutes')) }, 'Silence 15 min');
    banner.append(bannerText, snooze);

    const tile = (label) => {
      const value = h('div', { class: 'tile-value' }, '–');
      const sub = h('div', { class: 'tile-sub' });
      return { element: h('div', { class: 'card tile' }, h('div', { class: 'tile-label' }, label), value, sub), value, sub };
    };
    const tiles = { humidity: tile('Humidity'), co2: tile('CO₂'), wifi: tile('Wi-Fi'), uptime: tile('Knob time') };

    let range = 30;
    const chart = h('div', { class: 'chart' });
    const ranges = segmented([[5, '5 min'], [30, '30 min'], [0, 'All']], (value) => {
      range = Number(value);
      ranges.select(range);
      drawChart(chart, app.history.samples, range);
    });
    ranges.select(range);
    const download = () => {
      const url = URL.createObjectURL(new Blob([app.history.csv()], { type: 'text/csv' }));
      h('a', { href: url, download: 'smartknob-history.csv' }).click();
      setTimeout(() => URL.revokeObjectURL(url), 1000);
    };

    root.append(
      banner,
      h('div', { class: 'dashboard' },
        h('section', { class: 'card control' },
          dial,
          h('label', { class: 'field-label' }, 'Fan speed'), speedBox,
          h('label', { class: 'field-label' }, 'Mode'), modes,
          h('div', { class: 'stepper' },
            h('span', { class: 'field-label' }, 'Target temperature'),
            h('button', { class: 'round', onclick: () => step(-0.5), 'aria-label': 'Lower target' }, '−'),
            target,
            h('button', { class: 'round', onclick: () => step(0.5), 'aria-label': 'Raise target' }, '+')),
          hint),
        h('div', { class: 'column' },
          h('div', { class: 'tiles' }, Object.values(tiles).map((t) => t.element)),
          h('section', { class: 'card' },
            h('div', { class: 'card-head' }, h('h2', {}, 'History'), ranges,
              h('button', { class: 'button ghost', onclick: download }, 'Export CSV')),
            chart,
            h('div', { class: 'legend' },
              h('span', { class: 'key temp' }, 'Temperature °C'),
              h('span', { class: 'key co2' }, 'CO₂ ppm'),
              h('span', { class: 'key speed' }, 'Fan speed'))))));

    let drawn = 0;
    this.update = (s) => {
      if (!s) return;
      setMax(s.max || 4);
      temperature.textContent = s.t !== undefined ? `${s.t.toFixed(1)}°` : '–';
      caption.textContent = s.speed ? `Speed ${s.speed} of ${s.max}` : 'Fan off';
      segments.forEach((segment, i) => segment.classList.toggle('on', i < s.speed));
      fan.style.animationDuration = s.speed ? `${2.4 / s.speed}s` : '0s';
      speeds.select(s.speed);
      modes.select(s.mode);
      target.textContent = `${s.target.toFixed(1)} °C`;
      hint.textContent = modeHint(s);

      const bad = s.open;
      const state = s.air === 'NO SENSOR' ? 'none' : bad ? 'bad' : s.air === 'STUFFY' ? 'warn' : 'good';
      banner.className = `banner ${state}`;
      bannerText.replaceChildren(
        h('strong', {}, { none: 'No CO₂ sensor', bad: 'Open the windows!', warn: 'Getting stuffy', good: 'Air is good' }[state]),
        h('span', {}, { none: 'Air warnings start once the CO₂ sensor reports.', bad: `CO₂ is ${s.co2} ppm; fresh air is needed.`,
          warn: `CO₂ is ${s.co2} ppm. Consider opening a window soon.`, good: `CO₂ is ${s.co2} ppm.` }[state]));
      snooze.hidden = !bad;

      tiles.humidity.value.textContent = s.h !== undefined ? `${s.h}%` : '–';
      tiles.humidity.sub.textContent = s.h === undefined ? (s.pod && !s.pod.online ? 'room pod offline' : 'no sensor')
        : s.h > 70 ? 'humid' : s.h < 35 ? 'dry' : 'comfortable';
      tiles.co2.value.textContent = s.co2 ?? '–';
      tiles.co2.sub.textContent = s.co2 ? `ppm · ${s.air.toLowerCase()}` : 'no sensor';
      tiles.co2.element.dataset.state = state;
      tiles.wifi.value.textContent = s.wifi.state === 'connected' ? s.wifi.ssid : '—';
      tiles.wifi.sub.textContent = s.wifi.state === 'connected' ? `${s.wifi.rssi} dBm · ${s.wifi.ip}` : 'not connected';
      tiles.uptime.value.textContent = s.time ? s.time.slice(11) : '–';
      tiles.uptime.sub.textContent = `up ${duration(s.up)}`;

      if (app.history.samples.length !== drawn) {
        drawn = app.history.samples.length;
        drawChart(chart, app.history.samples, range);
      }
    };
    drawChart(chart, app.history.samples, range);
    this.update(app.status);
  },
};

function modeHint(s) {
  if (s.mode === 'auto') return 'Auto speeds the fan up as the room gets warmer than the target.';
  if (s.mode === 'manual') return 'You choose the speed. Turn the knob or use the buttons.';
  if (!s.time) return 'The schedule starts once the knob knows the time.';
  if (s.override) return 'You changed the speed: the schedule takes over again at the next time window.';
  if (s.rule >= 0) return `Schedule rule ${s.rule + 1} is active.`;
  return s.offOutside ? 'No rule right now: the fan stays off.' : 'No rule right now: keeping the current speed.';
}

function duration(seconds = 0) {
  const hours = Math.floor(seconds / 3600);
  return hours ? `${hours} h ${Math.floor((seconds % 3600) / 60)} min` : `${Math.floor(seconds / 60)} min ${seconds % 60} s`;
}

function drawChart(box, samples, minutes) {
  const from = minutes ? Date.now() - minutes * 60000 : 0;
  const data = samples.filter((s) => s.at >= from);
  if (data.length < 2) {
    box.replaceChildren(h('p', { class: 'muted' }, 'Collecting readings…'));
    return;
  }
  const W = 640, H = 220, L = 34, R = 40, T = 10, B = 20;
  const start = data[0].at, span = Math.max(1, data.at(-1).at - start);
  const x = (at) => L + ((at - start) / span) * (W - L - R);
  const scale = (values, pad, min) => {
    const numbers = values.filter((v) => v !== null);
    const lo = numbers.length ? Math.floor(Math.min(...numbers) - pad) : 0;
    const hi = numbers.length ? Math.ceil(Math.max(...numbers) + pad) : 1;
    return { lo, hi: Math.max(hi, lo + min), y: (v) => T + (1 - (v - lo) / (Math.max(hi, lo + min) - lo)) * (H - T - B) };
  };
  const temp = scale(data.map((s) => s.t), 1, 4);
  const co2 = scale(data.map((s) => s.co2), 100, 400);
  const fastest = Math.max(4, ...data.map((s) => s.speed));
  const speedY = (v) => H - B - (v / fastest) * 50;
  const line = (key, axis) => data.filter((s) => s[key] !== null).map((s) => `${x(s.at).toFixed(1)},${axis.y(s[key]).toFixed(1)}`).join(' ');
  const area = `${L},${H - B} ${data.map((s) => `${x(s.at).toFixed(1)},${speedY(s.speed)}`).join(' ')} ${x(data.at(-1).at)},${H - B}`;
  const text = (tx, ty, value, anchor) => {
    const element = svg('text', { x: tx, y: ty, 'text-anchor': anchor });
    element.textContent = value;
    return element;
  };
  const time = (at) => new Date(at).toLocaleTimeString([], { hour: '2-digit', minute: '2-digit' });
  const grid = [0, 0.5, 1].map((f) => svg('line', { x1: L, x2: W - R, y1: T + f * (H - T - B), y2: T + f * (H - T - B), class: 'grid' }));
  box.replaceChildren(svg('svg', { viewBox: `0 0 ${W} ${H}` }, ...grid,
    svg('polygon', { points: area, class: 'speed-area' }),
    svg('polyline', { points: line('t', temp), class: 'line temp' }),
    svg('polyline', { points: line('co2', co2), class: 'line co2' }),
    text(L - 4, T + 8, temp.hi, 'end'), text(L - 4, H - B, temp.lo, 'end'),
    text(W - R + 4, T + 8, co2.hi, 'start'), text(W - R + 4, H - B, co2.lo, 'start'),
    text(L, H - 5, time(start), 'start'), text(W - R, H - 5, time(data.at(-1).at), 'end')));
}
