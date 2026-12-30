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

import { h, busy, toast } from '../ui.js';

export default {
  id: 'settings',
  title: 'Settings',

  render(root, app) {
    const time = h('p', { class: 'muted' }, '–');
    const sync = h('button', { class: 'button', onclick: () => busy(sync, async () => {
      await app.hello();
      toast('Knob clock set from this laptop', 'ok');
    }) }, 'Set clock from laptop');

    const restart = h('button', { class: 'button', onclick: () => busy(restart, async () => {
      await app.link.request('reboot');
      toast('Restarting…');
    }) }, 'Restart knob');

    const clear = h('button', { class: 'button ghost danger', onclick: () => {
      app.history.clear();
      toast('Chart history cleared');
    } }, 'Clear chart history');

    const info = app.info || {};
    const log = h('pre', { class: 'log' });

    const podState = h('p', { class: 'muted' }, '–');
    const pair = h('button', { class: 'button', onclick: () => busy(pair, async () => {
      await app.link.request('pairPod');
      toast('Now hold the BOOT button on the room pod for 3 seconds (within 60 s)');
    }) }, 'Pair room pod');
    const podCard = info.project === 'smartknob_dial'
      ? h('section', { class: 'card' }, h('h2', {}, 'Room pod'), podState, pair)
      : null;

    root.append(...[
      h('section', { class: 'card' }, h('h2', {}, 'Clock'), time, sync,
        h('p', { class: 'muted' }, 'Schedules use the knob clock. It is set on connect and kept by the clock chip; with Wi-Fi it also syncs from the internet.')),
      podCard,
      h('section', { class: 'card' }, h('h2', {}, 'Device'),
        h('dl', {}, [['Name', app.link.transport.name], ['Version', info.version], ['Bluetooth address', info.mac], ['ESP-IDF', info.idf]]
          .flatMap(([k, v]) => [h('dt', {}, k), h('dd', {}, v || '–')])),
        h('div', { class: 'toolbar' }, restart, clear)),
      h('section', { class: 'card' }, h('h2', {}, 'Activity'), log)].filter(Boolean));

    this.update = (s) => {
      time.textContent = s?.time ? `Knob time: ${s.time}` : 'The knob does not know the time yet.';
      const pod = s?.pod;
      if (pod) {
        podState.textContent = pod.pairing ? 'Waiting for the pod…'
          : !pod.paired ? 'No room pod paired.'
            : `Paired · ${pod.online ? 'online' : 'offline'}${pod.version ? ` · version ${pod.version}` : ''}`;
      }
      const text = app.log.join('\n') || 'Nothing yet.';
      if (log.textContent !== text) log.textContent = text;
    };
    this.update(app.status);
  },
};
