// gartic_client.cpp
#include "gartic_client.h"
#include <stdlib.h>
#include <stdio.h>

std::string GarticInt(int v) { char b[32]; sprintf(b, "%d", v); return std::string(b); }

static std::vector<std::string> SplitTabs(const std::string& s) {
    std::vector<std::string> out;
    size_t st = 0;
    for (;;) {
        size_t p = s.find('\t', st);
        if (p == std::string::npos) { out.push_back(s.substr(st)); break; }
        out.push_back(s.substr(st, p - st));
        st = p + 1;
    }
    return out;
}
static std::string Clean(const std::string& s) {   // remove TAB/quebra de linha dos textos enviados
    std::string r = s;
    for (size_t i = 0; i < r.size(); i++) if (r[i] == '\t' || r[i] == '\r' || r[i] == '\n') r[i] = ' ';
    return r;
}

GarticClient::GarticClient()
    : roomsUpdated(false), inRoom(false), isHost(false), isPrivate(false),
      phase(GPH_LOBBY), round(0), totalRounds(0), timeLeft(0),
      clearRequested(false), evRoundEnd(false), evGameEnd(false), evClose(false), lastErrorMs(0),
      m_conn(C_OFF), m_lastPingMs(0), m_hello(false) {}

bool GarticClient::iAmDrawer() const {
    for (size_t i = 0; i < players.size(); i++) if (players[i].id == myId) return players[i].drawing;
    return false;
}

void GarticClient::SetError(const std::string& e) { lastError = e; lastErrorMs = GarticTickMs(); }

void GarticClient::ResetRoom() {
    inRoom = false; isHost = false; isPrivate = false;
    roomId.clear(); roomName.clear(); roomCode.clear();
    players.clear(); phase = GPH_LOBBY; round = 0; totalRounds = 0; timeLeft = 0;
    hint.clear(); word.clear(); chat.clear(); newStrokes.clear(); clearRequested = true;
}

bool GarticClient::Connect(const char* host, int port, const char* nick) {
    Disconnect();
    m_nick = nick ? nick : "Jogador";
    if (!m_sock.Begin(host, port)) { SetError("Nao foi possivel conectar (confira o endereco do servidor)"); return false; }
    m_conn = C_CONNECTING; m_hello = false; m_inbuf.clear();
    return true;
}

void GarticClient::Disconnect() {
    m_sock.Close();
    m_conn = C_OFF;
    rooms.clear(); ResetRoom(); myId.clear();
}

void GarticClient::SendFields(const std::vector<std::string>& f) {
    std::string line;
    for (size_t i = 0; i < f.size(); i++) { if (i) line += '\t'; line += Clean(f[i]); }
    line += '\n';
    m_sock.Send(line);
}
void GarticClient::SendLine(const std::string& a) { std::vector<std::string> f; f.push_back(a); SendFields(f); }
void GarticClient::SendLine(const std::string& a, const std::string& b) { std::vector<std::string> f; f.push_back(a); f.push_back(b); SendFields(f); }
void GarticClient::SendLine(const std::string& a, const std::string& b, const std::string& c) { std::vector<std::string> f; f.push_back(a); f.push_back(b); f.push_back(c); SendFields(f); }

void GarticClient::Update() {
    if (m_conn == C_OFF) return;
    if (m_conn == C_CONNECTING) {
        GarticSocket::State st = m_sock.Poll();
        if (st == GarticSocket::S_CLOSED) { m_conn = C_OFF; SetError("Falha ao conectar no servidor"); evClose = true; return; }
        if (st == GarticSocket::S_CONNECTED) {
            m_conn = C_ONLINE; m_lastPingMs = GarticTickMs();
            SendLine("HELLO", m_nick);
            m_hello = true;
        }
        return;
    }
    // online
    char buf[2048];
    for (int guard = 0; guard < 32; guard++) {
        int n = m_sock.Recv(buf, sizeof(buf));
        if (n < 0) { m_conn = C_OFF; ResetRoom(); SetError("Conexao perdida"); evClose = true; return; }
        if (n == 0) break;
        m_inbuf.append(buf, n);
        if (m_inbuf.size() > 64 * 1024) { Disconnect(); SetError("Dados invalidos do servidor"); evClose = true; return; }
    }
    size_t p;
    while ((p = m_inbuf.find('\n')) != std::string::npos) {
        std::string line = m_inbuf.substr(0, p);
        m_inbuf.erase(0, p + 1);
        if (!line.empty() && line[line.size() - 1] == '\r') line.erase(line.size() - 1);
        if (!line.empty()) HandleLine(line);
    }
    unsigned now = GarticTickMs();
    if (now - m_lastPingMs > 15000) { m_lastPingMs = now; SendLine("PING"); }
}

void GarticClient::AddChat(int kind, const std::string& nick, const std::string& text) {
    GChat c; c.kind = kind; c.nick = nick; c.text = text;
    chat.push_back(c);
    if (chat.size() > 40) chat.erase(chat.begin());
}

static int ToInt(const std::vector<std::string>& f, size_t i) { return i < f.size() ? atoi(f[i].c_str()) : 0; }
static std::string Str(const std::vector<std::string>& f, size_t i) { return i < f.size() ? f[i] : std::string(); }

void GarticClient::HandleLine(const std::string& line) {
    std::vector<std::string> f = SplitTabs(line);
    const std::string& c = f[0];

    if (c == "WELCOME") { myId = Str(f, 1); myNick = Str(f, 2); }
    else if (c == "ROOMLIST") { m_tmpRooms.clear(); }
    else if (c == "ROOM") {
        GRoom r; r.id = Str(f, 1); r.name = Str(f, 2); r.cur = ToInt(f, 3); r.max = ToInt(f, 4);
        r.locked = ToInt(f, 5) != 0; r.playing = ToInt(f, 6) != 0; r.lang = Str(f, 7); r.theme = Str(f, 8);
        m_tmpRooms.push_back(r);
    }
    else if (c == "ROOMEND") { rooms = m_tmpRooms; roomsUpdated = true; }
    else if (c == "JOINED") {
        ResetRoom();
        inRoom = true; roomId = Str(f, 1); roomName = Str(f, 2);
        roomCode = Str(f, 3); if (roomCode == "-") roomCode.clear();
        isHost = ToInt(f, 4) != 0; isPrivate = ToInt(f, 5) != 0;
        roomLang = Str(f, 6); roomTheme = Str(f, 7);
    }
    else if (c == "LEFT") { ResetRoom(); }
    else if (c == "HOST") { isHost = true; AddChat(1, "", "Voce agora e o dono da sala"); }
    else if (c == "PLAYERS") {
        int n = ToInt(f, 1);
        players.clear();
        for (int i = 0; i < n; i++) {
            size_t b = 2 + (size_t)i * 5;
            if (b + 4 >= f.size()) break;   // mensagem incompleta
            GPlayer p; p.id = Str(f, b); p.nick = Str(f, b + 1); p.score = ToInt(f, b + 2);
            p.drawing = ToInt(f, b + 3) != 0; p.host = ToInt(f, b + 4) != 0;
            players.push_back(p);
        }
    }
    else if (c == "STATE") {
        std::string ph = Str(f, 1);
        phase = ph == "draw" ? GPH_DRAW : (ph == "between" ? GPH_BETWEEN : GPH_LOBBY);
        round = ToInt(f, 2); totalRounds = ToInt(f, 3); timeLeft = ToInt(f, 4);
        if (phase != GPH_DRAW) { word.clear(); }
    }
    else if (c == "TIME") { timeLeft = ToInt(f, 1); }
    else if (c == "WORD") { word = Str(f, 1); hint.clear(); }
    else if (c == "HINT") { hint = Str(f, 1); word.clear(); }
    else if (c == "STROKE") {
        GStroke s; s.x1 = ToInt(f, 1); s.y1 = ToInt(f, 2); s.x2 = ToInt(f, 3); s.y2 = ToInt(f, 4);
        s.color = ToInt(f, 5); s.size = ToInt(f, 6);
        if (newStrokes.size() < 8000) newStrokes.push_back(s);
    }
    else if (c == "CLEAR") { clearRequested = true; newStrokes.clear(); }
    else if (c == "CHAT") { AddChat(0, Str(f, 1), Str(f, 2)); }
    else if (c == "SYS") { AddChat(1, "", Str(f, 1)); }
    else if (c == "CORRECT") { AddChat(2, Str(f, 1), "acertou! +" + Str(f, 2)); }
    else if (c == "CLOSE") { AddChat(3, "", "Quase la!"); }
    else if (c == "ROUNDEND") { evRoundEnd = true; roundEndWord = Str(f, 1); roundEndWhy = Str(f, 2); hint.clear(); word.clear(); }
    else if (c == "GAMEEND") { evGameEnd = true; gameEndWhy = Str(f, 1); hint.clear(); word.clear(); }
    else if (c == "ERR") { SetError(Str(f, 1)); }
    // PONG: ignorado
}

// ---------------- acoes ----------------
void GarticClient::RefreshRooms() { if (m_conn == C_ONLINE) SendLine("LIST"); }
void GarticClient::CreateRoom(const std::string& name, int maxPlayers, bool priv, const std::string& pass, const char* lang, const char* theme) {
    if (m_conn != C_ONLINE) return;
    std::vector<std::string> f;
    f.push_back("CREATE"); f.push_back(name.empty() ? std::string("Sala") : name);
    f.push_back(GarticInt(maxPlayers)); f.push_back(priv ? "1" : "0"); f.push_back(pass.empty() ? std::string("-") : pass);
    f.push_back(lang ? lang : "pt"); f.push_back(theme ? theme : "todos");
    SendFields(f);
}
void GarticClient::JoinRoom(const std::string& id, const std::string& pass) {
    if (m_conn == C_ONLINE) SendLine("JOIN", id, pass.empty() ? std::string("-") : pass);
}
void GarticClient::JoinCode(const std::string& code) { if (m_conn == C_ONLINE) SendLine("JOINCODE", code); }
void GarticClient::QuickMatch(const char* lang) { if (m_conn == C_ONLINE) SendLine("QUICK", lang ? lang : "pt"); }
void GarticClient::LeaveRoom() { if (m_conn == C_ONLINE) SendLine("LEAVE"); }
void GarticClient::StartGame() { if (m_conn == C_ONLINE) SendLine("START"); }
void GarticClient::SendStroke(const GStroke& s) {
    if (m_conn != C_ONLINE) return;
    std::vector<std::string> f;
    f.push_back("STROKE");
    f.push_back(GarticInt(s.x1)); f.push_back(GarticInt(s.y1)); f.push_back(GarticInt(s.x2)); f.push_back(GarticInt(s.y2));
    f.push_back(GarticInt(s.color)); f.push_back(GarticInt(s.size));
    SendFields(f);
}
void GarticClient::SendClear() { if (m_conn == C_ONLINE) SendLine("CLEAR"); }
void GarticClient::SendGuess(const std::string& t) { if (m_conn == C_ONLINE && !t.empty()) SendLine("GUESS", t); }
