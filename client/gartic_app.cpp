// gartic_app.cpp
#include "gartic_app.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <algorithm>

#if defined(_MSC_VER)
#define snprintf _snprintf
#endif

// ---------------- cores ----------------
static const unsigned C_BG    = 0xFF171A26;
static const unsigned C_PANEL = 0xFF232839;
static const unsigned C_PANEL2= 0xFF2D3348;
static const unsigned C_TEXT  = 0xFFECEFF1;
static const unsigned C_DIM   = 0xFF90A4AE;
static const unsigned C_ACC   = 0xFF4FC3F7;
static const unsigned C_SEL   = 0xFF3F51B5;
static const unsigned C_OK    = 0xFF66BB6A;
static const unsigned C_ERR   = 0xFFEF5350;
static const unsigned C_GOLD  = 0xFFFFCA28;

static const unsigned kPalette[16] = {
    0xFFFFFFFF, 0xFF000000, 0xFFE53935, 0xFFFB8C00, 0xFFFDD835, 0xFF7CB342, 0xFF2E7D32, 0xFF00ACC1,
    0xFF1E88E5, 0xFF283593, 0xFF8E24AA, 0xFFF06292, 0xFF6D4C41, 0xFF757575, 0xFFBDBDBD, 0xFFFFCC80
};

static std::string Trunc(const std::string& s, size_t n) { return s.size() <= n ? s : s.substr(0, n); }
static float Dead(float v) { return fabsf(v) < 0.18f ? 0.0f : v; }

// ---------------- construcao ----------------
GarticApp::GarticApp()
    : m_prevA(false), m_prevB(false), m_prevX(false), m_prevY(false), m_prevLB(false), m_prevRB(false),
      m_prevStart(false), m_prevBack(false),
      nUp(false), nDown(false), nLeft(false), nRight(false), pA(false), pB(false), pX(false), pY(false),
      pLB(false), pRB(false), pStart(false), pBack(false), m_now(0), m_dt(16),
      m_oskOpen(false), m_oskPurpose(P_NONE), m_oskMax(0), m_oskCx(0), m_oskCy(0),
      m_screen(SC_CONNECT), m_sel(2), m_host(GARTIC_DEFAULT_HOST), m_nick("Jogador"), m_port(GARTIC_DEFAULT_PORT),
      m_lastRoomsReq(0), m_cMax(8), m_cPrivate(false),
      m_curX(500), m_curY(500), m_color(1), m_size(2), m_penDown(false), m_penValid(false),
      m_penX(0), m_penY(0), m_penSendMs(0), m_canvasDirty(true), m_overlayKind(0), m_overlayUntil(0)
{
    m_canvas.assign(CW * CH, 0xFFFFFFFF);
}

void GarticApp::SetDefaults(const char* host, int port, const char* nick) {
    if (host && *host) m_host = host;
    if (port > 0) m_port = port;
    if (nick && *nick) m_nick = nick;
}

bool GarticApp::Repeat(bool now, Rep& r, unsigned t) {
    if (!now) { r.held = false; return false; }
    if (!r.held) { r.held = true; r.next = t + 350; return true; }
    if (t >= r.next) { r.next = t + 90; return true; }
    return false;
}

// ---------------- canvas ----------------
void GarticApp::CanvasClear() { std::fill(m_canvas.begin(), m_canvas.end(), 0xFFFFFFFFu); m_canvasDirty = true; }

void GarticApp::CanvasSeg(const GStroke& s) {
    int x1 = s.x1 * (CW - 1) / 1000, y1 = s.y1 * (CH - 1) / 1000;
    int x2 = s.x2 * (CW - 1) / 1000, y2 = s.y2 * (CH - 1) / 1000;
    int rad = s.size < 0 ? 0 : (s.size > 7 ? 7 : s.size);
    unsigned col = kPalette[s.color & 15];
    int dx = abs(x2 - x1), dy = -abs(y2 - y1), sx = x1 < x2 ? 1 : -1, sy = y1 < y2 ? 1 : -1, err = dx + dy;
    for (int guard = 0; guard < 2000; guard++) {
        for (int oy = -rad; oy <= rad; oy++)
            for (int ox = -rad; ox <= rad; ox++) {
                if (ox * ox + oy * oy > rad * rad + rad) continue;
                int px = x1 + ox, py = y1 + oy;
                if (px >= 0 && px < CW && py >= 0 && py < CH) m_canvas[py * CW + px] = col;
            }
        if (x1 == x2 && y1 == y2) break;
        int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x1 += sx; }
        if (e2 <= dx) { err += dx; y1 += sy; }
    }
    m_canvasDirty = true;
}

// ---------------- teclado na tela ----------------
static const char* kRows[4] = { "1234567890", "qwertyuiop", "asdfghjkl.", "zxcvbnm-_," };
static const char* kBtns[4] = { "ESPACO", "APAGAR", "OK", "CANCELAR" };

void GarticApp::OskOpen(OskPurpose p, const char* title, const std::string& initial, int maxLen) {
    m_oskOpen = true; m_oskPurpose = p; m_oskTitle = title; m_oskText = initial; m_oskMax = maxLen;
    m_oskCx = 0; m_oskCy = 1;
}

void GarticApp::OskFinish(bool ok) {
    m_oskOpen = false;
    if (!ok) { m_pendingJoinId.clear(); return; }
    std::string t = m_oskText;
    switch (m_oskPurpose) {
    case P_IP: if (!t.empty()) m_host = t; break;
    case P_NICK: if (!t.empty()) m_nick = t; break;
    case P_ROOMNAME: m_cName = t; break;
    case P_ROOMPASS: m_cPass = t; break;
    case P_JOINPASS: if (!m_pendingJoinId.empty()) client.JoinRoom(m_pendingJoinId, t); m_pendingJoinId.clear(); break;
    case P_CODE: if (t.size() >= 4) client.JoinCode(t); break;
    case P_GUESS: client.SendGuess(t); break;
    default: break;
    }
}

void GarticApp::OskUpdate() {
    int cols = (m_oskCy < 4) ? 10 : 4;
    if (nLeft)  m_oskCx = (m_oskCx + cols - 1) % cols;
    if (nRight) m_oskCx = (m_oskCx + 1) % cols;
    if (nUp || nDown) {
        int old = m_oskCy;
        m_oskCy = nUp ? (old + 4) % 5 : (old + 1) % 5;
        if (old < 4 && m_oskCy == 4)      m_oskCx = std::min(3, m_oskCx * 4 / 10);     // vai para a linha de botoes
        else if (old == 4 && m_oskCy < 4) m_oskCx = std::min(9, m_oskCx * 10 / 4 + 1); // volta para as letras
    }
    cols = (m_oskCy < 4) ? 10 : 4;
    if (m_oskCx >= cols) m_oskCx = cols - 1;

    if (pX && !m_oskText.empty()) m_oskText.erase(m_oskText.size() - 1);
    if (pY && (int)m_oskText.size() < m_oskMax) m_oskText += ' ';
    if (pStart) { OskFinish(true); return; }
    if (pB) { OskFinish(false); return; }
    if (pA) {
        if (m_oskCy < 4) {
            char c = kRows[m_oskCy][m_oskCx];
            if ((int)m_oskText.size() < m_oskMax) m_oskText += c;
        } else {
            switch (m_oskCx) {
            case 0: if ((int)m_oskText.size() < m_oskMax) m_oskText += ' '; break;
            case 1: if (!m_oskText.empty()) m_oskText.erase(m_oskText.size() - 1); break;
            case 2: OskFinish(true); return;
            case 3: OskFinish(false); return;
            }
        }
    }
}

void GarticApp::OskRender(GRenderer& r) {
    r.FillRect(0, 0, 1280, 720, 0xE0000000);
    r.FillRect(240, 110, 800, 500, C_PANEL);
    r.FillRect(240, 110, 800, 6, C_ACC);
    r.Text(270, 136, m_oskTitle.c_str(), C_TEXT, 3);
    r.FillRect(270, 190, 740, 56, 0xFF10131D);
    std::string shown = m_oskText;
    if ((m_now / 400) % 2 == 0) shown += "_";
    r.Text(284, 206, Trunc(shown, 36).c_str(), C_ACC, 3);
    for (int row = 0; row < 4; row++)
        for (int col = 0; col < 10; col++) {
            int x = 280 + col * 72, y = 270 + row * 62;
            bool sel = (m_oskCy == row && m_oskCx == col);
            r.FillRect(x, y, 66, 56, sel ? C_SEL : C_PANEL2);
            char ch[2] = { kRows[row][col], 0 };
            r.Text(x + 33 - r.TextWidth(ch, 3) / 2, y + 17, ch, C_TEXT, 3);
        }
    int bx = 280;
    int bw[4] = { 170, 170, 140, 200 };
    for (int i = 0; i < 4; i++) {
        bool sel = (m_oskCy == 4 && m_oskCx == i);
        r.FillRect(bx, 270 + 4 * 62, bw[i], 56, sel ? C_SEL : C_PANEL2);
        r.Text(bx + bw[i] / 2 - r.TextWidth(kBtns[i], 2) / 2, 270 + 4 * 62 + 20, kBtns[i], C_TEXT, 2);
        bx += bw[i] + 8;
    }
    r.Text(270, 584, "A: DIGITAR   X: APAGAR   Y: ESPACO   START: OK   B: CANCELAR", C_DIM, 2);
}

// ---------------- Update ----------------
void GarticApp::Update(const GInput& in) {
    unsigned t = GarticTickMs();
    m_dt = m_now ? (t - m_now) : 16;
    if (m_dt > 100) m_dt = 100;
    m_now = t;

    client.Update();

    // pulsos de botao
    bool useStick = (m_screen != SC_ROOM) || m_oskOpen;
    bool su = in.up    || (useStick && in.ly >  0.6f);
    bool sd = in.down  || (useStick && in.ly < -0.6f);
    bool sl = in.left  || (useStick && in.lx < -0.6f);
    bool sr = in.right || (useStick && in.lx >  0.6f);
    nUp = Repeat(su, m_rUp, t); nDown = Repeat(sd, m_rDown, t);
    nLeft = Repeat(sl, m_rLeft, t); nRight = Repeat(sr, m_rRight, t);
    pA = in.a && !m_prevA; pB = in.b && !m_prevB; pX = in.x && !m_prevX; pY = in.y && !m_prevY;
    pLB = in.lb && !m_prevLB; pRB = in.rb && !m_prevRB; pStart = in.start && !m_prevStart; pBack = in.back && !m_prevBack;
    m_prevA = in.a; m_prevB = in.b; m_prevX = in.x; m_prevY = in.y;
    m_prevLB = in.lb; m_prevRB = in.rb; m_prevStart = in.start; m_prevBack = in.back;

    // transicoes de conexao / sala
    if (client.evClose) {
        client.evClose = false;
        m_oskOpen = false;
        m_screen = SC_CONNECT; m_sel = 2;
    }
    if (client.GetConn() == GarticClient::C_ONLINE && m_screen == SC_CONNECT) {
        m_screen = SC_MENU; m_sel = 0; client.RefreshRooms(); m_lastRoomsReq = t;
    }
    if (client.inRoom && m_screen != SC_ROOM) {
        m_screen = SC_ROOM; m_oskOpen = false; m_overlayKind = 0;
        m_curX = 500; m_curY = 500; m_penValid = false; m_color = 1; m_size = 2;
    }
    if (!client.inRoom && m_screen == SC_ROOM) {
        m_screen = SC_MENU; m_sel = 0; m_oskOpen = false; client.RefreshRooms(); m_lastRoomsReq = t;
    }

    // canvas recebido da rede
    if (client.clearRequested) { CanvasClear(); client.clearRequested = false; }
    if (!client.newStrokes.empty()) {
        for (size_t i = 0; i < client.newStrokes.size(); i++) CanvasSeg(client.newStrokes[i]);
        client.newStrokes.clear();
    }

    // avisos de fim de rodada / jogo
    if (client.evRoundEnd) {
        client.evRoundEnd = false;
        m_overlayKind = 1; m_overlayUntil = t + 4500;
        m_overlayText = "A palavra era: " + client.roundEndWord;
        m_overlayText2 = client.roundEndWhy;
    }
    if (client.evGameEnd) {
        client.evGameEnd = false;
        m_overlayKind = 2; m_overlayUntil = t + 8000;
        m_overlayText = "FIM DE JOGO"; m_overlayText2 = client.gameEndWhy;
    }
    if (m_overlayKind && t > m_overlayUntil) m_overlayKind = 0;

    if (m_oskOpen) { OskUpdate(); return; }

    switch (m_screen) {
    case SC_CONNECT: UpdateConnect(); break;
    case SC_MENU:    UpdateMenu(); break;
    case SC_ROOMS:   UpdateRooms(); break;
    case SC_CREATE:  UpdateCreate(); break;
    case SC_ROOM:    UpdateRoom(in); break;
    }
}

void GarticApp::UpdateConnect() {
    bool connecting = client.GetConn() == GarticClient::C_CONNECTING;
    if (connecting) { if (pB) client.Disconnect(); return; }
    if (nUp)   m_sel = (m_sel + 2) % 3;
    if (nDown) m_sel = (m_sel + 1) % 3;
    if (pA) {
        if (m_sel == 0) OskOpen(P_IP, "IP DO SERVIDOR", m_host, 15);
        else if (m_sel == 1) OskOpen(P_NICK, "SEU NOME (ATE 12 LETRAS)", m_nick, 12);
        else client.Connect(m_host.c_str(), m_port, m_nick.c_str());
    }
}

void GarticApp::UpdateMenu() {
    if (nUp)   m_sel = (m_sel + 4) % 5;
    if (nDown) m_sel = (m_sel + 1) % 5;
    if (pB) { client.Disconnect(); m_screen = SC_CONNECT; m_sel = 2; return; }
    if (!pA) return;
    switch (m_sel) {
    case 0: client.QuickMatch(); break;
    case 1: m_screen = SC_ROOMS; m_sel = 0; client.RefreshRooms(); m_lastRoomsReq = m_now; break;
    case 2:
        m_screen = SC_CREATE; m_sel = 0; m_cName = "Sala de " + client.myNick; m_cPass.clear(); m_cMax = 8; m_cPrivate = false; break;
    case 3: OskOpen(P_CODE, "CODIGO DA SALA (4 CARACTERES)", "", 4); break;
    case 4: client.Disconnect(); m_screen = SC_CONNECT; m_sel = 2; break;
    }
}

void GarticApp::UpdateRooms() {
    if (m_now - m_lastRoomsReq > 4000) { client.RefreshRooms(); m_lastRoomsReq = m_now; }
    int n = (int)client.rooms.size();
    if (m_sel >= n) m_sel = n > 0 ? n - 1 : 0;
    if (n > 0 && nUp)   m_sel = (m_sel + n - 1) % n;
    if (n > 0 && nDown) m_sel = (m_sel + 1) % n;
    if (pB) { m_screen = SC_MENU; m_sel = 1; return; }
    if (pX) { client.RefreshRooms(); m_lastRoomsReq = m_now; }
    if (pY) { m_screen = SC_CREATE; m_sel = 0; m_cName = "Sala de " + client.myNick; m_cPass.clear(); m_cMax = 8; m_cPrivate = false; return; }
    if (pA && n > 0) {
        const GRoom& r = client.rooms[m_sel];
        if (r.locked) { m_pendingJoinId = r.id; OskOpen(P_JOINPASS, "SENHA DA SALA", "", 12); }
        else client.JoinRoom(r.id, "");
    }
}

void GarticApp::UpdateCreate() {
    if (nUp)   m_sel = (m_sel + 5) % 6;
    if (nDown) m_sel = (m_sel + 1) % 6;
    if (pB) { m_screen = SC_MENU; m_sel = 2; return; }
    if (m_sel == 1) {
        if (nLeft && m_cMax > 2) m_cMax--;
        if (nRight && m_cMax < 12) m_cMax++;
    }
    if (m_sel == 2 && (nLeft || nRight)) m_cPrivate = !m_cPrivate;
    if (!pA) return;
    switch (m_sel) {
    case 0: OskOpen(P_ROOMNAME, "NOME DA SALA", m_cName, 20); break;
    case 1: m_cMax = (m_cMax >= 12) ? 2 : m_cMax + 1; break;
    case 2: m_cPrivate = !m_cPrivate; break;
    case 3: if (!m_cPrivate) OskOpen(P_ROOMPASS, "SENHA (VAZIO = SEM SENHA)", m_cPass, 12); break;
    case 4: client.CreateRoom(m_cName, m_cMax, m_cPrivate, m_cPrivate ? std::string() : m_cPass); break;
    case 5: m_screen = SC_MENU; m_sel = 2; break;
    }
}

void GarticApp::UpdateRoom(const GInput& in) {
    if (pBack) { client.LeaveRoom(); return; }
    GPhase ph = client.phase;
    bool drawer = (ph == GPH_DRAW) && client.iAmDrawer();

    if (ph == GPH_LOBBY && pStart && client.isHost) { client.StartGame(); return; }

    if (!drawer) {
        m_penValid = false;
        if (pA || pY) OskOpen(P_GUESS, ph == GPH_DRAW ? "SEU PALPITE" : "MENSAGEM", "", 40);
        return;
    }

    // ---- desenhista ----
    float lx = Dead(in.lx), ly = Dead(in.ly);
    float spd = 700.0f * (float)m_dt / 1000.0f;
    m_curX += lx * spd; m_curY -= ly * spd;
    if (m_curX < 0) m_curX = 0;
    if (m_curX > 1000) m_curX = 1000;
    if (m_curY < 0) m_curY = 0;
    if (m_curY > 1000) m_curY = 1000;
    if (nLeft)  m_color = (m_color + 15) & 15;
    if (nRight) m_color = (m_color + 1) & 15;
    if (pLB && m_size > 0) m_size--;
    if (pRB && m_size < 7) m_size++;
    if (pX) m_color = 0;                                  // borracha
    if (pY) { client.SendClear(); CanvasClear(); m_penValid = false; }

    bool down = in.rt > 0.3f || in.a;
    if (down) {
        GStroke s; s.color = m_color; s.size = m_size;
        if (!m_penValid) {
            m_penValid = true; m_penX = m_curX; m_penY = m_curY; m_penSendMs = m_now;
            s.x1 = s.x2 = (int)m_curX; s.y1 = s.y2 = (int)m_curY;
            CanvasSeg(s); client.SendStroke(s);
        } else {
            float dx = m_curX - m_penX, dy = m_curY - m_penY, d2 = dx * dx + dy * dy;
            if (d2 >= 225.0f || (m_now - m_penSendMs >= 70 && d2 >= 1.0f)) {
                s.x1 = (int)m_penX; s.y1 = (int)m_penY; s.x2 = (int)m_curX; s.y2 = (int)m_curY;
                CanvasSeg(s); client.SendStroke(s);
                m_penX = m_curX; m_penY = m_curY; m_penSendMs = m_now;
            }
        }
    } else if (m_penValid) {
        float dx = m_curX - m_penX, dy = m_curY - m_penY;
        if (dx * dx + dy * dy >= 1.0f) {
            GStroke s; s.color = m_color; s.size = m_size;
            s.x1 = (int)m_penX; s.y1 = (int)m_penY; s.x2 = (int)m_curX; s.y2 = (int)m_curY;
            CanvasSeg(s); client.SendStroke(s);
        }
        m_penValid = false;
    }
}

// ---------------- Render ----------------
void GarticApp::RenderBackground(GRenderer& r, const char* title) {
    r.FillRect(0, 0, 1280, 720, C_BG);
    r.FillRect(0, 0, 1280, 84, C_PANEL);
    r.FillRect(0, 84, 1280, 4, C_ACC);
    r.Text(40, 22, "GARTIC 360", C_ACC, 5);
    if (title) r.Text(1240 - r.TextWidth(title, 3), 32, title, C_TEXT, 3);
}

void GarticApp::Button(GRenderer& r, int x, int y, int w, int h, const char* text, bool sel) {
    r.FillRect(x, y, w, h, sel ? C_SEL : C_PANEL2);
    if (sel) r.FillRect(x, y, 8, h, C_ACC);
    r.Text(x + 28, y + h / 2 - 10, text, C_TEXT, 3);
}

void GarticApp::ErrorBar(GRenderer& r) {
    if (client.lastError.empty() || m_now - client.lastErrorMs > 4000) return;
    r.FillRect(0, 676, 1280, 44, C_ERR);
    r.Text(24, 688, Trunc(client.lastError, 70).c_str(), 0xFFFFFFFF, 3);
}

void GarticApp::Render(GRenderer& r) {
    switch (m_screen) {
    case SC_CONNECT: RenderConnect(r); break;
    case SC_MENU:    RenderMenu(r); break;
    case SC_ROOMS:   RenderRooms(r); break;
    case SC_CREATE:  RenderCreate(r); break;
    case SC_ROOM:    RenderRoom(r); break;
    }
    ErrorBar(r);
    if (m_oskOpen) OskRender(r);
}

void GarticApp::RenderConnect(GRenderer& r) {
    RenderBackground(r, "CONECTAR");
    bool connecting = client.GetConn() == GarticClient::C_CONNECTING;
    r.Text(200, 150, "ENDERECO DO SERVIDOR", C_DIM, 2);
    Button(r, 200, 180, 880, 70, m_host.c_str(), m_sel == 0 && !connecting);
    r.Text(200, 280, "SEU NOME", C_DIM, 2);
    Button(r, 200, 310, 880, 70, m_nick.c_str(), m_sel == 1 && !connecting);
    Button(r, 200, 420, 880, 80, connecting ? "CONECTANDO..." : "CONECTAR", m_sel == 2 || connecting);
    r.Text(200, 540, "CIMA/BAIXO: ESCOLHER    A: SELECIONAR", C_DIM, 2);
    r.Text(200, 570, "USE O IP DO SERVIDOR (EX.: 203.0.113.10), NAO O NOME DO SITE", C_DIM, 2);
}

void GarticApp::RenderMenu(GRenderer& r) {
    RenderBackground(r, client.myNick.c_str());
    const char* items[5] = { "PARTIDA RAPIDA", "SALAS DISPONIVEIS", "CRIAR SALA", "ENTRAR COM CODIGO", "DESCONECTAR" };
    for (int i = 0; i < 5; i++) Button(r, 340, 150 + i * 90, 600, 74, items[i], m_sel == i);
    char buf[64]; snprintf(buf, sizeof(buf), "SALAS ABERTAS AGORA: %d", (int)client.rooms.size());
    r.Text(340, 616, buf, C_DIM, 2);
}

void GarticApp::RenderRooms(GRenderer& r) {
    RenderBackground(r, "SALAS DISPONIVEIS");
    int n = (int)client.rooms.size();
    if (n == 0) {
        r.Text(160, 200, "NENHUMA SALA ABERTA NO MOMENTO", C_TEXT, 3);
        r.Text(160, 250, "CRIE UMA (Y) OU USE PARTIDA RAPIDA NO MENU", C_DIM, 2);
    }
    int first = m_sel >= 7 ? m_sel - 6 : 0;
    for (int i = first; i < n && i < first + 7; i++) {
        const GRoom& rm = client.rooms[i];
        int y = 110 + (i - first) * 74;
        bool sel = (i == m_sel);
        r.FillRect(60, y, 1160, 64, sel ? C_SEL : C_PANEL2);
        if (sel) r.FillRect(60, y, 8, 64, C_ACC);
        r.Text(90, y + 20, Trunc(rm.name, 22).c_str(), C_TEXT, 3);
        char b[32]; snprintf(b, sizeof(b), "%d/%d", rm.cur, rm.max);
        r.Text(700, y + 20, b, C_TEXT, 3);
        if (rm.locked) r.Text(850, y + 20, "SENHA", C_GOLD, 3);
        r.Text(1020, y + 20, rm.playing ? "EM JOGO" : "AGUARDANDO", rm.playing ? C_DIM : C_OK, 2);
    }
    r.Text(60, 656, "A: ENTRAR   X: ATUALIZAR   Y: CRIAR SALA   B: VOLTAR", C_DIM, 2);
}

void GarticApp::RenderCreate(GRenderer& r) {
    RenderBackground(r, "CRIAR SALA");
    char b[64];
    std::string l0 = "NOME: " + Trunc(m_cName, 20);
    snprintf(b, sizeof(b), "JOGADORES: < %d >", m_cMax);
    std::string l2 = std::string("TIPO: < ") + (m_cPrivate ? "PRIVADA (POR CODIGO)" : "PUBLICA") + " >";
    std::string l3 = m_cPrivate ? "SENHA: (NAO PRECISA, USA CODIGO)" : (m_cPass.empty() ? "SENHA: NENHUMA" : "SENHA: " + m_cPass);
    Button(r, 240, 130, 800, 70, l0.c_str(), m_sel == 0);
    Button(r, 240, 215, 800, 70, b, m_sel == 1);
    Button(r, 240, 300, 800, 70, l2.c_str(), m_sel == 2);
    Button(r, 240, 385, 800, 70, l3.c_str(), m_sel == 3);
    Button(r, 240, 490, 390, 80, "CRIAR", m_sel == 4);
    Button(r, 650, 490, 390, 80, "VOLTAR", m_sel == 5);
    r.Text(240, 600, m_cPrivate ? "SALA PRIVADA NAO APARECE NA LISTA. O CODIGO SERA MOSTRADO DENTRO DA SALA." : "SALA PUBLICA APARECE NA LISTA E COMECA SOZINHA COM 2+ JOGADORES.", C_DIM, 1 + 1);
}

void GarticApp::RenderRoom(GRenderer& r) {
    r.FillRect(0, 0, 1280, 720, C_BG);
    r.FillRect(0, 0, 1280, 70, C_PANEL);
    r.Text(24, 12, Trunc(client.roomName, 26).c_str(), C_TEXT, 3);
    if (!client.roomCode.empty()) {
        std::string c = "CODIGO: " + client.roomCode;
        r.Text(24, 42, c.c_str(), C_GOLD, 2);
    } else r.Text(24, 42, client.isPrivate ? "PRIVADA" : "PUBLICA", C_DIM, 2);

    GPhase ph = client.phase;
    char b[64];
    if (ph != GPH_LOBBY) {
        snprintf(b, sizeof(b), "%d", client.timeLeft < 0 ? 0 : client.timeLeft);
        r.Text(640 - r.TextWidth(b, 5) / 2, 16, b, client.timeLeft <= 10 && ph == GPH_DRAW ? C_ERR : C_ACC, 5);
        snprintf(b, sizeof(b), "RODADA %d/%d", client.round, client.totalRounds);
        r.Text(1250 - r.TextWidth(b, 3), 26, b, C_TEXT, 3);
        int w = (ph == GPH_DRAW) ? (1280 * client.timeLeft / 80) : 0;
        r.FillRect(0, 70, 1280, 6, C_PANEL2);
        if (w > 0) r.FillRect(0, 70, w > 1280 ? 1280 : w, 6, client.timeLeft <= 10 ? C_ERR : C_OK);
    }

    bool drawer = (ph == GPH_DRAW) && client.iAmDrawer();

    // ---- area esquerda ----
    if (ph == GPH_LOBBY) {
        r.FillRect(30, 100, 640, 560, C_PANEL);
        if (!client.roomCode.empty()) {
            r.Text(350 - r.TextWidth("CODIGO DA SALA", 3) / 2, 150, "CODIGO DA SALA", C_DIM, 3);
            r.Text(350 - r.TextWidth(client.roomCode.c_str(), 10) / 2, 200, client.roomCode.c_str(), C_GOLD, 10);
            r.Text(350 - r.TextWidth("PASSE ESTE CODIGO AOS AMIGOS", 2) / 2, 300, "PASSE ESTE CODIGO AOS AMIGOS", C_TEXT, 2);
        } else {
            r.Text(350 - r.TextWidth("SALA PUBLICA", 4) / 2, 190, "SALA PUBLICA", C_ACC, 4);
            r.Text(350 - r.TextWidth("COMECA SOZINHA COM 2+ JOGADORES", 2) / 2, 260, "COMECA SOZINHA COM 2+ JOGADORES", C_TEXT, 2);
        }
        const char* st = client.players.size() < 2 ? "AGUARDANDO MAIS JOGADORES..." :
                         (client.isHost ? "APERTE START PARA COMECAR" : "AGUARDANDO O INICIO...");
        r.Text(350 - r.TextWidth(st, 3) / 2, 420, st, client.players.size() < 2 ? C_DIM : C_OK, 3);
        r.Text(350 - r.TextWidth("A/Y: CONVERSAR    BACK: SAIR", 2) / 2, 600, "A/Y: CONVERSAR    BACK: SAIR", C_DIM, 2);
    } else {
        // dica / palavra
        if (ph == GPH_DRAW && !drawer) {
            std::vector<char> hc;
            for (size_t k = 0; k < client.hint.size(); k++) if (client.hint[k] != ' ') hc.push_back(client.hint[k]);
            int cnt = (int)hc.size();
            if (cnt > 0) {
                int slot = 640 / cnt; if (slot > 34) slot = 34; if (slot < 16) slot = 16;
                int ls = slot >= 30 ? 4 : 3;
                int x0 = 350 - cnt * slot / 2;
                for (int k = 0; k < cnt; k++) {
                    int sx = x0 + k * slot;
                    if (hc[k] == '/') continue;                              // espaco entre palavras
                    r.FillRect(sx + 3, 122, slot - 6, 4, C_DIM);             // sublinhado da casa
                    if (hc[k] != '_') {
                        char one[2] = { hc[k], 0 };
                        r.Text(sx + (slot - 5 * ls) / 2, 122 - 7 * ls - 4, one, C_GOLD, ls);
                    }
                }
            }
        } else {
            std::string top = (ph == GPH_DRAW) ? ("DESENHE: " + client.word) : std::string("PROXIMO DESENHISTA...");
            int sc = r.TextWidth(top.c_str(), 3) <= 640 ? 3 : 2;
            r.Text(350 - r.TextWidth(top.c_str(), sc) / 2, 96, top.c_str(), drawer ? C_GOLD : C_TEXT, sc);
        }

        r.FillRect(26, 130, 648, 488, C_PANEL2);
        r.Blit(30, 134, CW, CH, &m_canvas[0], 2);

        if (drawer) {   // cursor
            int cx = 30 + (int)(m_curX * (CW - 1) / 1000.0f) * 2, cy = 134 + (int)(m_curY * (CH - 1) / 1000.0f) * 2;
            r.FillRect(cx - 12, cy - 1, 25, 3, 0xFFFF1744); r.FillRect(cx - 1, cy - 12, 3, 25, 0xFFFF1744);
            // paleta
            for (int i = 0; i < 16; i++) {
                int x = 30 + i * 40;
                if (i == m_color) r.FillRect(x - 3, 624, 38, 38, 0xFFFFFFFF);
                r.FillRect(x, 627, 32, 32, kPalette[i]);
                if (i == 0) r.FillRect(x + 1, 628, 30, 30, 0xFFEEEEEE);
            }
            r.Text(30, 668, "STICK MOVE  RT/A DESENHA  < > COR  LB/RB TAMANHO", C_DIM, 2);
            snprintf(b, sizeof(b), "X BORRACHA  Y LIMPA  BACK SAIR   PINCEL %d", m_size + 1);
            r.Text(30, 690, b, C_DIM, 2);
        } else {
            r.Text(30, 636, "A/Y: DIGITAR PALPITE", C_ACC, 2);
            r.Text(30, 664, "BACK: SAIR DA SALA", C_DIM, 2);
        }

        // avisos sobre o canvas
        if (m_overlayKind == 1) {
            r.FillRect(100, 304, 500, 130, 0xE0101010);
            r.Text(350 - r.TextWidth(m_overlayText.c_str(), 3) / 2, 334, Trunc(m_overlayText, 24).c_str(), C_GOLD, 3);
            r.Text(350 - r.TextWidth(m_overlayText2.c_str(), 2) / 2, 384, Trunc(m_overlayText2, 36).c_str(), C_TEXT, 2);
        }
    }

    // ---- direita: jogadores ----
    r.FillRect(700, 90, 550, 250, C_PANEL);
    r.Text(716, 98, "JOGADORES", C_DIM, 2);
    int n = (int)client.players.size();
    std::vector<int> idx;
    for (int i = 0; i < n; i++) idx.push_back(i);
    for (int i = 0; i < n; i++) for (int j = i + 1; j < n; j++)
        if (client.players[idx[j]].score > client.players[idx[i]].score) std::swap(idx[i], idx[j]);
    for (int k = 0; k < n && k < 8; k++) {
        const GPlayer& p = client.players[idx[k]];
        int y = 122 + k * 26;
        bool me = (p.id == client.myId);
        std::string name = Trunc(p.nick, 12);
        if (p.host) name += " *";
        r.Text(716, y, name.c_str(), me ? C_ACC : C_TEXT, 2);
        if (p.drawing) r.Text(930, y, "DESENHA", C_GOLD, 2);
        snprintf(b, sizeof(b), "%d", p.score);
        r.Text(1230 - r.TextWidth(b, 2), y, b, C_TEXT, 2);
    }
    // ---- direita: chat ----
    r.FillRect(700, 350, 550, 310, C_PANEL);
    r.Text(716, 358, "CHAT", C_DIM, 2);
    int lines = 11, start = (int)client.chat.size() > lines ? (int)client.chat.size() - lines : 0;
    for (int i = start; i < (int)client.chat.size(); i++) {
        const GChat& c = client.chat[i];
        int y = 384 + (i - start) * 24;
        std::string line; unsigned col = C_TEXT;
        if (c.kind == 1) { line = c.text; col = C_DIM; }
        else if (c.kind == 2) { line = c.nick + " " + c.text; col = C_OK; }
        else if (c.kind == 3) { line = c.text; col = C_GOLD; }
        else line = c.nick + ": " + c.text;
        r.Text(716, y, Trunc(line, 40).c_str(), col, 2);
    }

    if (m_overlayKind == 2) {
        r.FillRect(280, 180, 720, 380, 0xF0101010);
        r.FillRect(280, 180, 720, 6, C_GOLD);
        r.Text(640 - r.TextWidth("FIM DE JOGO", 5) / 2, 206, "FIM DE JOGO", C_GOLD, 5);
        for (int k = 0; k < n && k < 5; k++) {
            const GPlayer& p = client.players[idx[k]];
            char l[64]; snprintf(l, sizeof(l), "%d. %s", k + 1, Trunc(p.nick, 12).c_str());
            r.Text(340, 290 + k * 48, l, k == 0 ? C_GOLD : C_TEXT, 3);
            snprintf(l, sizeof(l), "%d", p.score);
            r.Text(940 - r.TextWidth(l, 3), 290 + k * 48, l, k == 0 ? C_GOLD : C_TEXT, 3);
        }
    }
}
