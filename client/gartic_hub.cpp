// gartic_hub.cpp - porta de server/server.js (mesmas regras, pontos e tempos)
#include "gartic_hub.h"
#include "gartic_words.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <algorithm>

static const int DRAW_TIME = 80, BETWEEN_TIME = 5, AUTOSTART_MS = 8000, MAX_STROKES = 4000;
static const unsigned IDLE_KILL_MS = 25000;

namespace {
struct LB {
    std::vector<std::string> f;
    explicit LB(const char* c) { f.push_back(c); }
    LB& operator<<(const std::string& s) { f.push_back(s); return *this; }
    LB& operator<<(const char* s) { f.push_back(s); return *this; }
    LB& operator<<(int v) { char b[16]; sprintf(b, "%d", v); f.push_back(b); return *this; }
};

std::string Clean(const std::string& s, size_t mx) {
    std::string r;
    for (size_t i = 0; i < s.size(); i++) {
        unsigned char c = (unsigned char)s[i];
        if (c < 0x20) c = ' ';
        r += (char)c;
    }
    size_t a = r.find_first_not_of(' '), b = r.find_last_not_of(' ');
    r = (a == std::string::npos) ? std::string() : r.substr(a, b - a + 1);
    if (r.size() > mx) r.erase(mx);
    return r;
}

// minusculas, sem acento, so a-z 0-9 espaco hifen
std::string Norm(const std::string& s) {
    static const char* kBase = "AAAAAAACEEEEIIIIDNOOOOO*OUUUUYTsaaaaaaaceeeeiiiidnooooo/ouuuuyty";
    std::string r;
    for (size_t i = 0; i < s.size(); i++) {
        unsigned c = (unsigned char)s[i];
        if (c == 0xC3 && i + 1 < s.size()) { c = 0xC0 + ((unsigned char)s[i + 1] - 0x80); i++; }
        if (c >= 0xC0 && c <= 0xFF) c = (unsigned char)kBase[c - 0xC0];
        if (c >= 'A' && c <= 'Z') c = c - 'A' + 'a';
        if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == ' ' || c == '-') r += (char)c;
    }
    size_t a = r.find_first_not_of(' '), b = r.find_last_not_of(' ');
    return (a == std::string::npos) ? std::string() : r.substr(a, b - a + 1);
}

bool Lev1(const std::string& a, const std::string& b) {   // distancia de edicao <= 1
    if (a == b) return true;
    int la = (int)a.size(), lb = (int)b.size();
    if (la - lb > 1 || lb - la > 1) return false;
    int i = 0, j = 0, diff = 0;
    while (i < la && j < lb) {
        if (a[i] == b[j]) { i++; j++; continue; }
        if (++diff > 1) return false;
        if (la > lb) i++; else if (la < lb) j++; else { i++; j++; }
    }
    return diff + (la - i) + (lb - j) <= 1;
}

int Clamp(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }
std::string Up(const std::string& s) { std::string r = s; for (size_t i = 0; i < r.size(); i++) if (r[i] >= 'a' && r[i] <= 'z') r[i] = r[i] - 'a' + 'A'; return r; }
bool Has(const std::vector<std::string>& v, const std::string& s) { return std::find(v.begin(), v.end(), s) != v.end(); }
}

GarticHub::GarticHub()
    : m_open(false), m_priv(false), m_max(8), m_phase(LOBBY), m_round(-1), m_timeLeft(0),
      m_nextTick(0), m_autoAt(0), m_nextBeat(0), m_rng(2463534242u) {}

unsigned GarticHub::Rnd(unsigned n) {
    m_rng ^= m_rng << 13; m_rng ^= m_rng >> 17; m_rng ^= m_rng << 5;
    return n ? m_rng % n : 0;
}

HPlayer* GarticHub::Find(const std::string& id) {
    for (size_t i = 0; i < m_players.size(); i++) if (m_players[i].id == id) return &m_players[i];
    return 0;
}

void GarticHub::Emit(const std::string& to, const std::vector<std::string>& f) {
    HubOut o; o.to = to;
    for (size_t i = 0; i < f.size(); i++) {
        if (i) o.line += '\t';
        std::string x = f[i];
        for (size_t k = 0; k < x.size(); k++) if (x[k] == '\t' || x[k] == '\r' || x[k] == '\n') x[k] = ' ';
        o.line += x;
    }
    out.push_back(o);
}
#define EMIT(to, lb) Emit((to), (lb).f)

bool GarticHub::Create(const std::string& hostId, const std::string& hostNick, const std::string& roomId,
                       const std::string& name, int maxPlayers, bool isPrivate, const std::string& pass,
                       const std::string& lang, const std::string& theme) {
    if (m_open) return false;
    m_open = true; m_priv = isPrivate; m_id = roomId; m_hostId = hostId;
    m_name = Clean(name, 20); if (m_name.empty()) m_name = hostNick + "'s room";
    m_pass = isPrivate ? std::string() : Clean(pass, 12);
    m_lang = lang == "es" ? "es" : "pt"; m_theme = theme.empty() ? "todos" : theme;
    m_max = Clamp(maxPlayers, 2, 12);
    m_players.clear(); m_phase = LOBBY; m_round = -1; m_order.clear(); m_strokes.clear();
    m_drawer.clear(); m_word.clear(); m_autoAt = 0; m_nextTick = 0; m_nextBeat = 0;
    unsigned t = 0; for (size_t i = 0; i < roomId.size(); i++) t = t * 31 + (unsigned char)roomId[i];
    m_rng ^= (t + 0x9E3779B9u); if (!m_rng) m_rng = 1;
    out.clear();
    Join(hostId, hostNick, 0);
    return true;
}

std::string GarticHub::ListLine() const {
    if (!m_open || m_priv || (int)m_players.size() >= m_max) return std::string();
    char b[64];
    std::string l = "ROOM\t" + m_id + "\t" + m_name + "\t";
    sprintf(b, "%d\t%d\t%d\t%d\t", (int)m_players.size(), m_max, m_pass.empty() ? 0 : 1, m_phase == LOBBY ? 0 : 1);
    return l + b + m_lang + "\t" + m_theme;
}

void GarticHub::SendPlayers() {
    LB m("PLAYERS"); m << (int)m_players.size();
    for (size_t i = 0; i < m_players.size(); i++) {
        const HPlayer& p = m_players[i];
        m << p.id << p.nick << p.score << (p.id == m_drawer ? 1 : 0) << (p.id == m_hostId ? 1 : 0);
    }
    EMIT("*", m);
}
void GarticHub::SendState() {
    const char* ph = m_phase == DRAW ? "draw" : (m_phase == BETWEEN ? "between" : "lobby");
    LB m("STATE"); m << ph << (m_round + 1) << (int)m_order.size() << m_timeLeft;
    EMIT("*", m);
}
void GarticHub::Sys(const std::string& t) { LB m("SYS"); m << t; EMIT("*", m); }

std::string GarticHub::HintText() const {
    std::string r;
    for (size_t i = 0; i < m_word.size(); i++) {
        if (i) r += ' ';
        char ch = m_word[i];
        if (ch == ' ') r += '/';
        else if (std::find(m_revealed.begin(), m_revealed.end(), (int)i) != m_revealed.end()) r += Up(std::string(1, ch));
        else r += '_';
    }
    return r;
}

void GarticHub::Join(const std::string& id, const std::string& nick, unsigned now) {
    HPlayer p; p.id = id; p.nick = nick; p.score = 0; p.lastSeen = now; p.lastChat = 0;
    m_players.push_back(p);
    LB j("JOINED"); j << m_id << m_name << (m_priv ? m_id : std::string("-")) << (id == m_hostId ? 1 : 0)
                     << (m_priv ? 1 : 0) << m_lang << m_theme;
    EMIT(id, j);
    if (m_phase == DRAW) {
        for (size_t i = 0; i < m_strokes.size(); i++) {
            LB s("STROKE"); for (int k = 0; k < 6; k++) s << m_strokes[i][k]; EMIT(id, s);
        }
        LB h("HINT"); h << HintText(); EMIT(id, h);
    }
    SendPlayers(); SendState();
    Sys(nick + " entrou");
    if (m_phase == LOBBY) MaybeAutoStart(now);
}

void GarticHub::Leave(const std::string& id, unsigned now) {
    HPlayer* p = Find(id);
    if (!p) return;
    std::string nick = p->nick;
    if (id == m_hostId) { Close("O dono saiu, sala encerrada"); return; }
    { LB l("LEFT"); EMIT(id, l); }
    for (size_t i = 0; i < m_players.size(); i++) if (m_players[i].id == id) { m_players.erase(m_players.begin() + i); break; }
    Sys(nick + " saiu");
    if (m_phase != LOBBY) {
        if (m_drawer == id) { m_drawer.clear(); EndRound("O desenhista saiu", now); }
        else if (m_players.size() < 2) EndGame("Jogadores insuficientes", now);
        else CheckAllGuessed(now);
    } else if (m_players.size() < 2) m_autoAt = 0;
    SendPlayers(); SendState();
}

void GarticHub::Close(const char* why) {
    if (!m_open) return;
    LB c("CLOSED"); c << why; EMIT("*", c);
    m_open = false; m_players.clear(); m_autoAt = 0;
}

void GarticHub::MaybeAutoStart(unsigned now) {
    if (m_priv || m_autoAt || m_players.size() < 2) return;
    Sys("A partida comeca em 8s");
    m_autoAt = now + AUTOSTART_MS; if (!m_autoAt) m_autoAt = 1;
}

void GarticHub::StartGame(unsigned now) {
    if (m_phase != LOBBY || m_players.size() < 2) return;
    m_autoAt = 0;
    m_order.clear();
    for (size_t i = 0; i < m_players.size(); i++) { m_players[i].score = 0; m_order.push_back(m_players[i].id); }
    for (int i = (int)m_order.size() - 1; i > 0; i--) std::swap(m_order[i], m_order[Rnd((unsigned)i + 1)]);
    m_round = -1; m_phase = BETWEEN;
    Sys("Jogo iniciado!");
    NextRound(now);
}

void GarticHub::NextRound(unsigned now) {
    for (size_t i = 0; i < m_players.size(); i++) if (!Has(m_order, m_players[i].id)) m_order.push_back(m_players[i].id);
    HPlayer* drawer = 0;
    while (m_round + 1 < (int)m_order.size()) {
        m_round++;
        HPlayer* p = Find(m_order[m_round]);
        if (p) { drawer = p; break; }
    }
    if (!drawer) { EndGame("Fim de jogo", now); return; }
    if (m_players.size() < 2) { EndGame("Jogadores insuficientes", now); return; }
    m_drawer = drawer->id;
    m_word = GarticWordRandom(m_lang.c_str(), m_theme.c_str(), Rnd(0x7FFFFFFF));
    m_strokes.clear(); m_guessed.clear(); m_revealed.clear();
    m_timeLeft = DRAW_TIME; m_phase = DRAW;
    { LB c("CLEAR"); EMIT("*", c); }
    SendPlayers(); SendState();
    { LB w("WORD"); w << m_word; EMIT(m_drawer, w); }
    for (size_t i = 0; i < m_players.size(); i++)
        if (m_players[i].id != m_drawer) { LB h("HINT"); h << HintText(); EMIT(m_players[i].id, h); }
    Sys(drawer->nick + " esta desenhando");
    m_nextTick = now + 1000;
}

void GarticHub::Tick(unsigned now) {
    if (m_phase == DRAW) {
        m_timeLeft--;
        { LB t("TIME"); t << m_timeLeft; EMIT("*", t); }
        std::vector<int> letters;
        for (size_t i = 0; i < m_word.size(); i++) if (m_word[i] != ' ') letters.push_back((int)i);
        int want = m_timeLeft <= DRAW_TIME / 4 ? 2 : (m_timeLeft <= DRAW_TIME / 2 ? 1 : 0);
        bool changed = false;
        while ((int)m_revealed.size() < want && (int)m_revealed.size() < (int)letters.size() - 1) {
            int pick = letters[Rnd((unsigned)letters.size())];
            if (std::find(m_revealed.begin(), m_revealed.end(), pick) == m_revealed.end()) { m_revealed.push_back(pick); changed = true; }
        }
        if (changed)
            for (size_t i = 0; i < m_players.size(); i++)
                if (m_players[i].id != m_drawer) { LB h("HINT"); h << HintText(); EMIT(m_players[i].id, h); }
        if (m_timeLeft <= 0) EndRound("Tempo esgotado", now);
    } else if (m_phase == BETWEEN) {
        m_timeLeft--;
        if (m_timeLeft <= 0) { m_nextTick = 0; NextRound(now); }
    }
}

void GarticHub::CheckAllGuessed(unsigned now) {
    if (m_phase != DRAW) return;
    int n = 0;
    for (size_t i = 0; i < m_players.size(); i++) {
        if (m_players[i].id == m_drawer) continue;
        n++; if (!Has(m_guessed, m_players[i].id)) return;
    }
    if (n > 0) EndRound("Todos acertaram", now);
}

void GarticHub::EndRound(const char* why, unsigned now) {
    if (m_phase != DRAW) return;
    m_phase = BETWEEN; m_timeLeft = BETWEEN_TIME;
    { LB r("ROUNDEND"); r << m_word << why; EMIT("*", r); }
    m_drawer.clear();
    SendPlayers(); SendState();
    m_nextTick = now + 1000;
}

void GarticHub::EndGame(const char* why, unsigned now) {
    m_nextTick = 0; m_phase = LOBBY; m_drawer.clear(); m_word.clear(); m_round = -1; m_order.clear(); m_strokes.clear();
    { LB g("GAMEEND"); g << why; EMIT("*", g); }
    { LB c("CLEAR"); EMIT("*", c); }
    SendPlayers(); SendState();
    if (!m_priv) MaybeAutoStart(now);
}

void GarticHub::HandleGuess(HPlayer& p, const std::string& raw, unsigned now) {
    std::string text = Clean(raw, 40);
    if (text.empty()) return;
    if (p.lastChat && now - p.lastChat < 400) return;
    p.lastChat = now ? now : 1;
    LB chat("CHAT"); chat << p.nick << text;
    if (m_phase != DRAW) { EMIT("*", chat); return; }
    if (p.id == m_drawer || Has(m_guessed, p.id)) {    // so conversa com quem ja acertou
        for (size_t i = 0; i < m_players.size(); i++)
            if (m_players[i].id == m_drawer || Has(m_guessed, m_players[i].id)) EMIT(m_players[i].id, chat);
        return;
    }
    std::string g = Norm(text), w = Norm(m_word);
    if (g == w) {
        int pts = 50 + (int)(100.0 * m_timeLeft / DRAW_TIME + 0.5);
        p.score += pts;
        HPlayer* d = Find(m_drawer); if (d) d->score += 30;
        m_guessed.push_back(p.id);
        { LB c("CORRECT"); c << p.nick << pts; EMIT("*", c); }
        SendPlayers();
        CheckAllGuessed(now);
    } else {
        if (g.size() >= 3 && Lev1(g, w)) { LB c("CLOSE"); EMIT(p.id, c); }
        EMIT("*", chat);
    }
}

void GarticHub::Handle(const std::string& pid, const std::vector<std::string>& f, unsigned now) {
    if (!m_open || f.empty()) return;
    const std::string& cmd = f[0];
    HPlayer* p = Find(pid);
    if (cmd == "JOIN") {
        if (p) { p->lastSeen = now; return; }
        if ((int)m_players.size() >= m_max) { LB e("ERR"); e << "Sala cheia"; EMIT(pid, e); return; }
        std::string pass = f.size() > 2 && f[2] != "-" ? Clean(f[2], 12) : std::string();
        if (!m_pass.empty() && pass != m_pass) { LB e("ERR"); e << "Senha incorreta"; EMIT(pid, e); return; }
        std::string nick = Clean(f.size() > 1 ? f[1] : std::string(), 12); if (nick.empty()) nick = "Jogador";
        Join(pid, nick, now);
        return;
    }
    if (!p) return;                       // quem nao entrou nao manda nada
    p->lastSeen = now;
    if (cmd == "PING") return;
    if (cmd == "LEAVE") { Leave(pid, now); return; }
    if (cmd == "START") {
        if (pid != m_hostId) { LB e("ERR"); e << "So o dono inicia"; EMIT(pid, e); return; }
        if (m_players.size() < 2) { LB e("ERR"); e << "Precisa de 2 jogadores"; EMIT(pid, e); return; }
        StartGame(now);
    } else if (cmd == "STROKE") {
        if (m_phase != DRAW || pid != m_drawer || f.size() < 7) return;
        std::vector<int> s(6);
        for (int k = 0; k < 6; k++) s[k] = atoi(f[1 + k].c_str());
        for (int k = 0; k < 4; k++) s[k] = Clamp(s[k], 0, 1000);
        s[4] = Clamp(s[4], 0, 15); s[5] = Clamp(s[5], 0, 8);   // 8 = balde
        if ((int)m_strokes.size() < MAX_STROKES) m_strokes.push_back(s);
        LB m("STROKE"); for (int k = 0; k < 6; k++) m << s[k];
        EMIT("*", m);                     // o desenhista ignora o proprio traco
    } else if (cmd == "CLEAR") {
        if (m_phase != DRAW || pid != m_drawer) return;
        m_strokes.clear();
        LB m("CLEARD"); EMIT("*", m);     // o desenhista ignora (ja limpou na tela dele)
    } else if (cmd == "GUESS") {
        std::string t; for (size_t i = 1; i < f.size(); i++) { if (i > 1) t += ' '; t += f[i]; }
        HandleGuess(*p, t, now);
    }
}

void GarticHub::Update(unsigned now) {
    if (!m_open) return;
    if (m_autoAt && (int)(now - m_autoAt) >= 0) {
        m_autoAt = 0;
        if (m_phase == LOBBY && m_players.size() >= 2) StartGame(now);
    }
    if (m_nextTick && (int)(now - m_nextTick) >= 0 && m_open) { m_nextTick += 1000; if (m_nextTick <= now) m_nextTick = now + 1000; Tick(now); }
    if (!m_open) return;
    // quem some por 25 s sai da sala
    for (size_t i = 0; i < m_players.size(); i++) {
        if (m_players[i].id == m_hostId) { m_players[i].lastSeen = now; continue; }
        if (now - m_players[i].lastSeen > IDLE_KILL_MS) { std::string id = m_players[i].id; Leave(id, now); if (!m_open) return; i = (size_t)-1; }
    }
    if (m_players.size() > 1 && (int)(now - m_nextBeat) >= 0) { m_nextBeat = now + 4000; LB b("PONG"); EMIT("*", b); }
}
