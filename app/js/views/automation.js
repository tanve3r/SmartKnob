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

import { h, busy, toast, toggle, svg } from '../ui.js';

const DAYS = ['Sun', 'Mon', 'Tue', 'Wed', 'Thu', 'Fri', 'Sat'];
const MAX_RULES = 8;
const EVERY_DAY = 127, WEEKDAYS = 0b0111110, WEEKEND = 0b1000001;

// A rule travels as [enabled, days, start, end, action, speed, target x10].
export const fromWire = ([enabled, days, start, end, action, speed, target]) =>
  ({ enabled: !!enabled, days, start, end, action, speed, target: target / 10 });
export const toWire = (r) =>
  [r.enabled ? 1 : 0, r.days, r.start, r.end, r.action, r.speed, Math.round(r.target * 10)];

const rule = (start, end, action, speed = 2, target = 27, days = EVERY_DAY) =>
  ({ enabled: true, days, start, end, action, speed, target });
const PRESETS = [
  ['Sleep comfort', () => rule(22 * 60, 6 * 60, 2, 2, 26)],
  ['Hot afternoons', () => rule(12 * 60, 16 * 60, 1, 3)],
  ['Off at work', () => rule(9 * 60, 18 * 60, 0, 0, 27, WEEKDAYS)],
  ['Weekend nap', () => rule(14 * 60, 16 * 60, 1, 2, 27, WEEKEND)],
];

const clock = (minutes) => `${String(Math.floor(minutes / 60)).padStart(2, '0')}:${String(minutes % 60).padStart(2, '0')}`;
const minutes = (value) => {
  const [hh, mm] = value.split(':').map(Number);
  return hh * 60 + mm;
};

export default {
  id: 'automation',
  title: 'Automation',

  render(root, app) {
    const list = h('div', { class: 'rules' });
    const week = h('div', { class: 'week card' });
    const unsaved = h('span', { class: 'badge warn', hidden: true }, 'Unsaved changes');
    const useSchedule = toggle('Run the schedule (Schedule mode)', (on) =>
      app.link.request('set', { mode: on ? 'schedule' : 'manual' }).catch((e) => toast(e.message, 'error')));
    const offOutside = toggle('Switch the fan off outside these times', (on) =>
      app.link.request('set', { offOutside: on }).catch((e) => toast(e.message, 'error')));

    const changed = () => {
      app.rulesDirty = true;
      draw();
    };

    const load = async () => {
      app.rules = (await app.link.request('getRules')).rules.map(fromWire);
      app.rulesDirty = false;
      draw();
    };

    const save = h('button', { class: 'button primary', onclick: () => busy(save, async () => {
      const bad = app.rules.find((r) => r.days === 0);
      if (bad) throw new Error('Every rule needs at least one day.');
      await app.link.request('setRules', { rules: app.rules.map(toWire) });
      app.rulesDirty = false;
      draw();
      toast(useSchedule.input.checked ? 'Schedule saved to the knob' : 'Saved. Switch on "Run the schedule" to use it.', 'ok');
    }) }, 'Save to knob');
    const revert = h('button', { class: 'button ghost', onclick: () => busy(revert, load) }, 'Undo changes');

    const add = (factory) => {
      if (!app.rules) return;
      if (app.rules.length >= MAX_RULES) return toast(`The knob stores up to ${MAX_RULES} rules.`, 'error');
      app.rules.push(factory());
      changed();
    };

    const draw = () => {
      if (!app.rules) return;
      unsaved.hidden = !app.rulesDirty;
      save.disabled = !app.rulesDirty;
      list.replaceChildren(...app.rules.map((r, index) => ruleCard(r, index, app, changed)));
      if (!app.rules.length) list.append(h('p', { class: 'muted card' }, 'No rules yet. Add one below or start from a preset.'));
      week.replaceChildren(h('h2', {}, 'Week at a glance'), timeline(app.rules));
    };

    root.append(
      h('section', { class: 'card options' }, useSchedule, offOutside,
        h('p', { class: 'muted' }, 'Turning the knob during a rule overrides it until the next window. When rules overlap, the upper one wins.')),
      week,
      h('div', { class: 'toolbar' }, h('h2', {}, 'Rules'), unsaved, h('span', { class: 'grow' }), revert, save),
      list,
      h('div', { class: 'toolbar' },
        h('button', { class: 'button', onclick: () => add(() => rule(18 * 60, 22 * 60, 1, 2)) }, '+ Add rule'),
        h('span', { class: 'muted' }, 'Presets:'),
        PRESETS.map(([name, factory]) => h('button', { class: 'chip', onclick: () => add(factory) }, name))));

    this.update = (s) => {
      if (!s) return;
      useSchedule.input.checked = s.mode === 'schedule';
      offOutside.input.checked = s.offOutside;
    };
    this.update(app.status);
    if (app.rules) draw();
    else busy(revert, load);
  },
};

function ruleCard(r, index, app, changed) {
  const update = (values) => {
    Object.assign(r, values);
    changed();
  };
  const enabled = toggle('', (on) => update({ enabled: on }));
  enabled.input.checked = r.enabled;
  const days = DAYS.map((name, d) => h('button', {
    class: `day ${r.days & (1 << d) ? 'active' : ''}`,
    'aria-pressed': String(!!(r.days & (1 << d))),
    onclick: () => update({ days: r.days ^ (1 << d) }),
  }, name));
  const time = (key) => h('input', { type: 'time', value: clock(r[key]), 'aria-label': key === 'start' ? 'From' : 'Until',
    onchange: (e) => e.target.value && update({ [key]: minutes(e.target.value) }) });
  const action = h('select', { 'aria-label': 'Action', onchange: (e) => update({ action: Number(e.target.value) }) },
    [['1', 'Set speed'], ['2', 'Keep temperature'], ['0', 'Turn off']].map(([value, label]) =>
      h('option', { value, selected: Number(value) === r.action }, label)));
  const detail = r.action === 1
    ? h('select', { 'aria-label': 'Speed', onchange: (e) => update({ speed: Number(e.target.value) }) },
      [...Array(Math.max(app.status?.max || 4, r.speed)).keys()].map((i) => i + 1)
        .map((v) => h('option', { value: String(v), selected: v === r.speed }, `Speed ${v}`)))
    : r.action === 2
      ? h('span', { class: 'temp-input' }, h('input', { type: 'number', min: '18', max: '35', step: '0.5', value: String(r.target),
        'aria-label': 'Temperature', onchange: (e) => update({ target: Math.min(35, Math.max(18, Number(e.target.value) || 27)) }) }), '°C')
      : null;
  const note = r.start === r.end ? 'all day' : r.start > r.end ? 'ends next day' : '';
  return h('div', { class: `card rule ${r.enabled ? '' : 'disabled'}` },
    h('div', { class: 'rule-head' }, h('strong', {}, `Rule ${index + 1}`), enabled,
      h('span', { class: 'grow' }),
      h('button', { class: 'button ghost danger', onclick: () => {
        app.rules.splice(index, 1);
        changed();
      } }, 'Delete')),
    h('div', { class: 'days' }, days),
    h('div', { class: 'rule-body' }, h('span', {}, 'From'), time('start'), h('span', {}, 'to'), time('end'),
      h('span', { class: 'muted' }, note), action, detail));
}

function timeline(rules) {
  const W = 720, row = 22, L = 36;
  const x = (m) => L + (m / 1440) * (W - L - 4);
  const element = svg('svg', { viewBox: `0 0 ${W} ${row * 7 + 18}`, class: 'timeline' });
  const label = (tx, ty, value, anchor = 'start') => {
    const text = svg('text', { x: tx, y: ty, 'text-anchor': anchor });
    text.textContent = value;
    element.append(text);
  };
  const block = (day, from, to, index, r) => {
    const rect = svg('rect', { x: x(from), y: day * row + 3, width: Math.max(1, x(to) - x(from)), height: row - 6, rx: 4,
      class: `block action-${r.action}` });
    const title = svg('title');
    title.textContent = `Rule ${index + 1}: ${['off', `speed ${r.speed}`, `keep ${r.target} °C`][r.action]}`;
    rect.append(title);
    element.append(rect);
  };
  DAYS.forEach((name, day) => {
    label(0, day * row + 15, name);
    element.append(svg('rect', { x: L, y: day * row + 3, width: W - L - 4, height: row - 6, rx: 4, class: 'track' }));
  });
  // Draw lower-priority rules first so the winning rule ends up on top.
  for (let index = rules.length - 1; index >= 0; index--) {
    const r = rules[index];
    if (!r.enabled) continue;
    for (let day = 0; day < 7; day++) {
      if (!(r.days & (1 << day))) continue;
      if (r.start === r.end) block(day, 0, 1440, index, r);
      else if (r.start < r.end) block(day, r.start, r.end, index, r);
      else {
        block(day, r.start, 1440, index, r);
        block((day + 1) % 7, 0, r.end, index, r);
      }
    }
  }
  for (let hour = 0; hour <= 24; hour += 6) label(x(hour * 60), row * 7 + 14, `${hour}h`, hour === 24 ? 'end' : hour ? 'middle' : 'start');
  const now = new Date();
  const at = x(now.getHours() * 60 + now.getMinutes());
  element.append(svg('line', { x1: at, x2: at, y1: now.getDay() * row + 1, y2: now.getDay() * row + row - 1, class: 'now' }));
  return h('div', {}, element, h('div', { class: 'legend' },
    h('span', { class: 'key speed' }, 'Fixed speed'), h('span', { class: 'key temp' }, 'Keep temperature'),
    h('span', { class: 'key off' }, 'Off')));
}
