// Reads an ESP32 app image and sends it to the knob over Bluetooth or Wi-Fi.

export const PROJECT = 'smartknob_poc';
const CHIP_ESP32S3 = 9;
const BLE_CHUNK = 500;

export function parseImage(buffer) {
  const view = new DataView(buffer);
  if (buffer.byteLength < 288 || view.getUint8(0) !== 0xe9) throw new Error('This is not an ESP32 firmware file.');
  if (view.getUint16(12, true) !== CHIP_ESP32S3) throw new Error('This firmware is for a different chip (need ESP32-S3).');
  if (view.getUint32(32, true) !== 0xabcd5432) {
    throw new Error('No app description. Pick smartknob_poc.bin, not the bootloader or partition table.');
  }
  const text = (offset, length) => {
    const bytes = new Uint8Array(buffer, offset, length);
    const end = bytes.indexOf(0);
    return new TextDecoder().decode(end < 0 ? bytes : bytes.subarray(0, end));
  };
  return {
    version: text(48, 32),
    project: text(80, 32),
    built: `${text(128, 16)} ${text(112, 16)}`,
    idf: text(144, 32),
    size: buffer.byteLength,
  };
}

// A fake image with a valid header, so demo mode can be tried without building firmware.
export function sampleImage(version = '1.2.0', size = 200 * 1024) {
  const bytes = new Uint8Array(size);
  const view = new DataView(bytes.buffer);
  const text = (offset, value) => bytes.set(new TextEncoder().encode(value), offset);
  view.setUint8(0, 0xe9);
  view.setUint16(12, CHIP_ESP32S3, true);
  view.setUint32(32, 0xabcd5432, true);
  text(48, version);
  text(80, PROJECT);
  text(112, '12:00:00');
  text(128, 'Jan  1 2026');
  text(144, 'v6.0');
  return bytes.buffer;
}

export async function updateOverBluetooth(link, buffer, onProgress, signal) {
  await link.request('otaBegin', { size: buffer.byteLength }, 20000);
  let failure = null;
  const listen = ({ detail }) => {
    if (detail.event === 'otaError') failure = detail.error;
  };
  link.addEventListener('event', listen);
  try {
    for (let sent = 0; sent < buffer.byteLength; sent += BLE_CHUNK) {
      signal.throwIfAborted();
      const chunk = new Uint8Array(buffer, sent, Math.min(BLE_CHUNK, buffer.byteLength - sent));
      try {
        await link.transport.writeOta(chunk);
      } catch (error) {
        throw new Error(failure || error.message);
      }
      onProgress(sent + chunk.length);
    }
    signal.throwIfAborted();
    await link.request('otaEnd', {}, 30000);
  } catch (error) {
    link.request('otaAbort').catch(() => {});
    throw error;
  } finally {
    link.removeEventListener('event', listen);
  }
}

export async function updateOverWifi(link, buffer, onProgress, signal) {
  const { url, token } = await link.request('otaToken');
  if (link.transport.uploadHttp) {
    await link.transport.uploadHttp(buffer, onProgress, signal);
    return;
  }
  // XMLHttpRequest because fetch() cannot report upload progress.
  await new Promise((resolve, reject) => {
    const request = new XMLHttpRequest();
    request.open('POST', url);
    request.setRequestHeader('X-OTA-Token', token);
    request.setRequestHeader('Content-Type', 'application/octet-stream');
    request.upload.onprogress = (e) => onProgress(e.loaded);
    request.onload = () =>
      request.status === 200 ? resolve() : reject(new Error(request.responseText || `HTTP ${request.status}`));
    request.onerror = () => reject(new Error(`Could not reach ${url}. Is the laptop on the same Wi-Fi?`));
    request.onabort = () => reject(new DOMException('Cancelled', 'AbortError'));
    signal.addEventListener('abort', () => request.abort(), { once: true });
    request.send(buffer);
  });
}
