import { h, busy, toast, segmented } from '../ui.js';
import { KEY_NAMES } from '../link.js';

export default {
  id: 'remote',
  title: 'Fan & remote',

  render(root, app) {
    const kind = segmented([['ordinary', 'Ordinary fan (relays + regulator)'], ['ir', 'Remote fan / BLDC (infrared)']], (value) => {
      if (value === app.status?.kind) return;
      app.link.request('set', { kind: value }).then(() => toast('Fan type saved'), (e) => toast(e.message, 'error'));
    });

    const prompt = h('p', { class: 'prompt', hidden: true });
    const keys = KEY_NAMES.map((name, key) => {
      const state = h('span', { class: 'muted' }, 'not learned');
      const send = h('button', { class: 'button', disabled: true, onclick: () => busy(send, () => app.link.request('sendKey', { key })) }, 'Send');
      const learn = h('button', { class: 'button ghost', onclick: () => busy(learn, async () => {
        prompt.hidden = false;
        let left = 15;
        const tell = () => (prompt.textContent = `Point your fan remote at the knob's IR receiver and press "${name}" (${left}s)`);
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
      h('p', { class: 'muted' }, 'Learn only the keys your remote has. Atomberg and other BLDC fans stay on full mains; the knob only sends infrared.'),
      prompt, h('div', { class: 'keys' }, keys.map((k) => k.card)));

    root.append(h('section', { class: 'card' }, h('h2', {}, 'What kind of fan is it?'), kind), remoteSection);

    this.update = (s) => {
      if (!s) return;
      kind.select(s.kind);
      remoteSection.classList.toggle('inactive', s.kind !== 'ir');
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
