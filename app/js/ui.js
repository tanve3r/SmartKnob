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

// Small DOM helpers. Device strings (like Wi-Fi names) only ever become text nodes, never HTML.

export function h(tag, attrs = {}, ...children) {
  const element = document.createElement(tag);
  for (const [key, value] of Object.entries(attrs)) {
    if (key.startsWith('on')) element.addEventListener(key.slice(2), value);
    else if (key === 'class') element.className = value;
    else if (key in element && key !== 'list') element[key] = value;
    else element.setAttribute(key, value);
  }
  element.append(...children.flat().filter((child) => child !== null && child !== false && child !== undefined));
  return element;
}

const PATHS = {
  dashboard: 'M3 13h8V3H3zm0 8h8v-6H3zm10 0h8V11h-8zm0-18v6h8V3z',
  automation: 'M12 2a10 10 0 100 20 10 10 0 000-20zm1 10.6l4 2.3-1 1.7-5-3V6h2z',
  wifi: 'M12 20a2 2 0 100-4 2 2 0 000 4zm-4.2-5.3l1.4 1.4a4 4 0 015.6 0l1.4-1.4a6 6 0 00-8.4 0zM4.3 11.2l1.4 1.4a9 9 0 0112.6 0l1.4-1.4a11 11 0 00-15.4 0zM.8 7.7l1.4 1.4a14 14 0 0119.6 0l1.4-1.4a16 16 0 00-22.4 0z',
  firmware: 'M11 3h2v9.2l3.3-3.3 1.4 1.4L12 16l-5.7-5.7 1.4-1.4 3.3 3.3zM4 18h16v3H4z',
  remote: 'M8 2h8a2 2 0 012 2v16a2 2 0 01-2 2H8a2 2 0 01-2-2V4a2 2 0 012-2zm4 3a2 2 0 100 4 2 2 0 000-4zm-3 7v2h2v-2zm4 0v2h2v-2zm-4 4v2h2v-2zm4 0v2h2v-2z',
  settings: 'M19.4 13a7.6 7.6 0 000-2l2.1-1.6-2-3.5-2.5 1a7.6 7.6 0 00-1.7-1L15 3.3h-4l-.4 2.6a7.6 7.6 0 00-1.7 1l-2.5-1-2 3.5L6.6 11a7.6 7.6 0 000 2l-2.1 1.6 2 3.5 2.5-1a7.6 7.6 0 001.7 1l.4 2.6h4l.4-2.6a7.6 7.6 0 001.7-1l2.5 1 2-3.5zM13 15.5a3.5 3.5 0 110-7 3.5 3.5 0 010 7z',
  bluetooth: 'M11 2l6 5.5L13.5 12l3.5 4.5L11 22v-7.6L7.4 18 6 16.6 10.6 12 6 7.4 7.4 6 11 9.6zm2 4v3.6L14.8 8zm0 8.4V18l1.8-1.6z',
  fan: 'M12 10.2a1.8 1.8 0 100 3.6 1.8 1.8 0 000-3.6zM12 9.4C9.5 7 9.5 3 13 2.5S17 6 13.6 10a2.6 2.6 0 00-1.6-.6zM14.5 12.6c3.4-.9 7.4 1.7 5.9 5S15.300 19 13.4 14.100a2.600 2.600 0 001.100-1.500zM9.800 13.500c-.900 3.400-5.100 5.600-7.200 2.700s1.200-5.800 6.400-5a2.600 2.600 0 00.800 2.300z',
};

export function icon(name, size = 20) {
  const svg = document.createElementNS('http://www.w3.org/2000/svg', 'svg');
  svg.setAttribute('viewBox', '0 0 24 24');
  svg.setAttribute('width', size);
  svg.setAttribute('height', size);
  svg.setAttribute('class', `icon icon-${name}`);
  svg.setAttribute('aria-hidden', 'true');
  const path = document.createElementNS('http://www.w3.org/2000/svg', 'path');
  path.setAttribute('d', PATHS[name]);
  svg.append(path);
  return svg;
}

export function svg(tag, attrs = {}, ...children) {
  const element = document.createElementNS('http://www.w3.org/2000/svg', tag);
  for (const [key, value] of Object.entries(attrs)) element.setAttribute(key, value);
  element.append(...children.filter(Boolean));
  return element;
}

export function toast(message, kind = 'info') {
  const item = h('div', { class: `toast ${kind}` }, message);
  document.getElementById('toasts').append(item);
  setTimeout(() => item.remove(), kind === 'error' ? 7000 : 3500);
}

// Disables a button while its action runs and shows any error.
export async function busy(button, action) {
  button.disabled = true;
  button.classList.add('busy');
  try {
    return await action();
  } catch (error) {
    if (error.name !== 'AbortError') toast(error.message, 'error');
  } finally {
    button.disabled = false;
    button.classList.remove('busy');
  }
}

export function segmented(options, onSelect) {
  const buttons = options.map(([value, label]) =>
    h('button', { type: 'button', 'data-value': value, onclick: () => onSelect(value) }, label));
  const element = h('div', { class: 'segmented' }, buttons);
  element.select = (value) => {
    for (const button of buttons) button.classList.toggle('active', button.dataset.value === String(value));
  };
  return element;
}

export function toggle(label, onChange) {
  const input = h('input', { type: 'checkbox', onchange: () => onChange(input.checked) });
  const element = h('label', { class: 'toggle' }, input, h('span', { class: 'slider' }), h('span', {}, label));
  element.input = input;
  return element;
}

export const bytesText = (n) => (n > 1 << 20 ? `${(n / (1 << 20)).toFixed(2)} MB` : `${Math.round(n / 1024)} KB`);
