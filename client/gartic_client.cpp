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
GarticClient::GarticClient()
    : roomsUpdated(false), inRoom(false), isHost(false), isPrivate(false),
      phase(GPH_LOBBY), round(0), totalRounds(0), timeLeft(0),
      clearRequested(false), evRoundEnd(false), evGameEnd(false), evClose(false), lastErrorMs(0),
      m_conn(C_OFF), m_hosting(false), m_hasRemote(false), m_joinWait(false), m_joinStart(0), m_joinByCode(false),
      m_listing(false), m_listStart(0), m_quick(false), m_lastDn(0), m_lastPingMs(0), m_rng(0) {}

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

// ---------------- topicos MQTT ----------------
// g360/v1/list/req              todos os donos de sala escutam (pedido de lista)
// g360/v1/list/res/<meuId>      donos respondem so para quem pediu
// g360/v1/r/<sala>/up           jogadores -> dono ("<id>\tCOMANDO\t...")
// g360/v1/r/<sala>/dn/all       dono -> todos     |  .../dn/<id>  dono -> um jogador
std::string GarticClient::T(const std::string& a, const std::string& b, const std::string& c, const std::string& d) {
    return "g360/v1/" + a + b + c + d;
}

static std::string Hex(unsigned v, int n) { char b[16]; sprintf(b, "%08x", v); return std::string(b).substr(8 - n); }

bool GarticClient::Connect(const char* brokers, int port, const char* nick) {
    Disconnect();
    // apelido limpo, como no servidor antigo
    std::string raw = nick ? nick : "", n;
    for (size_t i = 0; i < raw.size() && n.size() < 12; i++) {
        char ch = raw[i];
        if ((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') || ch == '_' || ch == '.' || ch == '-' || ch == ' ') n += ch;
    }
    while (!n.empty() && n[n.size() - 1] == ' ') n.erase(n.size() - 1);
    unsigned seed = GarticTickMs() * 2654435761u;
    for (size_t i = 0; i < raw.size(); i++) seed = seed * 31 + (unsigned char)raw[i];
    int stackVar = 0; seed ^= (unsigned)(size_t)&stackVar;
    m_rng = seed ? seed : 1;
    m_rng ^= m_rng << 13; m_rng ^= m_rng >> 17; m_rng ^= m_rng << 5;
    myId = Hex(m_rng, 8);
    if (n.empty()) n = "Jogador" + GarticInt(100 + (int)(m_rng % 900));
    m_nick = n; myNick = n;
    if (!m_mqtt.Begin(brokers ? brokers : "", port > 0 ? port : 1883, "g360-" + myId)) {
        SetError("Nao foi possivel conectar (sem broker MQTT)"); return false;
    }
    m_conn = C_CONNECTING;
    return true;
}

void GarticClient::Disconnect() {
    if (m_hosting) m_hub.Close("O dono saiu, sala encerrada"), DrainHub();
    m_mqtt.Close();
    m_hosting = false; m_hasRemote = false; m_joinWait = false; m_listing = false; m_quick = false; m_remoteRoom.clear();
    m_conn = C_OFF;
    rooms.clear(); ResetRoom(); myId.clear();
}

void GarticClient::SendCmd(const std::vector<std::string>& f) {
    if (m_conn != C_ONLINE || f.empty()) return;
    unsigned now = GarticTickMs();
    std::vector<std::string> g = f;
    for (size_t i = 0; i < g.size(); i++) for (size_t k = 0; k < g[i].size(); k++) if (g[i][k] == '\t' || g[i][k] == '\r' || g[i][k] == '\n') g[i][k] = ' ';
    if (m_hosting) { m_hub.Handle(myId, g, now); DrainHub(); return; }
    if (m_remoteRoom.empty()) return;
    std::string p = myId;
    for (size_t i = 0; i < g.size(); i++) { p += '\t'; p += g[i]; }
    m_mqtt.Publish(T("r/", m_remoteRoom, "/up"), p);
}
void GarticClient::SendCmd1(const std::string& a) { std::vector<std::string> f; f.push_back(a); SendCmd(f); }
void GarticClient::SendCmd2(const std::string& a, const std::string& b) { std::vector<std::string> f; f.push_back(a); f.push_back(b); SendCmd(f); }

// entrega o que a regra do jogo produziu: para mim (local) e para os outros (MQTT)
void GarticClient::DrainHub() {
    std::vector<HubOut> o; o.swap(m_hub.out);
    if (m_hub.HasRemotePlayers()) m_hasRemote = true;
    for (size_t i = 0; i < o.size(); i++) {
        const std::string& to = o[i].to;
        bool toMe = (to == "*" || to == myId);
        if (toMe) HandleLine(o[i].line);
        if (to == "*") { if (m_hasRemote) m_mqtt.Publish(T("r/", m_hub.RoomId(), "/dn/all"), o[i].line); }
        else if (to != myId) m_mqtt.Publish(T("r/", m_hub.RoomId(), "/dn/", to), o[i].line);
    }
    if (!m_hub.IsOpen() && m_hosting) StopHosting();
}

void GarticClient::NewRoomId(bool priv, std::string& id) {
    static const char* A = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
    int len = priv ? 4 : 6;
    id.clear();
    for (int i = 0; i < len; i++) {
        m_rng ^= m_rng << 13; m_rng ^= m_rng >> 17; m_rng ^= m_rng << 5;
        id += A[(m_rng >> 8) % 32];
    }
}

void GarticClient::StartHosting(const std::string& name, int maxPlayers, bool priv, const std::string& pass, const std::string& lang, const std::string& theme) {
    if (m_hosting) return;
    LeaveRemoteTopics();
    std::string id; NewRoomId(priv, id);
    m_hosting = true; m_hasRemote = false;
    m_mqtt.Subscribe(T("r/", id, "/up"));
    m_mqtt.Subscribe(T("list/req"));
    m_hub.Create(myId, m_nick, id, name, maxPlayers, priv, pass, lang, theme);
    DrainHub();
}

void GarticClient::StopHosting() {
    if (!m_hosting) return;
    m_mqtt.Unsubscribe(T("r/", m_hub.RoomId(), "/up"));
    m_mqtt.Unsubscribe(T("list/req"));
    m_hosting = false; m_hasRemote = false;
}

void GarticClient::LeaveRemoteTopics() {
    if (m_remoteRoom.empty()) return;
    m_mqtt.Unsubscribe(T("r/", m_remoteRoom, "/dn/all"));
    m_mqtt.Unsubscribe(T("r/", m_remoteRoom, "/dn/", myId));
    m_remoteRoom.clear(); m_joinWait = false;
}

void GarticClient::JoinRemote(const std::string& id, const std::string& pass) {
    if (m_conn != C_ONLINE || m_hosting) return;
    LeaveRemoteTopics();
    m_remoteRoom = id;
    m_mqtt.Subscribe(T("r/", id, "/dn/all"));
    m_mqtt.Subscribe(T("r/", id, "/dn/", myId));
    m_joinWait = true; m_joinStart = GarticTickMs(); m_lastDn = m_joinStart; m_lastPingMs = m_joinStart;
    std::vector<std::string> f; f.push_back("JOIN"); f.push_back(m_nick); f.push_back(pass.empty() ? std::string("-") : pass);
    SendCmd(f);
}

void GarticClient::FinishListing() {
    m_listing = false;
    HandleLine("ROOMEND");
    if (!m_quick) return;
    m_quick = false;
    // partida rapida: sala publica, sem senha, mesmo idioma, tema "todos", a mais cheia
    const GRoom* best = 0;
    for (size_t i = 0; i < rooms.size(); i++) {
        const GRoom& r = rooms[i];
        if (r.locked || r.cur >= r.max || r.lang != m_quickLang || r.theme != "todos") continue;
        if (!best || r.cur > best->cur) best = &r;
    }
    if (best) JoinRemote(best->id, std::string());
    else StartHosting("Partida rapida", 8, false, std::string(), m_quickLang, "todos");
}

void GarticClient::PumpMqtt(unsigned now) {
    std::string topic, payload;
    const std::string myRes = T("list/res/", myId);
    while (m_mqtt.Pop(topic, payload)) {
        if (topic == myRes) {
            if (m_listing) HandleLine(payload);
        } else if (topic == T("list/req")) {
            if (m_hosting && m_hub.IsOpen() && payload != myId) {
                std::string l = m_hub.ListLine();
                if (!l.empty()) m_mqtt.Publish(T("list/res/", payload), l);
            }
        } else if (m_hosting && topic == T("r/", m_hub.RoomId(), "/up")) {
            size_t p = payload.find('\t');
            if (p == std::string::npos) continue;
            std::string pid = payload.substr(0, p);
            std::vector<std::string> f; size_t st = p + 1;
            for (;;) {
                size_t q = payload.find('\t', st);
                if (q == std::string::npos) { f.push_back(payload.substr(st)); break; }
                f.push_back(payload.substr(st, q - st)); st = q + 1;
            }
            if (pid.empty() || pid == myId || pid.size() > 16) continue;
            m_hub.Handle(pid, f, now);
        } else if (!m_remoteRoom.empty() && topic.compare(0, T("r/", m_remoteRoom, "/dn/").size(), T("r/", m_remoteRoom, "/dn/")) == 0) {
            m_lastDn = now;
            size_t st = 0;
            while (st <= payload.size()) {
                size_t q = payload.find('\n', st);
                std::string line = payload.substr(st, q == std::string::npos ? std::string::npos : q - st);
                st = (q == std::string::npos) ? payload.size() + 1 : q + 1;
                if (line.empty()) continue;
                if (line.compare(0, 6, "JOINED") == 0) m_joinWait = false;
                if (line.compare(0, 3, "ERR") == 0 && !inRoom) { m_joinWait = false; LeaveRemoteTopics(); }
                HandleLine(line);
                if (line.compare(0, 6, "CLOSED") == 0 || line.compare(0, 4, "LEFT") == 0) LeaveRemoteTopics();
            }
        }
    }
}

void GarticClient::Update() {
    if (m_conn == C_OFF) return;
    unsigned now = GarticTickMs();
    GarticMqtt::State st = m_mqtt.Update();
    if (m_conn == C_CONNECTING) {
        if (st == GarticMqtt::M_OFF) { m_conn = C_OFF; SetError("Nao conectou no servidor MQTT (sem internet?)"); evClose = true; return; }
        if (st == GarticMqtt::M_READY) {
            m_conn = C_ONLINE; m_lastPingMs = now;
            m_mqtt.Subscribe(T("list/res/", myId));
            HandleLine("WELCOME\t" + myId + "\t" + m_nick);
            RefreshRooms();
        }
        return;
    }
    if (st != GarticMqtt::M_READY) {      // caiu depois de conectar
        if (m_hub.IsOpen()) { m_hub.Close("Conexao perdida"); m_hub.out.clear(); }   // nao deixa sala fantasma aberta
        m_hosting = false; m_hasRemote = false; m_remoteRoom.clear(); m_joinWait = false; m_listing = false; m_quick = false;
        m_conn = C_OFF; ResetRoom(); SetError("Conexao perdida"); evClose = true; return;
    }
    PumpMqtt(now);
    if (m_hosting) { m_hub.Update(now); DrainHub(); }
    if (m_listing && now - m_listStart > 1500) FinishListing();
    if (m_joinWait && now - m_joinStart > 4000) {
        m_joinWait = false;
        SetError(m_joinByCode ? "Codigo invalido ou sala fechada" : "A sala nao respondeu");
        LeaveRemoteTopics();
    }
    if (!m_hosting && inRoom && !m_remoteRoom.empty()) {
        if (now - m_lastPingMs > 5000) { m_lastPingMs = now; SendCmd1("PING"); }
        if (now - m_lastDn > 15000) {     // o dono sumiu
            LeaveRemoteTopics(); ResetRoom(); SetError("O dono da sala desconectou");
        }
    }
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
        if (iAmDrawer()) return;   // o desenhista ja desenhou na propria tela
        GStroke s; s.x1 = ToInt(f, 1); s.y1 = ToInt(f, 2); s.x2 = ToInt(f, 3); s.y2 = ToInt(f, 4);
        s.color = ToInt(f, 5); s.size = ToInt(f, 6);
        if (newStrokes.size() < 8000) newStrokes.push_back(s);
    }
    else if (c == "CLEAR") { clearRequested = true; newStrokes.clear(); }
    else if (c == "CLEARD") { if (!iAmDrawer()) { clearRequested = true; newStrokes.clear(); } }
    else if (c == "CLOSED") { ResetRoom(); SetError(Str(f, 1)); }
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
void GarticClient::RefreshRooms() {
    if (m_conn != C_ONLINE || m_listing) return;
    m_listing = true; m_listStart = GarticTickMs();
    HandleLine("ROOMLIST");
    m_mqtt.Publish(T("list/req"), myId);
}
void GarticClient::CreateRoom(const std::string& name, int maxPlayers, bool priv, const std::string& pass, const char* lang, const char* theme) {
    if (m_conn != C_ONLINE) return;
    StartHosting(name.empty() ? std::string("Sala") : name, maxPlayers, priv, pass, lang ? lang : "pt", theme ? theme : "todos");
}
void GarticClient::JoinRoom(const std::string& id, const std::string& pass) { m_joinByCode = false; JoinRemote(id, pass); }
void GarticClient::JoinCode(const std::string& code) {
    std::string c;
    for (size_t i = 0; i < code.size() && c.size() < 4; i++) {
        char ch = code[i]; if (ch >= 'a' && ch <= 'z') ch = ch - 'a' + 'A';
        if ((ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9')) c += ch;
    }
    if (c.size() < 4) { SetError("Codigo invalido"); return; }
    m_joinByCode = true; JoinRemote(c, std::string());
}
void GarticClient::QuickMatch(const char* lang) {
    if (m_conn != C_ONLINE) return;
    m_quick = true; m_quickLang = (lang && std::string(lang) == "es") ? "es" : "pt";
    if (m_listing) return;       // a busca em andamento decide
    RefreshRooms();
}
void GarticClient::LeaveRoom() {
    if (m_conn != C_ONLINE) return;
    if (m_hosting) { m_hub.Close("O dono saiu, sala encerrada"); DrainHub(); return; }
    if (!m_remoteRoom.empty()) {
        SendCmd1("LEAVE");
        LeaveRemoteTopics();
    }
    ResetRoom();
}
void GarticClient::StartGame() { SendCmd1("START"); }
void GarticClient::SendStroke(const GStroke& s) {
    std::vector<std::string> f;
    f.push_back("STROKE");
    f.push_back(GarticInt(s.x1)); f.push_back(GarticInt(s.y1)); f.push_back(GarticInt(s.x2)); f.push_back(GarticInt(s.y2));
    f.push_back(GarticInt(s.color)); f.push_back(GarticInt(s.size));
    SendCmd(f);
}
void GarticClient::SendClear() { SendCmd1("CLEAR"); }
void GarticClient::SendGuess(const std::string& t) { if (!t.empty()) SendCmd2("GUESS", t); }
