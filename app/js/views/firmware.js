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

import { h, busy, toast, bytesText } from '../ui.js';
import { PROJECTS, parseImage, sampleImage, updateOverBluetooth, updateOverWifi } from '../firmware.js';

// The final knob also passes firmware on to its room pod.
const accepted = (info) => (info?.project === 'smartknob_dial' ? ['smartknob_dial', 'smartknob_pod']
  : [info?.project || 'smartknob_poc']);

export default {
  id: 'firmware',
  title: 'Firmware update',

  render(root, app) {
    const isFinal = app.info?.project === 'smartknob_dial';
    const installed = h('p', { class: 'muted' });
    const podInstalled = h('p', { class: 'muted', hidden: !isFinal });
    const showInstalled = () => {
      const info = app.info;
      installed.textContent = info ? `Knob: version ${info.version} · built ${info.built} · ESP-IDF ${info.idf} · ${info.mac}` : 'unknown';
      const pod = app.status?.pod;
      podInstalled.textContent = `Room pod: ${!pod ? 'waiting for data' : !pod.paired ? 'not paired'
        : `${pod.version ? `version ${pod.version}` : 'version not reported yet'} · ${pod.online ? 'online' : 'offline'}`}`;
    };

    const details = h('div', { class: 'file-details muted' }, 'No file chosen.');
    let image = null;
    let podWatcher = null;

    const choose = async (buffer, name) => {
      image = null;
      start.disabled = true;
      try {
        const parsed = parseImage(buffer);
        const forPod = parsed.project === 'smartknob_pod';
        const problems = accepted(app.info).includes(parsed.project) ? ''
          : `This file belongs to another project ("${parsed.project}").`;
        const current = forPod ? app.status?.pod?.version : app.info?.version;
        details.replaceChildren(...[
          h('strong', {}, name),
          h('span', {}, `${PROJECTS[parsed.project]?.name || parsed.project} · version ${parsed.version} · ${bytesText(parsed.size)} · built ${parsed.built}`),
          problems ? h('span', { class: 'bad-text' }, problems) : null,
          parsed.version === current ? h('span', { class: 'warn-text' }, 'Same version as installed.') : null,
        ].filter(Boolean));
        if (!problems) {
          image = { buffer, target: forPod ? 'pod' : 'knob', ...parsed };
          start.disabled = running !== null;
        }
      } catch (error) {
        details.replaceChildren(h('span', { class: 'bad-text' }, error.message));
      }
    };

    const input = h('input', { type: 'file', accept: '.bin', hidden: true, onchange: async () => {
      const file = input.files[0];
      if (file) await choose(await file.arrayBuffer(), file.name);
      input.value = '';
    } });
    const drop = h('div', { class: 'drop', tabIndex: 0, role: 'button',
      onclick: () => input.click(),
      onkeydown: (e) => (e.key === 'Enter' || e.key === ' ') && input.click(),
      ondragover: (e) => { e.preventDefault(); drop.classList.add('over'); },
      ondragleave: () => drop.classList.remove('over'),
      ondrop: async (e) => {
        e.preventDefault();
        drop.classList.remove('over');
        const file = e.dataTransfer.files[0];
        if (file) await choose(await file.arrayBuffer(), file.name);
      } },
    h('strong', {}, 'Drop the firmware .bin here or click to choose'),
    h('span', { class: 'muted' }, isFinal
      ? 'firmware\\dial\\build\\smartknob_dial.bin  or  firmware\\room_pod\\build\\smartknob_pod.bin'
      : 'prototype\\firmware\\build\\smartknob_poc.bin'));

    const method = (value, label, note) => {
      const radio = h('input', { type: 'radio', name: 'method', value, checked: value === 'ble' });
      return { radio, element: h('label', { class: 'method' }, radio, h('span', {}, h('strong', {}, label), h('span', { class: 'muted' }, note))) };
    };
    const ble = method('ble', 'Bluetooth', 'Works anywhere near the knob. About 1–2 minutes.');
    const wifi = method('wifi', 'Wi-Fi', 'Faster. Laptop and knob must be on the same network.');

    const bar = h('div', { class: 'progress' }, h('div'));
    const progressText = h('p', { class: 'muted' });
    let running = null;

    const showProgress = (what, sent, size, began) => {
      const fraction = size ? sent / size : 0;
      const seconds = (Date.now() - began) / 1000;
      bar.firstChild.style.width = `${(fraction * 100).toFixed(1)}%`;
      progressText.textContent = `${what}: ${Math.floor(fraction * 100)}% · ${bytesText(sent)} of ${bytesText(size)}`
        + (seconds > 2 && fraction > 0 ? ` · about ${Math.ceil((seconds / fraction) * (1 - fraction))} s left` : '');
    };

    // The knob sends a stored image to the pod and reports how that goes in its status.
    const awaitPod = () => new Promise((resolve, reject) => {
      const began = Date.now();
      const finish = (error) => {
        clearTimeout(timer);
        podWatcher = null;
        if (error) reject(new Error(error));
        else resolve();
      };
      const timer = setTimeout(() => finish('The knob did not report the result.'), 480000);
      podWatcher = (pod) => {
        const { state, sent, size, error } = pod.ota;
        if (state === 'sending') showProgress('Knob to room pod', sent, size, began);
        else if (state === 'restarting') progressText.textContent = 'Installed. The room pod is restarting…';
        else if (state === 'done') finish();
        else if (state === 'failed') finish(error);
        else if (Date.now() - began > 15000) finish('The knob did not start sending to the pod.');
      };
    });

    const start = h('button', { class: 'button primary', disabled: true, onclick: () => busy(start, async () => {
      const upload = wifi.radio.checked ? updateOverWifi : updateOverBluetooth;
      const { buffer, size, target, version } = image;
      running = new AbortController();
      cancel.hidden = false;
      progress.hidden = false;
      app.setUpdating(true);
      const began = Date.now();
      try {
        await upload(app.link, buffer, (sent) => showProgress(target === 'pod' ? 'Laptop to knob' : 'Sending', sent, size, began),
          running.signal, target);
        cancel.hidden = true;
        if (target === 'pod') {
          progressText.textContent = 'The knob has the file and is sending it to the room pod…';
          await awaitPod();
          progressText.textContent = `Done: the room pod now runs version ${version}.`;
          toast(progressText.textContent, 'ok');
        } else {
          progressText.textContent = 'Installed. The knob is restarting…';
          const now = await app.awaitRestart();
          progressText.textContent = now === version
            ? `Done: the knob now runs version ${now}.`
            : `The knob came back with version ${now}. The new firmware was rolled back.`;
          toast(progressText.textContent, now === version ? 'ok' : 'error');
        }
        showInstalled();
      } catch (error) {
        progressText.textContent = error.name === 'AbortError' ? 'Update cancelled. The old firmware is still installed.'
          : `Update failed: ${error.message}`;
        throw error;
      } finally {
        app.setUpdating(false);
        running = null;
        cancel.hidden = true;
      }
    }) }, 'Install');
    const cancel = h('button', { class: 'button ghost danger', hidden: true, onclick: () => running?.abort() }, 'Cancel');
    const progress = h('div', { hidden: true }, bar, progressText);
    const sample = (project, label) => h('button', { class: 'button ghost',
      onclick: () => choose(sampleImage(project), `demo-${project}.bin`) }, label);
    const samples = app.demo
      ? h('div', { class: 'toolbar' }, sample('smartknob_dial', 'Sample knob file (demo)'), sample('smartknob_pod', 'Sample pod file (demo)'))
      : null;

    root.append(
      h('section', { class: 'card' }, h('h2', {}, 'Installed firmware'), installed, podInstalled),
      h('section', { class: 'card' }, h('h2', {}, 'New firmware'), drop, input, details, samples),
      h('section', { class: 'card' }, h('h2', {}, 'Send it'), h('div', { class: 'methods' }, ble.element, wifi.element),
        h('div', { class: 'toolbar' }, start, cancel), progress,
        h('p', { class: 'muted' }, 'Safe to try: the old firmware is kept until the new one is verified, and comes back if it fails to start.')));

    this.update = (s) => {
      const online = s?.wifi.state === 'connected';
      wifi.radio.disabled = !online;
      wifi.element.classList.toggle('disabled', !online);
      if (!online && wifi.radio.checked && !running) ble.radio.checked = true;
      if (s?.pod) podWatcher?.(s.pod);
      showInstalled();
    };
    this.update(app.status);
  },
};
