// ============================================================
// serial.js — gerenciamento da Web Serial API (460.800 baud)
// ============================================================

export const SERIAL_BAUD = 460800;

export class SerialManager extends EventTarget {
  constructor() {
    super();
    this._port        = null;
    this._reader      = null;
    this._writer      = null;
    this._keepReading = false;
    this._lineBuffer  = '';
    this._decoder     = new TextDecoder();
    this._encoder     = new TextEncoder();
  }

  get connected() { return this._writer !== null; }

  async connect() {
    if (!navigator.serial) throw new Error('Web Serial API não suportada neste navegador.');

    this._port = await navigator.serial.requestPort();
    await this._port.open({ baudRate: SERIAL_BAUD });

    this._writer      = this._port.writable.getWriter();
    this._keepReading = true;
    this._lineBuffer  = '';

    this._readLoop();
    await this.sendJson({ cmd: 'ping' });
  }

  async disconnect() {
    this._keepReading = false;

    if (this._reader) {
      try { await this._reader.cancel(); } catch (_) {}
      this._reader = null;
    }

    if (this._writer) {
      try { await this._writer.releaseLock(); } catch (_) {}
      this._writer = null;
    }

    if (this._port) {
      try { await this._port.close(); } catch (_) {}
      this._port = null;
    }

    this.dispatchEvent(new CustomEvent('disconnected'));
  }

  async sendJson(obj) {
    if (!this._writer) throw new Error('Porta serial não está aberta.');
    const data = this._encoder.encode('\n' + JSON.stringify(obj) + '\n');
    await this._writer.write(data);
  }

  async sendRaw(str) {
    if (!this._writer) throw new Error('Porta serial não está aberta.');
    const data = this._encoder.encode(str + '\n');
    await this._writer.write(data);
  }

  getPortInfo() {
    return this._port?.getInfo() ?? {};
  }

  async _readLoop() {
    while (this._port?.readable && this._keepReading) {
      this._reader = this._port.readable.getReader();
      try {
        while (true) {
          const { value, done } = await this._reader.read();
          if (done) break;
          if (value) this._processChunk(value);
        }
      } catch (_) {
      } finally {
        this._reader.releaseLock();
        this._reader = null;
      }
    }

    if (this._writer) await this.disconnect();
  }

  _processChunk(chunk) {
    this._lineBuffer += this._decoder.decode(chunk, { stream: true });
    const lines = this._lineBuffer.split('\n');
    this._lineBuffer = lines.pop();

    for (const raw of lines) {
      const line = raw.trim().replace(/\r$/, '');
      if (!line) continue;
      this.dispatchEvent(new CustomEvent('line', { detail: line }));
    }
  }
}
