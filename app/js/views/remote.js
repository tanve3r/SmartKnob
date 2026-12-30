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

import { h, busy, toast, segmented } from '../ui.js';
import { KEY_NAMES } from '../link.js';

const KINDS = {
  ordinary: 'Ordinary fan (capacitor relays)',
  ir: 'Infrared remote fan / BLDC',
  rf: '433 MHz remote fan',
  atomberg: 'Atomberg Wi-Fi',
};

export default {
  id: 'remote',
  title: 'Fan & remote',

  render(root, app) {
    // The final knob learns through its room pod; the prototype has its own receiver.
    const isFinal = app.info?.project === 'smartknob_dial';
    const options = isFinal ? Object.entries(KINDS)
      : [['ordinary', 'Ordinary fan (relays + regulator)'], ['ir', 'Remote fan / BLDC (infrared)']];
    const set = (params, done) => app.link.request('set', params)
      .then(() => toast(done), (e) => toast(e.message, 'error'));
    const kind = segmented(options, (value) => {
      if (value !== app.status?.kind) set({ kind: value }, 'Fan type saved');
    });

    const levels = h('select', { 'aria-label': 'Speeds on your remote', onchange: () => set({ remoteLevels: Number(levels.value) }, 'Saved') },
      [1, 2, 3, 4, 5, 6].map((n) => h('option', { value: String(n) }, String(n))));
    const levelsRow = h('p', { hidden: true }, 'Speeds on your remote ', levels);
    const ip = h('input', { placeholder: 'found automatically', maxLength: 15, 'aria-label': 'Atomberg fan IP address' });
    const ipRow = h('form', { class: 'toolbar', hidden: true, onsubmit: (e) => {
      e.preventDefault();
      set({ atombergIp: ip.value.trim() }, 'Saved');
    } }, h('span', {}, 'Fan IP address'), ip, h('button', { class: 'button', type: 'submit' }, 'Save'));

    const receiver = isFinal ? 'the room pod' : "the knob's IR receiver";
    const prompt = h('p', { class: 'prompt', hidden: true });
    const keys = KEY_NAMES.map((name, key) => {
      const state = h('span', { class: 'muted' }, 'not learned');
      const send = h('button', { class: 'button', disabled: true, onclick: () => busy(send, () => app.link.request('sendKey', { key })) }, 'Send');
      const learn = h('button', { class: 'button ghost', onclick: () => busy(learn, async () => {
        prompt.hidden = false;
        let left = 15;
        const tell = () => (prompt.textContent = `Point your fan remote at ${receiver} and press "${name}" (${left}s)`);
        tell();
        const timer = setInterval(() => { left = Math.max(0, left - 1); tell(); }, 1000);
        try {
          await app.link.request('learn', { key }, 25000);
          toast(`Learned "${name}"`, 'ok');
        } finally {
          clearInterval(timer);
          prompt.hidden = true;
        }
      }) }, 'Learn');
      const card = h('div', { class: 'card key-card' }, h('strong', {}, name), state, h('div', { class: 'toolbar' }, learn, send));
      return { card, state, send };
    });

    const remoteSection = h('div', {},
      h('p', { class: 'muted' }, 'Learn only the keys your remote has. Remote and BLDC fans stay on full mains; speed goes by remote.'),
      prompt, h('div', { class: 'keys' }, keys.map((k) => k.card)));

    root.append(h('section', { class: 'card' }, h('h2', {}, 'What kind of fan is it?'), kind, levelsRow, ipRow), remoteSection);

    this.update = (s) => {
      if (!s) return;
      kind.select(s.kind);
      const usesKeys = s.kind === 'ir' || s.kind === 'rf';
      remoteSection.classList.toggle('inactive', !usesKeys);
      levelsRow.hidden = !(isFinal && usesKeys);
      if (document.activeElement !== levels) levels.value = String(s.remoteLevels ?? 4);
      ipRow.hidden = s.kind !== 'atomberg';
      if (document.activeElement !== ip) ip.value = s.atombergIp ?? '';
      keys.forEach((k, i) => {
        const learned = !!(s.learned & (1 << i));
        k.state.textContent = learned ? '✓ learned' : 'not learned';
        k.card.classList.toggle('learned', learned);
        if (!k.send.classList.contains('busy')) k.send.disabled = !learned;
      });
    };
    this.update(app.status);
  },
};
