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

// Request/reply protocol over a transport (Bluetooth or the demo simulator). See ../README.md.

export const SERVICE = '5b4b0000-7a1e-4c3b-9e8a-1f2d3c4b5a69';
export const CHARACTERISTICS = {
  status: '5b4b0001-7a1e-4c3b-9e8a-1f2d3c4b5a69',
  command: '5b4b0002-7a1e-4c3b-9e8a-1f2d3c4b5a69',
  events: '5b4b0003-7a1e-4c3b-9e8a-1f2d3c4b5a69',
  ota: '5b4b0004-7a1e-4c3b-9e8a-1f2d3c4b5a69',
};
export const MAX_WRITE = 512;
export const KEY_NAMES = ['Power', 'On', 'Off', 'Speed +', 'Speed -', 'Speed 1', 'Speed 2', 'Speed 3',
  'Speed 4', 'Speed 5', 'Speed 6'];

// Notifications are split into pieces; the first byte is 1 on the last piece.
export class Reassembler {
  constructor(onMessage) {
    this.onMessage = onMessage;
    this.parts = [];
  }

  push(bytes) {
    if (!bytes.length) return;
    this.parts.push(bytes.slice(1));
    if (bytes[0] !== 1) return;
    const all = new Uint8Array(this.parts.reduce((n, p) => n + p.length, 0));
    this.parts.reduce((offset, p) => {
      all.set(p, offset);
      return offset + p.length;
    }, 0);
    this.parts = [];
    let message;
    try {
      message = JSON.parse(new TextDecoder().decode(all));
    } catch {
      return; // a piece was lost; the next message starts cleanly
    }
    this.onMessage(message);
  }

  reset() {
    this.parts = [];
  }
}

export class Link extends EventTarget {
  constructor(transport) {
    super();
    this.transport = transport;
    this.pending = new Map();
    this.nextId = 1;
    const status = new Reassembler((message) => this.emit('status', message));
    const events = new Reassembler((message) => this.receive(message));
    transport.onStatus = (bytes) => status.push(bytes);
    transport.onEvent = (bytes) => events.push(bytes);
    transport.onDisconnect = () => {
      status.reset();
      events.reset();
      for (const id of [...this.pending.keys()]) this.settle(id, new Error('Disconnected'));
      this.emit('disconnect');
    };
  }

  emit(type, detail) {
    this.dispatchEvent(new CustomEvent(type, { detail }));
  }

  receive(message) {
    if (message.event) {
      this.emit('event', message);
      return;
    }
    if (message.ok) this.settle(message.id, null, message);
    else this.settle(message.id, new Error(message.error || 'The knob refused the command'));
  }

  settle(id, error, value) {
    const waiting = this.pending.get(id);
    if (!waiting) return;
    this.pending.delete(id);
    clearTimeout(waiting.timer);
    if (error) waiting.reject(error);
    else waiting.resolve(value);
  }

  async request(cmd, params = {}, timeout = 10000) {
    const id = this.nextId++;
    const bytes = new TextEncoder().encode(JSON.stringify({ id, cmd, ...params }));
    if (bytes.length > MAX_WRITE) throw new Error('Command too long');
    const reply = new Promise((resolve, reject) => {
      const timer = setTimeout(() => this.settle(id, new Error(`The knob did not answer "${cmd}"`)), timeout);
      this.pending.set(id, { resolve, reject, timer });
    });
    reply.catch(() => {}); // the caller still gets the error from the returned promise
    this.emit('log', { cmd });
    try {
      await this.transport.writeCommand(bytes);
    } catch (error) {
      this.settle(id, error);
    }
    return reply;
  }
}
