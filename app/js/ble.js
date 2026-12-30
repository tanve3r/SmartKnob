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

// Web Bluetooth transport (Edge or Chrome on the laptop).
import { SERVICE, CHARACTERISTICS } from './link.js';

export class BleTransport {
  constructor() {
    this.device = null;
    this.chars = {};
    this.queue = Promise.resolve();
    this.onStatus = this.onEvent = this.onDisconnect = () => {};
    this.lost = () => this.onDisconnect();
  }

  get name() {
    return this.device?.name || 'SmartKnob';
  }

  // Opens the browser's device picker the first time; later calls reconnect to the same knob.
  async connect() {
    if (!this.device) {
      this.device = await navigator.bluetooth.requestDevice({
        filters: [{ services: [SERVICE] }, { namePrefix: 'SmartKnob' }],
        optionalServices: [SERVICE],
      });
    }
    this.device.addEventListener('gattserverdisconnected', this.lost); // adding twice is ignored
    const server = await this.device.gatt.connect();
    const service = await server.getPrimaryService(SERVICE);
    for (const [key, uuid] of Object.entries(CHARACTERISTICS)) {
      this.chars[key] = await service.getCharacteristic(uuid);
    }
    for (const [key, deliver] of [['status', (b) => this.onStatus(b)], ['events', (b) => this.onEvent(b)]]) {
      this.chars[key].oncharacteristicvaluechanged = ({ target }) => {
        const { buffer, byteOffset, byteLength } = target.value;
        deliver(new Uint8Array(buffer, byteOffset, byteLength).slice());
      };
      await this.chars[key].startNotifications();
    }
  }

  disconnect() {
    this.device?.removeEventListener('gattserverdisconnected', this.lost);
    this.device?.gatt.disconnect();
  }

  // Only one GATT operation may run at a time.
  write(characteristic, bytes) {
    const run = this.queue.then(() => this.chars[characteristic].writeValueWithResponse(bytes));
    this.queue = run.catch(() => {});
    return run;
  }

  writeCommand(bytes) {
    return this.write('command', bytes);
  }

  writeOta(bytes) {
    return this.write('ota', bytes);
  }
}
