import { h, busy, toast, bytesText } from '../ui.js';
import { PROJECT, parseImage, sampleImage, updateOverBluetooth, updateOverWifi } from '../firmware.js';

export default {
  id: 'firmware',
  title: 'Firmware update',

  render(root, app) {
    const installed = h('p', { class: 'muted' });
    const showInstalled = () => {
      const info = app.info;
      installed.textContent = info ? `Version ${info.version} · built ${info.built} · ESP-IDF ${info.idf} · ${info.mac}` : 'unknown';
    };

    const details = h('div', { class: 'file-details muted' }, 'No file chosen.');
    let image = null;

    const choose = async (buffer, name) => {
      image = null;
      start.disabled = true;
      try {
        const parsed = parseImage(buffer);
        const problems = parsed.project !== PROJECT ? `This file belongs to another project ("${parsed.project}").` : '';
        details.replaceChildren(...[
          h('strong', {}, name),
          h('span', {}, `Version ${parsed.version} · ${bytesText(parsed.size)} · built ${parsed.built}`),
          problems ? h('span', { class: 'bad-text' }, problems) : null,
          parsed.version === app.info?.version ? h('span', { class: 'warn-text' }, 'Same version as installed.') : null,
        ].filter(Boolean));
        if (!problems) {
          image = { buffer, ...parsed };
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
    h('span', { class: 'muted' }, 'prototype\\firmware\\build\\smartknob_poc.bin'));

    const method = (value, label, note) => {
      const radio = h('input', { type: 'radio', name: 'method', value, checked: value === 'ble' });
      return { radio, element: h('label', { class: 'method' }, radio, h('span', {}, h('strong', {}, label), h('span', { class: 'muted' }, note))) };
    };
    const ble = method('ble', 'Bluetooth', 'Works anywhere near the knob. About 1–2 minutes.');
    const wifi = method('wifi', 'Wi-Fi', 'Faster. Laptop and knob must be on the same network.');

    const bar = h('div', { class: 'progress' }, h('div'));
    const progressText = h('p', { class: 'muted' });
    let running = null;

    const start = h('button', { class: 'button primary', disabled: true, onclick: () => busy(start, async () => {
      const upload = wifi.radio.checked ? updateOverWifi : updateOverBluetooth;
      running = new AbortController();
      cancel.hidden = false;
      progress.hidden = false;
      app.setUpdating(true);
      const began = Date.now();
      try {
        await upload(app.link, image.buffer, (sent) => {
          const fraction = sent / image.size;
          const seconds = (Date.now() - began) / 1000;
          bar.firstChild.style.width = `${(fraction * 100).toFixed(1)}%`;
          progressText.textContent = `${Math.floor(fraction * 100)}% · ${bytesText(sent)} of ${bytesText(image.size)}`
            + (seconds > 2 ? ` · about ${Math.ceil((seconds / fraction) * (1 - fraction))} s left` : '');
        }, running.signal);
        cancel.hidden = true;
        progressText.textContent = 'Installed. The knob is restarting…';
        const version = await app.awaitRestart();
        progressText.textContent = version === image.version
          ? `Done: the knob now runs version ${version}.`
          : `The knob came back with version ${version}. The new firmware was rolled back.`;
        toast(progressText.textContent, version === image.version ? 'ok' : 'error');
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
    }) }, 'Update knob');
    const cancel = h('button', { class: 'button ghost danger', hidden: true, onclick: () => running?.abort() }, 'Cancel');
    const progress = h('div', { hidden: true }, bar, progressText);
    const sample = app.demo
      ? h('button', { class: 'button ghost', onclick: () => choose(sampleImage(), 'demo-sample.bin') }, 'Use a sample file (demo)')
      : null;

    root.append(
      h('section', { class: 'card' }, h('h2', {}, 'Installed firmware'), installed),
      h('section', { class: 'card' }, h('h2', {}, 'New firmware'), drop, input, details, sample),
      h('section', { class: 'card' }, h('h2', {}, 'Send it'), h('div', { class: 'methods' }, ble.element, wifi.element),
        h('div', { class: 'toolbar' }, start, cancel), progress,
        h('p', { class: 'muted' }, 'Safe to try: the knob keeps the old firmware until the new one is verified, and rolls back if it fails to start.')));

    this.update = (s) => {
      const online = s?.wifi.state === 'connected';
      wifi.radio.disabled = !online;
      wifi.element.classList.toggle('disabled', !online);
      if (!online && wifi.radio.checked && !running) ble.radio.checked = true;
    };
    this.update(app.status);
    showInstalled();
  },
};
