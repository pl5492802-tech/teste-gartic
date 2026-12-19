'use strict';
// Teste automatico: sobe o servidor, conecta bots e confere o fluxo completo.
const net = require('net');
const { spawn } = require('child_process');
const path = require('path');

const PORT = 7790;
const srv = spawn('node', [path.join(__dirname, 'server.js')], { env: { ...process.env, PORT: String(PORT), MAX_PER_IP: '100' } });
srv.stdout.on('data', d => process.stdout.write('[srv] ' + d));
srv.stderr.on('data', d => process.stderr.write('[srv-err] ' + d));

let fails = 0;
function check(name, ok) { console.log((ok ? 'OK   ' : 'FALHA') + ' ' + name); if (!ok) fails++; }
const sleep = ms => new Promise(r => setTimeout(r, ms));

class Bot {
  constructor(nick) {
    this.nick = nick; this.buf = ''; this.log = []; this.room = null; this.word = null; this.rooms = [];
    this.code = null; this.sock = net.connect(PORT, '127.0.0.1');
    this.sock.setEncoding('utf8');
    this.sock.on('data', d => {
      this.buf += d;
      let i;
      while ((i = this.buf.indexOf('\n')) >= 0) {
        const f = this.buf.slice(0, i).split('\t'); this.buf = this.buf.slice(i + 1);
        this.log.push(f); this.on(f);
      }
    });
    this.sock.on('error', () => {});
  }
  on(f) {
    if (f[0] === 'JOINED') { this.room = f[1]; this.code = f[3]; }
    if (f[0] === 'WORD') this.word = f[1];
    if (f[0] === 'ROOMLIST') this.rooms = [];
    if (f[0] === 'ROOM') this.rooms.push(f.slice(1));
  }
  tx(...f) { this.sock.write(f.join('\t') + '\n'); }
  has(cmd) { return this.log.some(f => f[0] === cmd); }
  count(cmd) { return this.log.filter(f => f[0] === cmd).length; }
  close() { this.sock.destroy(); }
}

(async () => {
  await sleep(600);

  // 1) sala publica, 4 jogadores
  const a = new Bot('Ana'), b = new Bot('Beto'), c = new Bot('Caio'), d = new Bot('Duda');
  [a, b, c, d].forEach(x => x.tx('HELLO', x.nick));
  await sleep(200);
  check('WELCOME recebido', a.has('WELCOME'));
  a.tx('CREATE', 'Sala da Ana', '10', '0', '-');
  await sleep(200);
  check('criou sala', !!a.room);
  b.tx('LIST'); await sleep(200);
  check('sala aparece na lista', b.rooms.some(r => r[1] === 'Sala da Ana'));
  b.tx('JOIN', a.room, '-'); c.tx('JOIN', a.room, '-'); d.tx('JOIN', a.room, '-');
  await sleep(300);
  check('4 jogadores na sala', a.log.filter(f => f[0] === 'PLAYERS').pop()[1] === '4');
  a.tx('START'); await sleep(400);
  check('jogo iniciou (STATE draw)', a.log.some(f => f[0] === 'STATE' && f[1] === 'draw'));
  const bots = [a, b, c, d];
  const drawer = bots.find(x => x.word);
  check('so um desenhista recebeu WORD', bots.filter(x => x.word).length === 1);
  const guessers = bots.filter(x => x !== drawer);
  check('os outros receberam HINT', guessers.every(x => x.has('HINT')) && !drawer.has('HINT'));
  drawer.tx('STROKE', '10', '20', '30', '40', '3', '2');
  await sleep(150);
  check('traco chegou aos outros', guessers.every(x => x.has('STROKE')));
  guessers[0].tx('STROKE', '1', '1', '2', '2', '0', '0');
  await sleep(150);
  check('quem nao desenha nao consegue enviar traco', drawer.count('STROKE') === 0);
  guessers[0].tx('GUESS', 'palavraerrada'); await sleep(450);
  check('chute errado vira chat', guessers[1].has('CHAT'));
  guessers[0].tx('GUESS', drawer.word.toUpperCase()); await sleep(200);
  check('chute certo gera CORRECT', drawer.has('CORRECT'));
  guessers[0].tx('GUESS', 'segredo'); await sleep(450);
  check('quem acertou nao vaza chat para quem ainda nao acertou', !guessers[1].log.some(f => f[0] === 'CHAT' && f[2] === 'segredo'));
  guessers[1].tx('GUESS', drawer.word); await sleep(500);
  guessers[2].tx('GUESS', drawer.word); await sleep(300);
  check('todos acertaram -> ROUNDEND', drawer.has('ROUNDEND'));

  // 2) sala privada com codigo
  const e = new Bot('Edu'), f = new Bot('Fabi'), g = new Bot('Gui');
  [e, f, g].forEach(x => x.tx('HELLO', x.nick)); await sleep(200);
  e.tx('CREATE', 'Segredo', '4', '1', '-'); await sleep(200);
  check('sala privada tem codigo de 4 letras', /^[A-Z0-9]{4}$/.test(e.code || ''));
  f.tx('LIST'); await sleep(200);
  check('sala privada NAO aparece na lista', !f.rooms.some(r => r[1] === 'Segredo'));
  f.tx('JOINCODE', e.code.toLowerCase()); await sleep(200);
  check('entrou pelo codigo', !!f.room);
  g.tx('JOINCODE', 'ZZZZ'); await sleep(200);
  check('codigo errado e recusado', g.has('ERR') && !g.room);

  // 3) sala com senha
  const h = new Bot('Hugo'), i = new Bot('Iris'), j = new Bot('Joao');
  [h, i, j].forEach(x => x.tx('HELLO', x.nick)); await sleep(200);
  h.tx('CREATE', 'Com senha', '4', '0', 'abc'); await sleep(200);
  i.tx('JOIN', h.room, 'errada'); await sleep(200);
  check('senha errada recusada', i.has('ERR') && !i.room);
  j.tx('JOIN', h.room, 'abc'); await sleep(200);
  check('senha certa entra', !!j.room);

  // 4) fila rapida com 10 jogadores
  const q = [];
  for (let n = 0; n < 10; n++) { const x = new Bot('Q' + n); q.push(x); x.tx('HELLO', x.nick); }
  await sleep(300);
  q.forEach(x => x.tx('QUICK'));
  await sleep(600);
  const rs = new Set(q.map(x => x.room));
  check('fila juntou jogadores (max 8 por sala, 10 jogadores -> 2 salas)', rs.size === 2 && !rs.has(null));

  // 5) saida do desenhista no meio da rodada
  await sleep(5500);
  const d2 = bots.find(x => x !== drawer && x.has('WORD'));
  check('segunda rodada iniciou com outro desenhista', !!d2);
  d2.close(); await sleep(500);
  const alive = bots.filter(x => x !== d2);
  check('saiu desenhista -> rodada encerrada', alive.some(x => x.count('ROUNDEND') >= 2));

  console.log(fails === 0 ? '\nTUDO CERTO' : '\n' + fails + ' falha(s)');
  srv.kill();
  process.exit(fails === 0 ? 0 : 1);
})();
