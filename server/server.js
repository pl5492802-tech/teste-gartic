'use strict';
// Servidor do Gartic 360 - sem dependencias (so Node.js 16+)
// Protocolo: texto, uma mensagem por linha, campos separados por TAB.
// Uso: node server.js   (porta padrao 7777, mude com PORT=xxxx)

const net = require('net');
const crypto = require('crypto');
const fs = require('fs');
const path = require('path');

// ---------------- configuracao ----------------
const PORT = parseInt(process.env.PORT || '7777', 10);
const MAX_CLIENTS = 2000;
const MAX_PER_IP = parseInt(process.env.MAX_PER_IP || '16', 10); // varios consoles na mesma casa dividem o IP
const MAX_ROOMS = 300;
const MAX_LINE = 512;
const DRAW_TIME = 80;          // segundos por rodada
const BETWEEN_TIME = 5;        // pausa entre rodadas
const AUTOSTART_TIME = 8;      // inicio automatico de sala publica
const IDLE_KILL_MS = 60000;    // sem sinal de vida
const MAX_STROKES = 4000;      // historico para quem entra no meio

const DEFAULT_WORDS = [
  'casa', 'carro', 'gato', 'cachorro', 'arvore', 'sol', 'lua', 'estrela', 'banana', 'maca',
  'pizza', 'bolo', 'sorvete', 'bicicleta', 'aviao', 'barco', 'foguete', 'robo', 'dragao', 'castelo',
  'princesa', 'pirata', 'tesouro', 'montanha', 'praia', 'floresta', 'cobra', 'peixe', 'tubarao', 'baleia',
  'elefante', 'girafa', 'leao', 'macaco', 'pinguim', 'coruja', 'borboleta', 'abelha', 'aranha', 'formiga',
  'telefone', 'computador', 'televisao', 'controle', 'guitarra', 'piano', 'violao', 'bateria', 'microfone', 'fone',
  'relogio', 'oculos', 'chapeu', 'sapato', 'camiseta', 'mochila', 'guarda-chuva', 'chave', 'porta', 'janela',
  'cadeira', 'mesa', 'cama', 'sofa', 'geladeira', 'fogao', 'lampada', 'espelho', 'tesoura', 'martelo',
  'bola', 'futebol', 'basquete', 'raquete', 'medalha', 'trofeu', 'dado', 'cartas', 'xadrez', 'quebra-cabeca',
  'fantasma', 'vampiro', 'zumbi', 'bruxa', 'monstro', 'alienigena', 'ninja', 'cavaleiro', 'espada', 'escudo',
  'chuva', 'neve', 'vulcao', 'arco-iris', 'nuvem', 'raio', 'tornado', 'ilha', 'deserto', 'cachoeira',
  'hamburguer', 'cenoura', 'melancia', 'abacaxi', 'morango', 'chocolate', 'cafe', 'leite', 'pao', 'queijo',
  'coracao', 'olho', 'mao', 'pe', 'nariz', 'boca', 'orelha', 'dente', 'cabelo', 'esqueleto',
  'caminhao', 'onibus', 'trem', 'helicoptero', 'submarino', 'moto', 'taxi', 'ambulancia', 'semaforo', 'ponte'
];

const DEFAULT_WORDS_ES = [
  'casa', 'coche', 'gato', 'perro', 'arbol', 'sol', 'luna', 'estrella', 'platano', 'manzana',
  'pizza', 'pastel', 'helado', 'bicicleta', 'avion', 'barco', 'cohete', 'robot', 'dragon', 'castillo',
  'princesa', 'pirata', 'tesoro', 'montana', 'playa', 'bosque', 'serpiente', 'pez', 'tiburon', 'ballena',
  'elefante', 'jirafa', 'leon', 'mono', 'pinguino', 'buho', 'mariposa', 'abeja', 'escarabajo', 'hormiga',
  'telefono', 'ordenador', 'television', 'mando', 'guitarra', 'piano', 'violin', 'bateria', 'microfono', 'auriculares',
  'reloj', 'gafas', 'sombrero', 'zapato', 'camiseta', 'mochila', 'paraguas', 'llave', 'puerta', 'ventana',
  'silla', 'mesa', 'cama', 'sofa', 'nevera', 'cocina', 'lampara', 'espejo', 'tijeras', 'martillo',
  'pelota', 'futbol', 'baloncesto', 'raqueta', 'medalla', 'trofeo', 'dado', 'cartas', 'ajedrez', 'rompecabezas',
  'fantasma', 'vampiro', 'zombi', 'bruja', 'monstruo', 'extraterrestre', 'ninja', 'caballero', 'espada', 'escudo',
  'lluvia', 'nieve', 'volcan', 'arcoiris', 'nube', 'rayo', 'tornado', 'isla', 'desierto', 'cascada',
  'hamburguesa', 'zanahoria', 'sandia', 'mango', 'fresa', 'chocolate', 'cafe', 'leche', 'pan', 'queso',
  'corazon', 'ojo', 'mano', 'pie', 'nariz', 'boca', 'oreja', 'diente', 'pelo', 'esqueleto',
  'camion', 'autobus', 'tren', 'helicoptero', 'submarino', 'moto', 'taxi', 'ambulancia', 'semaforo', 'puente'
];

const { THEMES, pool: themePool } = require('./words_data');
let WORDS = DEFAULT_WORDS;
let WORDS_ES = DEFAULT_WORDS_ES;
try {
  const f = path.join(__dirname, 'words.txt');
  if (fs.existsSync(f)) {
    const w = fs.readFileSync(f, 'utf8').split(/\r?\n/).map(s => s.trim()).filter(s => s.length >= 2 && s.length <= 24);
    if (w.length >= 20) WORDS = w;
  }
} catch (e) { /* usa a lista padrao */ }
try {   // lista propria em espanhol (opcional): words.es.txt
  const f = path.join(__dirname, 'words.es.txt');
  if (fs.existsSync(f)) {
    const w = fs.readFileSync(f, 'utf8').split(/\r?\n/).map(s => s.trim()).filter(s => s.length >= 2 && s.length <= 24);
    if (w.length >= 20) WORDS_ES = w;
  }
} catch (e) { /* usa a lista padrao */ }

// ---------------- utilidades ----------------
const clients = new Map();   // id -> client
const rooms = new Map();     // id -> room
const codes = new Map();     // codigo -> room
const quickQueue = new Set();
const ipCount = new Map();

function rid(n) { return crypto.randomBytes(n).toString('hex'); }
function norm(s) {
  return String(s).toLowerCase().normalize('NFD').replace(/[\u0300-\u036f]/g, '').replace(/[^a-z0-9 \-]/g, '').trim();
}
function clean(s, max) {
  return String(s || '').replace(/[\t\r\n\0]/g, ' ').replace(/[^\x20-\x7E\u00C0-\u00FF]/g, '').trim().slice(0, max);
}
function cleanNick(s) {
  return String(s || '').replace(/[^A-Za-z0-9_.\- ]/g, '').trim().slice(0, 12);
}
function makeCode() {
  const A = 'ABCDEFGHJKLMNPQRSTUVWXYZ23456789';
  for (let t = 0; t < 50; t++) {
    let c = '';
    for (let i = 0; i < 4; i++) c += A[crypto.randomInt(A.length)];
    if (!codes.has(c)) return c;
  }
  return null;
}
function lev1(a, b) { // true se distancia de edicao <= 1
  if (a === b) return true;
  if (Math.abs(a.length - b.length) > 1) return false;
  let i = 0, j = 0, diff = 0;
  while (i < a.length && j < b.length) {
    if (a[i] === b[j]) { i++; j++; continue; }
    if (++diff > 1) return false;
    if (a.length > b.length) i++;
    else if (a.length < b.length) j++;
    else { i++; j++; }
  }
  return diff + (a.length - i) + (b.length - j) <= 1;
}

function send(c, ...f) {
  if (!c || c.dead) return;
  const line = f.map(x => String(x).replace(/[\t\r\n]/g, ' ')).join('\t') + '\n';
  try { c.sock.write(line); } catch (e) { /* socket caiu */ }
}
function bcast(room, ...f) { for (const c of room.players.values()) send(c, ...f); }
function bcastExcept(room, except, ...f) { for (const c of room.players.values()) if (c !== except) send(c, ...f); }

// ---------------- salas ----------------
function roomInfo(r) {
  return [r.id, r.name, r.players.size, r.max, r.password ? 1 : 0, r.phase === 'lobby' ? 0 : 1, r.lang, r.theme];
}
function sendRoomList(c) {
  send(c, 'ROOMLIST');
  for (const r of rooms.values()) {
    if (r.isPrivate) continue;
    if (r.players.size >= r.max) continue;
    send(c, 'ROOM', ...roomInfo(r));
  }
  send(c, 'ROOMEND');
}
function sendPlayers(r) {
  const f = [];
  for (const p of r.players.values()) {
    f.push(p.id, p.nick, p.score, (r.drawer && r.drawer.id === p.id) ? 1 : 0, r.host && r.host.id === p.id ? 1 : 0);
  }
  bcast(r, 'PLAYERS', r.players.size, ...f);
}
function sendState(r) {
  bcast(r, 'STATE', r.phase, r.round + 1, r.order.length, r.timeLeft);
}
function sysMsg(r, text) { bcast(r, 'SYS', text); }

// palavras de uma sala: tema escolhido; em 'todos' usa words.txt / words.es.txt se existirem
function wordPool(lang, theme) {
  if (!theme || theme === 'todos') {
    if (lang === 'es' && WORDS_ES !== DEFAULT_WORDS_ES) return WORDS_ES;
    if (lang !== 'es' && WORDS !== DEFAULT_WORDS) return WORDS;
  }
  return themePool(lang, theme);
}

function createRoom(host, name, max, isPrivate, password, quick, lang, theme) {
  if (rooms.size >= MAX_ROOMS) return null;
  const r = {
    id: rid(4), name: clean(name, 20) || (host.nick + "'s room"),
    max: Math.max(2, Math.min(12, max | 0)),
    isPrivate: !!isPrivate, password: password || '', code: null, quick: !!quick, lang: lang === 'es' ? 'es' : 'pt', theme: THEMES.indexOf(theme) >= 0 ? theme : 'todos',
    players: new Map(), host: null, phase: 'lobby',
    order: [], round: -1, drawer: null, word: '', timeLeft: 0,
    guessed: new Set(), strokes: [], revealed: new Set(),
    timer: null, autoTimer: null
  };
  if (r.isPrivate) {
    r.code = makeCode();
    if (!r.code) return null;
    codes.set(r.code, r);
  }
  rooms.set(r.id, r);
  return r;
}

function joinRoom(c, r) {
  if (c.room) leaveRoom(c);
  if (r.players.size >= r.max) { send(c, 'ERR', 'Sala cheia'); return false; }
  c.room = r; c.score = 0;
  r.players.set(c.id, c);
  if (!r.host) r.host = c;
  quickQueue.delete(c);
  send(c, 'JOINED', r.id, r.name, r.code || '-', r.host === c ? 1 : 0, r.isPrivate ? 1 : 0, r.lang, r.theme);
  // historico do desenho
  if (r.phase === 'draw' && r.strokes.length) {
    for (const s of r.strokes) send(c, 'STROKE', ...s);
  }
  if (r.phase === 'draw') send(c, 'HINT', hintText(r));
  sendPlayers(r); sendState(r);
  sysMsg(r, c.nick + ' entrou');
  if (r.phase === 'lobby') maybeAutoStart(r);
  return true;
}

function leaveRoom(c) {
  const r = c.room;
  if (!r) return;
  r.players.delete(c.id);
  c.room = null; c.score = 0;
  send(c, 'LEFT');
  if (r.players.size === 0) { destroyRoom(r); return; }
  if (r.host === c) {
    r.host = r.players.values().next().value;
    send(r.host, 'HOST');
  }
  sysMsg(r, c.nick + ' saiu');
  if (r.phase !== 'lobby') {
    if (r.drawer === c) { r.drawer = null; endRound(r, 'O desenhista saiu'); }
    else if (r.players.size < 2) { endGame(r, 'Jogadores insuficientes'); }
    else checkAllGuessed(r);
  } else {
    if (r.players.size < 2 && r.autoTimer) { clearTimeout(r.autoTimer); r.autoTimer = null; }
  }
  sendPlayers(r); sendState(r);
}

function destroyRoom(r) {
  if (r.timer) clearInterval(r.timer);
  if (r.autoTimer) clearTimeout(r.autoTimer);
  rooms.delete(r.id);
  if (r.code) codes.delete(r.code);
}

// ---------------- jogo ----------------
function hintText(r) {
  const w = r.word;
  return w.split('').map((ch, i) => {
    if (ch === ' ') return '/';
    if (r.revealed.has(i)) return ch.toUpperCase();
    return '_';
  }).join(' ');
}
function maybeAutoStart(r) {
  if (r.isPrivate || r.autoTimer || r.players.size < 2) return;
  sysMsg(r, 'A partida comeca em ' + AUTOSTART_TIME + 's');
  r.autoTimer = setTimeout(() => {
    r.autoTimer = null;
    if (rooms.has(r.id) && r.phase === 'lobby' && r.players.size >= 2) startGame(r);
  }, AUTOSTART_TIME * 1000);
}
function startGame(r) {
  if (r.phase !== 'lobby' || r.players.size < 2) return;
  if (r.autoTimer) { clearTimeout(r.autoTimer); r.autoTimer = null; }
  for (const p of r.players.values()) p.score = 0;
  r.order = Array.from(r.players.keys());
  for (let i = r.order.length - 1; i > 0; i--) {
    const j = crypto.randomInt(i + 1);
    [r.order[i], r.order[j]] = [r.order[j], r.order[i]];
  }
  r.round = -1;
  r.phase = 'between';
  sysMsg(r, 'Jogo iniciado!');
  nextRound(r);
}
function nextRound(r) {
  if (!rooms.has(r.id)) return;
  // adiciona quem entrou depois
  for (const id of r.players.keys()) if (!r.order.includes(id)) r.order.push(id);
  let drawer = null;
  while (r.round + 1 < r.order.length) {
    r.round++;
    const p = r.players.get(r.order[r.round]);
    if (p) { drawer = p; break; }
  }
  if (!drawer) { endGame(r, 'Fim de jogo'); return; }
  if (r.players.size < 2) { endGame(r, 'Jogadores insuficientes'); return; }
  r.drawer = drawer;
  const list = wordPool(r.lang, r.theme);
  r.word = list[crypto.randomInt(list.length)].toLowerCase();
  r.strokes = [];
  r.guessed = new Set();
  r.revealed = new Set();
  r.timeLeft = DRAW_TIME;
  r.phase = 'draw';
  bcast(r, 'CLEAR');
  sendPlayers(r);
  sendState(r);
  send(drawer, 'WORD', r.word);
  for (const p of r.players.values()) if (p !== drawer) send(p, 'HINT', hintText(r));
  sysMsg(r, drawer.nick + ' esta desenhando');
  if (r.timer) clearInterval(r.timer);
  r.timer = setInterval(() => tick(r), 1000);
}
function tick(r) {
  if (r.phase === 'draw') {
    r.timeLeft--;
    bcast(r, 'TIME', r.timeLeft);
    const letters = r.word.split('').map((ch, i) => i).filter(i => r.word[i] !== ' ');
    const want = r.timeLeft <= DRAW_TIME * 0.25 ? 2 : (r.timeLeft <= DRAW_TIME * 0.5 ? 1 : 0);
    let changed = false;
    while (r.revealed.size < want && r.revealed.size < letters.length - 1) {
      const pick = letters[crypto.randomInt(letters.length)];
      if (!r.revealed.has(pick)) { r.revealed.add(pick); changed = true; }
    }
    if (changed) for (const p of r.players.values()) if (p !== r.drawer) send(p, 'HINT', hintText(r));
    if (r.timeLeft <= 0) endRound(r, 'Tempo esgotado');
  } else if (r.phase === 'between') {
    r.timeLeft--;
    if (r.timeLeft <= 0) { clearInterval(r.timer); r.timer = null; nextRound(r); }
  }
}
function checkAllGuessed(r) {
  if (r.phase !== 'draw') return;
  const guessers = Array.from(r.players.values()).filter(p => p !== r.drawer);
  if (guessers.length > 0 && guessers.every(p => r.guessed.has(p.id))) endRound(r, 'Todos acertaram');
}
function endRound(r, why) {
  if (r.phase !== 'draw') return;
  if (r.timer) clearInterval(r.timer);
  r.phase = 'between';
  r.timeLeft = BETWEEN_TIME;
  bcast(r, 'ROUNDEND', r.word, why);
  r.drawer = null;
  sendPlayers(r); sendState(r);
  r.timer = setInterval(() => tick(r), 1000);
}
function endGame(r, why) {
  if (r.timer) { clearInterval(r.timer); r.timer = null; }
  r.phase = 'lobby'; r.drawer = null; r.word = ''; r.round = -1; r.order = [];
  r.strokes = [];
  bcast(r, 'GAMEEND', why);
  bcast(r, 'CLEAR');
  sendPlayers(r); sendState(r);
  if (!r.isPrivate) maybeAutoStart(r);
}

function handleGuess(c, text) {
  const r = c.room;
  text = clean(text, 40);
  if (!text) return;
  const now = Date.now();
  if (now - c.lastChat < 400) return;
  c.lastChat = now;
  if (r.phase !== 'draw') { bcast(r, 'CHAT', c.nick, text); return; }
  if (c === r.drawer) {  // desenhista so conversa com quem ja acertou
    for (const p of r.players.values()) if (p === r.drawer || r.guessed.has(p.id)) send(p, 'CHAT', c.nick, text);
    return;
  }
  if (r.guessed.has(c.id)) {
    for (const p of r.players.values()) if (p === r.drawer || r.guessed.has(p.id)) send(p, 'CHAT', c.nick, text);
    return;
  }
  const g = norm(text), w = norm(r.word);
  if (g === w) {
    const pts = 50 + Math.round(100 * r.timeLeft / DRAW_TIME);
    c.score += pts; r.drawer.score += 30;
    r.guessed.add(c.id);
    bcast(r, 'CORRECT', c.nick, pts);
    sendPlayers(r);
    checkAllGuessed(r);
  } else {
    if (g.length >= 3 && lev1(g, w)) send(c, 'CLOSE');
    bcast(r, 'CHAT', c.nick, text);
  }
}

// ---------------- protocolo ----------------
function handle(c, f) {
  const cmd = f[0];
  if (cmd === 'PING') { send(c, 'PONG'); return; }
  if (cmd === 'HELLO') {
    if (c.nick) return;
    const nick = cleanNick(f[1]);
    c.nick = nick || ('Jogador' + crypto.randomInt(100, 999));
    send(c, 'WELCOME', c.id, c.nick);
    sendRoomList(c);
    return;
  }
  if (!c.nick) { send(c, 'ERR', 'Envie HELLO primeiro'); return; }

  switch (cmd) {
    case 'LIST': sendRoomList(c); break;

    case 'CREATE': {
      const [, name, max, priv, pass, lang, theme] = f;
      const r = createRoom(c, name, parseInt(max, 10) || 8, priv === '1', clean(pass === '-' ? '' : pass, 12), false, lang, theme);
      if (!r) { send(c, 'ERR', 'Nao foi possivel criar a sala'); break; }
      joinRoom(c, r);
      break;
    }
    case 'JOIN': {
      const r = rooms.get(f[1]);
      if (!r || r.isPrivate) { send(c, 'ERR', 'Sala nao encontrada'); break; }
      if (r.password && clean(f[2], 12) !== r.password) { send(c, 'ERR', 'Senha incorreta'); break; }
      joinRoom(c, r);
      break;
    }
    case 'JOINCODE': {
      const code = String(f[1] || '').toUpperCase().replace(/[^A-Z0-9]/g, '').slice(0, 4);
      const r = codes.get(code);
      if (!r) { send(c, 'ERR', 'Codigo invalido'); break; }
      joinRoom(c, r);
      break;
    }
    case 'QUICK': {
      const qlang = f[1] === 'es' ? 'es' : 'pt';
      let best = null;
      for (const r of rooms.values()) {
        if (r.isPrivate || r.password || r.players.size >= r.max || r.lang !== qlang || r.theme !== 'todos') continue;
        if (!best || r.players.size > best.players.size) best = r;
      }
      if (!best) best = createRoom(c, 'Partida rapida', 8, false, '', true, qlang, 'todos');
      if (!best) { send(c, 'ERR', 'Servidor cheio'); break; }
      joinRoom(c, best);
      break;
    }
    case 'LEAVE': leaveRoom(c); sendRoomList(c); break;

    case 'START': {
      const r = c.room;
      if (!r) break;
      if (r.host !== c) { send(c, 'ERR', 'So o dono inicia'); break; }
      if (r.players.size < 2) { send(c, 'ERR', 'Precisa de 2 jogadores'); break; }
      startGame(r);
      break;
    }
    case 'STROKE': {
      const r = c.room;
      if (!r || r.phase !== 'draw' || r.drawer !== c) break;
      const v = f.slice(1, 7).map(x => parseInt(x, 10));
      if (v.length < 6 || v.some(n => !Number.isFinite(n))) break;
      const s = [
        Math.max(0, Math.min(1000, v[0])), Math.max(0, Math.min(1000, v[1])),
        Math.max(0, Math.min(1000, v[2])), Math.max(0, Math.min(1000, v[3])),
        Math.max(0, Math.min(15, v[4])), Math.max(0, Math.min(8, v[5]))   // 8 = balde
      ];
      if (r.strokes.length < MAX_STROKES) r.strokes.push(s);
      bcastExcept(r, c, 'STROKE', ...s);
      break;
    }
    case 'CLEAR': {
      const r = c.room;
      if (!r || r.phase !== 'draw' || r.drawer !== c) break;
      r.strokes = [];
      bcastExcept(r, c, 'CLEAR');
      break;
    }
    case 'GUESS':
      if (c.room) handleGuess(c, f.slice(1).join(' '));
      break;
    default: send(c, 'ERR', 'Comando desconhecido');
  }
}

// ---------------- rede ----------------
const server = net.createServer(sock => {
  const ip = sock.remoteAddress || '?';
  const n = (ipCount.get(ip) || 0) + 1;
  if (clients.size >= MAX_CLIENTS || n > MAX_PER_IP) { sock.destroy(); return; }
  ipCount.set(ip, n);
  sock.setNoDelay(true);
  sock.setEncoding('utf8');

  const c = {
    id: rid(3), sock, ip, nick: '', room: null, score: 0, dead: false,
    buf: '', lastSeen: Date.now(), lastChat: 0, msgs: 0, msgWin: Date.now()
  };
  clients.set(c.id, c);

  sock.on('data', chunk => {
    c.lastSeen = Date.now();
    c.buf += chunk;
    if (c.buf.length > MAX_LINE * 8) { sock.destroy(); return; }
    let i;
    while ((i = c.buf.indexOf('\n')) >= 0) {
      const line = c.buf.slice(0, i).replace(/\r$/, '');
      c.buf = c.buf.slice(i + 1);
      if (line.length === 0) continue;
      if (line.length > MAX_LINE) continue;
      const t = Date.now();
      if (t - c.msgWin > 1000) { c.msgWin = t; c.msgs = 0; }
      if (++c.msgs > 150) continue;  // limite de mensagens por segundo
      try { handle(c, line.split('\t')); } catch (e) { console.error('erro handle', e); }
    }
  });
  const cleanup = () => {
    if (c.dead) return;
    c.dead = true;
    if (c.room) leaveRoom(c);
    clients.delete(c.id);
    const k = (ipCount.get(ip) || 1) - 1;
    if (k <= 0) ipCount.delete(ip); else ipCount.set(ip, k);
  };
  sock.on('close', cleanup);
  sock.on('error', () => { try { sock.destroy(); } catch (e) {} });
});

setInterval(() => {
  const now = Date.now();
  for (const c of clients.values()) if (now - c.lastSeen > IDLE_KILL_MS) c.sock.destroy();
}, 10000);

server.listen(PORT, '0.0.0.0', () => console.log('Gartic 360 ouvindo na porta ' + PORT + ' (' + wordPool('pt', 'todos').length + ' palavras PT, ' + wordPool('es', 'todos').length + ' ES, ' + (THEMES.length - 1) + ' temas)'));

module.exports = { server };
