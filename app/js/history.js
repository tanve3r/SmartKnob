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

// Readings kept on this laptop for the chart and CSV export.

const KEY = 'smartknob.history';
const EVERY_MS = 5000;
const LIMIT = 5000; // about 7 hours

export class History {
  constructor(persist) {
    this.persist = persist;
    this.samples = persist ? load() : [];
  }

  add(status, now = Date.now()) {
    const last = this.samples.at(-1);
    if (last && now - last.at < EVERY_MS) return;
    this.samples.push({ at: now, t: status.t ?? null, h: status.h ?? null, co2: status.co2 ?? null, speed: status.speed });
    if (this.samples.length > LIMIT) this.samples.shift();
    if (this.persist && this.samples.length % 6 === 0) this.save();
  }

  save() {
    try {
      localStorage.setItem(KEY, JSON.stringify(this.samples));
    } catch {
      // storage full or blocked: keep the history in memory only
    }
  }

  clear() {
    this.samples = [];
    if (this.persist) this.save();
  }

  csv() {
    const rows = this.samples.map((s) =>
      [new Date(s.at).toISOString(), s.t ?? '', s.h ?? '', s.co2 ?? '', s.speed].join(','));
    return ['time,temperature_c,humidity_pct,co2_ppm,fan_speed', ...rows].join('\r\n');
  }
}

function load() {
  try {
    const saved = JSON.parse(localStorage.getItem(KEY));
    return Array.isArray(saved) ? saved : [];
  } catch {
    return [];
  }
}
