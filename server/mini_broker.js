'use strict';
// mini_broker.js - broker MQTT 3.1.1 minimo (QoS 0) so para TESTAR no PC, sem instalar nada.
// Uso: node mini_broker.js [porta]    (padrao 1883)
const net = require('net');
const PORT = parseInt(process.argv[2] || process.env.PORT || '1883', 10);
const clients = new Set();

function enc(len) { const o = []; do { let b = len % 128; len = Math.floor(len / 128); if (len) b |= 128; o.push(b); } while (len); return Buffer.from(o); }
function str(buf, o) { const n = buf.readUInt16BE(o); return [buf.toString('utf8', o + 2, o + 2 + n), o + 2 + n]; }
function match(filter, topic) {
  const f = filter.split('/'), t = topic.split('/');
  for (let i = 0; i < f.length; i++) {
    if (f[i] === '#') return true;
    if (i >= t.length) return false;
    if (f[i] !== '+' && f[i] !== t[i]) return false;
  }
  return f.length === t.length;
}

const server = net.createServer(sock => {
  const c = { sock, subs: new Set(), buf: Buffer.alloc(0) };
  clients.add(c);
  sock.setNoDelay(true);
  sock.on('data', d => {
    c.buf = Buffer.concat([c.buf, d]);
    for (;;) {
      if (c.buf.length < 2) return;
      let len = 0, mul = 1, i = 1, ok = false;
      while (i < c.buf.length && i <= 4) { const b = c.buf[i++]; len += (b & 127) * mul; mul *= 128; if (!(b & 128)) { ok = true; break; } }
      if (!ok || c.buf.length < i + len) return;
      const type = c.buf[0] >> 4, body = c.buf.subarray(i, i + len), first = c.buf[0];
      c.buf = c.buf.subarray(i + len);
      if (type === 1) sock.write(Buffer.from([0x20, 2, 0, 0]));
      else if (type === 8) {
        const pid = body.subarray(0, 2); let o = 2; const rc = [];
        while (o < body.length) { const [t, n] = str(body, o); c.subs.add(t); rc.push(0); o = n + 1; }
        sock.write(Buffer.concat([Buffer.from([0x90]), enc(2 + rc.length), pid, Buffer.from(rc)]));
      } else if (type === 10) {
        const pid = body.subarray(0, 2); let o = 2;
        while (o < body.length) { const [t, n] = str(body, o); c.subs.delete(t); o = n; }
        sock.write(Buffer.concat([Buffer.from([0xB0, 2]), pid]));
      } else if (type === 3) {
        const [topic] = str(body, 0);
        const pkt = Buffer.concat([Buffer.from([0x30 | (first & 1)]), enc(body.length), body]);
        for (const o of clients) if (o !== c) for (const f of o.subs) if (match(f, topic)) { o.sock.write(pkt); break; }
      } else if (type === 12) sock.write(Buffer.from([0xD0, 0]));
      else if (type === 14) sock.end();
    }
  });
  sock.on('close', () => clients.delete(c));
  sock.on('error', () => sock.destroy());
});
server.listen(PORT, '127.0.0.1', () => console.log('mini broker MQTT na porta ' + PORT));
