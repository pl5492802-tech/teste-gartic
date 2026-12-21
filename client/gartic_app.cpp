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
static unsigned C_BG    = 0xFF171A26;
static unsigned C_PANEL = 0xFF232839;
static unsigned C_PANEL2= 0xFF2D3348;
static unsigned C_TEXT  = 0xFFECEFF1;
static unsigned C_DIM   = 0xFF90A4AE;
static unsigned C_ACC   = 0xFF4FC3F7;
static unsigned C_SEL   = 0xFF3F51B5;
static unsigned C_OK    = 0xFF66BB6A;
static unsigned C_ERR   = 0xFFEF5350;
static unsigned C_GOLD  = 0xFFFFCA28;

static const unsigned kPalette[16] = {
    0xFFFFFFFF, 0xFF000000, 0xFFE53935, 0xFFFB8C00, 0xFFFDD835, 0xFF7CB342, 0xFF2E7D32, 0xFF00ACC1,
    0xFF1E88E5, 0xFF283593, 0xFF8E24AA, 0xFFF06292, 0xFF6D4C41, 0xFF757575, 0xFFBDBDBD, 0xFFFFCC80
};

static const unsigned C_BLUE_BORDER = 0xFF2F5BE0;
static const unsigned C_CARD = 0xFFF7F8FF;

static void SetTheme(bool light) {
    if (light) {
        C_BG = 0xFFF1F3FF; C_PANEL = 0xFFFFFFFF; C_PANEL2 = 0xFFE8ECFF; C_TEXT = 0xFF1B2A7A; C_DIM = 0xFF6874B8;
        C_ACC = 0xFF2F6BFF; C_SEL = 0xFF1E88FF; C_OK = 0xFF16A765; C_ERR = 0xFFE5334A; C_GOLD = 0xFFE59500;
    } else {
        C_BG = 0xFF2A20C0; C_PANEL = 0xFF2A1FB5; C_PANEL2 = 0xFF2A1FB5; C_TEXT = 0xFFFFFFFF; C_DIM = 0xFFC4C6FF;
        C_ACC = 0xFF8FD0FF; C_SEL = 0xFF1E88FF; C_OK = 0xFF4CE08A; C_ERR = 0xFFFF5470; C_GOLD = 0xFFFFD43B;
    }
}


// ---------------- idioma ----------------
static int g_lang = 0;   // 0 = portugues, 1 = espanhol

struct TrPair { const char* pt; const char* es; };
static const TrPair kTrExact[] = {
    { "A/Y: CONVERSAR     BACK: SAIR", "A/Y: CHARLAR     BACK: SALIR" },
    { "A/Y: DIGITAR PALPITE", "A/Y: ESCRIBIR RESPUESTA" },
    { "A/Y: DIGITE UMA MENSAGEM...", "A/Y: ESCRIBE UN MENSAJE..." },
    { "A: DIGITAR  X: APAGAR  Y: ESPAÇO  START: OK  B: CANCELAR", "A: ESCRIBIR  X: BORRAR  Y: ESPACIO  START: OK  B: CANCELAR" },
    { "A: ENTRAR   X: ATUALIZAR   Y: CRIAR SALA   B: VOLTAR", "A: ENTRAR   X: ACTUALIZAR   Y: CREAR SALA   B: VOLVER" },
    { "AGUARDANDO MAIS JOGADORES...", "ESPERANDO MÁS JUGADORES..." },
    { "AGUARDANDO O INÍCIO...", "ESPERANDO EL INICIO..." },
    { "AGUARDANDO", "ESPERANDO" },
    { "APAGAR", "BORRAR" },
    { "APERTE START PARA COMEÇAR", "PULSA START PARA EMPEZAR" },
    { "BACK: SAIR DA SALA", "BACK: SALIR DE LA SALA" },
    { "CIMA/BAIXO: ESCOLHER    A: SELECIONAR", "ARRIBA/ABAJO: ELEGIR    A: SELECCIONAR" },
    { "CODIGO DA SALA (4 CARACTERES)", "CÓDIGO DE LA SALA (4 CARACTERES)" },
    { "COMEÇA SOZINHA COM 2+ JOGADORES", "EMPIEZA SOLA CON 2+ JUGADORES" },
    { "CONFIGURAÇÕES", "CONFIGURACIÓN" },
    { "COR INICIAL DO PINCEL", "COLOR INICIAL DEL PINCEL" },
    { "CRIAR SALA", "CREAR SALA" },
    { "CRIAR", "CREAR" },
    { "CRIE UMA (Y) OU USE PARTIDA RÁPIDA NO MENU", "CREA UNA (Y) O USA PARTIDA RÁPIDA EN EL MENÚ" },
    { "DESENHA", "DIBUJA" },
    { "DICAS DE CONTROLE: < DESLIGADAS >", "AYUDA DE CONTROLES: < DESACTIVADA >" },
    { "DICAS DE CONTROLE: < LIGADAS >", "AYUDA DE CONTROLES: < ACTIVADA >" },
    { "EM JOGO", "EN JUEGO" },
    { "ENDEREÇO DO SERVIDOR", "DIRECCIÓN DEL SERVIDOR" },
    { "ENTRAR COM CÓDIGO", "ENTRAR CON CÓDIGO" },
    { "ESPACO", "ESPACIO" },
    { "ESQUERDA/DIREITA: MUDAR    A: PRÓXIMO    B: VOLTAR", "IZQUIERDA/DERECHA: CAMBIAR    A: SIGUIENTE    B: VOLVER" },
    { "FIM DE JOGO", "FIN DEL JUEGO" },
    { "JOGADORES", "JUGADORES" },
    { "MENSAGEM", "MENSAJE" },
    { "NENHUMA SALA ABERTA NO MOMENTO", "NINGUNA SALA ABIERTA EN ESTE MOMENTO" },
    { "NOME DA SALA", "NOMBRE DE LA SALA" },
    { "PASSE ESTE CÓDIGO AOS AMIGOS", "PASA ESTE CÓDIGO A TUS AMIGOS" },
    { "PRÓXIMO DESENHISTA...", "SIGUIENTE DIBUJANTE..." },
    { "SALA PRIVADA NÃO APARECE NA LISTA. O CÓDIGO SERÁ MOSTRADO DENTRO DA SALA.", "LA SALA PRIVADA NO APARECE EN LA LISTA. EL CÓDIGO SE MOSTRARÁ DENTRO DE LA SALA." },
    { "SALA PÚBLICA APARECE NA LISTA E COMEÇA SOZINHA COM 2+ JOGADORES.", "LA SALA PÚBLICA APARECE EN LA LISTA Y EMPIEZA SOLA CON 2+ JUGADORES." },
    { "SALAS DISPONÍVEIS", "SALAS DISPONIBLES" },
    { "SENHA (VAZIO = SEM SENHA)", "CONTRASEÑA (VACÍO = SIN CONTRASEÑA)" },
    { "SENHA DA SALA", "CONTRASEÑA DE LA SALA" },
    { "SENHA", "CLAVE" },
    { "SENHA: NENHUMA", "CONTRASEÑA: NINGUNA" },
    { "SENHA: (NÃO PRECISA, USA CÓDIGO)", "CONTRASEÑA: (NO HACE FALTA, USA CÓDIGO)" },
    { "SEU NOME (ATE 12 LETRAS)", "TU NOMBRE (HASTA 12 LETRAS)" },
    { "SEU NOME", "TU NOMBRE" },
    { "SEU PALPITE", "TU RESPUESTA" },
    { "STICK MOVE  RT/A DESENHA  < > COR  LB/RB TAMANHO", "STICK MOVER  RT/A DIBUJA  < > COLOR  LB/RB TAMAÑO" },
    { "USE O IP DO SERVIDOR (EX.: 203.0.113.10), NÃO O NOME DO SITE", "USA LA IP DEL SERVIDOR (EJ.: 203.0.113.10), NO EL NOMBRE DEL SITIO" },
    { "VOLTAR", "VOLVER" },
    { "Jogador", "Jugador" },
    // mensagens do servidor / cliente
    { "Jogo iniciado!", "¡Juego iniciado!" },
    { "Voce agora e o dono da sala", "Ahora eres el dueño de la sala" },
    { "Quase la!", "¡Casi!" },
    { "Todos acertaram", "Todos acertaron" },
    { "Tempo esgotado", "Se acabó el tiempo" },
    { "O desenhista saiu", "El dibujante salió" },
    { "Jogadores insuficientes", "Jugadores insuficientes" },
    { "Fim de jogo", "Fin del juego" },
    { "Sala cheia", "Sala llena" },
    { "Nao foi possivel criar a sala", "No se pudo crear la sala" },
    { "Sala nao encontrada", "Sala no encontrada" },
    { "Senha incorreta", "Contraseña incorrecta" },
    { "Codigo invalido", "Código inválido" },
    { "Servidor cheio", "Servidor lleno" },
    { "So o dono inicia", "Solo el dueño inicia" },
    { "Precisa de 2 jogadores", "Se necesitan 2 jugadores" },
    { "Comando desconhecido", "Comando desconocido" },
    { "Conexao perdida", "Conexión perdida" },
    { "Dados invalidos do servidor", "Datos inválidos del servidor" },
    { "Falha ao conectar no servidor", "Error al conectar con el servidor" },
    { "Nao foi possivel conectar (confira o endereco do servidor)", "No se pudo conectar (revisa la dirección del servidor)" },
    { "NOME OU IP DO SERVIDOR", "NOMBRE O IP DEL SERVIDOR" },
    { "NAO PRECISA DE IP: O JOGO ENTRA SOZINHO NO SERVIDOR ONLINE.", "NO HACE FALTA IP: EL JUEGO ENTRA SOLO AL SERVIDOR ONLINE." },
    { "DEPOIS, CRIE UMA SALA (COM SENHA, SE QUISER) OU ENTRE NA DE UM AMIGO.", "DESPUES, CREA UNA SALA (CON CONTRASENA, SI QUIERES) O ENTRA EN LA DE UN AMIGO." },
    { "A sala nao respondeu", "La sala no responde" },
    { "Codigo invalido ou sala fechada", "Codigo invalido o sala cerrada" },
    { "O dono da sala desconectou", "El dueno de la sala se desconecto" },
    { "O dono saiu, sala encerrada", "El dueno salio, sala cerrada" },
    { "SERVIDOR", "SERVIDOR" },
    { 0, 0 }
};
// troca so o comeco do texto
static const TrPair kTrPrefix[] = {
    { "JOGADORES: < ", "JUGADORES: < " },
    { "VELOCIDADE DO CURSOR: < ", "VELOCIDAD DEL CURSOR: < " },
    { "ZONA MORTA DO ANALÓGICO: < ", "ZONA MUERTA DEL ANALÓGICO: < " },
    { "B BALDE  X BORRACHA  Y LIMPA  BACK SAIR  PINCEL ", "B CUBO  X BORRADOR  Y LIMPIAR  BACK SALIR  PINCEL " },
    { "B PINCEL  X BORRACHA  Y LIMPA  BACK SAIR  BALDE", "B PINCEL  X BORRADOR  Y LIMPIAR  BACK SALIR  CUBO" },
    { "BALDE", "CUBO" },
    { "SALAS ABERTAS AGORA: ", "SALAS ABIERTAS AHORA: " },
    { "A palavra era: ", "La palabra era: " },
    { "A partida comeca em ", "La partida comienza en " },
    { "DESENHE: ", "DIBUJA: " },
    { "RODADA ", "RONDA " },
    { "NOME: ", "NOMBRE: " },
    { "SENHA: ", "CONTRASEÑA: " },
    { 0, 0 }
};
// mensagens do sistema (sem ':' no texto): final ou trecho do meio
static const TrPair kTrTail[] = {
    { " entrou", " entró" },
    { " saiu", " salió" },
    { " esta desenhando", " está dibujando" },
    { 0, 0 }
};
static bool StartsWith(const std::string& s, const char* p) { size_t n = strlen(p); return s.size() >= n && s.compare(0, n, p) == 0; }

static const char* kThemeId[9] = { "todos", "animais", "comida", "objetos", "natureza", "esportes", "fantasia", "transportes", "profissoes" };
static const char* kThemePt[9] = { "TODOS", "ANIMAIS", "COMIDA", "OBJETOS", "NATUREZA", "ESPORTES", "FANTASIA", "TRANSPORTES", "PROFISSÕES" };
static const char* kThemeEs[9] = { "TODOS", "ANIMALES", "COMIDA", "OBJETOS", "NATURALEZA", "DEPORTES", "FANTASÍA", "TRANSPORTES", "PROFESIONES" };
static std::string ThemeLabel(const std::string& id) {
    for (int i = 0; i < 9; i++) if (id == kThemeId[i]) return g_lang ? kThemeEs[i] : kThemePt[i];
    return "TODOS";
}

static std::string Tr(const char* in) {
    if (g_lang == 0) return in;
    std::string s(in);
    for (int i = 0; kTrExact[i].pt; i++) if (s == kTrExact[i].pt) return kTrExact[i].es;
    for (int i = 0; kTrPrefix[i].pt; i++)
        if (StartsWith(s, kTrPrefix[i].pt)) return std::string(kTrPrefix[i].es) + s.substr(strlen(kTrPrefix[i].pt));
    if (s.find(':') == std::string::npos) {
        for (int i = 0; kTrTail[i].pt; i++) {
            size_t n = strlen(kTrTail[i].pt);
            if (s.size() > n && s.compare(s.size() - n, n, kTrTail[i].pt) == 0) return s.substr(0, s.size() - n) + kTrTail[i].es;
        }
        size_t p = s.find(" acertou! +");
        if (p != std::string::npos) return s.substr(0, p) + " ¡acertó! +" + s.substr(p + 11);
    }
    return s;
}

// desenha igual ao renderizador de verdade, so trocando os textos
class LangRenderer : public GRenderer {
public:
    explicit LangRenderer(GRenderer& r) : m(r) {}
    virtual void FillRect(int x, int y, int w, int h, unsigned c) { m.FillRect(x, y, w, h, c); }
    virtual void Text(int x, int y, const char* s, unsigned c, int sc) { m.Text(x, y, Tr(s).c_str(), c, sc); }
    virtual int  TextWidth(const char* s, int sc) { return m.TextWidth(Tr(s).c_str(), sc); }
    virtual void Blit(int x, int y, int w, int h, const unsigned* px, int sc) { m.Blit(x, y, w, h, px, sc); }
    virtual void FillRoundRect(int x, int y, int w, int h, int rad, unsigned c) { m.FillRoundRect(x, y, w, h, rad, c); }
    virtual void Panel(int x, int y, int w, int h, int rad, int b, unsigned bc, unsigned fc) { m.Panel(x, y, w, h, rad, b, bc, fc); }
    virtual void FillCircle(int cx, int cy, int rad, unsigned c) { m.FillCircle(cx, cy, rad, c); }
    virtual void FillGradV(int x, int y, int w, int h, unsigned t, unsigned b) { m.FillGradV(x, y, w, h, t, b); }
    virtual void DrawBg(int l) { m.DrawBg(l); }
    virtual void DrawLogo(int x, int y) { m.DrawLogo(x, y); }
    virtual void DrawIcon(int id, int x, int y, int sz, unsigned c) { m.DrawIcon(id, x, y, sz, c); }
    virtual void DrawCrown(int x, int y, int w) { m.DrawCrown(x, y, w); }
    virtual void DrawIllustration(int x, int y) { m.DrawIllustration(x, y); }
    virtual void TextOutlined(int x, int y, const char* s, unsigned f, unsigned o, int sc, int t) { m.TextOutlined(x, y, Tr(s).c_str(), f, o, sc, t); }
private:
    GRenderer& m;
};

static std::string Trunc(const std::string& s, size_t n) { return s.size() <= n ? s : s.substr(0, n); }
static const float kSpeeds[5] = { 350.0f, 525.0f, 700.0f, 875.0f, 1050.0f };
static const int kDeadCount = 8;
static const float kDeads[8] = { 0.08f, 0.13f, 0.18f, 0.25f, 0.32f, 0.40f, 0.50f, 0.60f };
// zona morta com reescala: acima dela a velocidade comeca suave em 0 (sem "pulo")
static float DeadZ(float v, float z) { float a = fabsf(v); if (a < z) return 0.0f; a = (a - z) / (1.0f - z); return v < 0 ? -a : a; }

// ---------------- construcao ----------------
GarticApp::GarticApp()
    : m_prevA(false), m_prevB(false), m_prevX(false), m_prevY(false), m_prevLB(false), m_prevRB(false),
      m_prevStart(false), m_prevBack(false),
      nUp(false), nDown(false), nLeft(false), nRight(false), pA(false), pB(false), pX(false), pY(false),
      pLB(false), pRB(false), pStart(false), pBack(false), m_now(0), m_dt(16),
      m_oskOpen(false), m_oskPurpose(P_NONE), m_oskMax(0), m_oskCx(0), m_oskCy(0),
      m_screen(SC_CONNECT), m_sel(2), m_host(GARTIC_DEFAULT_HOST), m_nick("Jogador"), m_port(GARTIC_DEFAULT_PORT),
      m_lastRoomsReq(0),
      m_setSpeed(2), m_setDead(2), m_setBrush(2), m_setColor(1), m_setLang(0), m_setHints(true),
      m_cTheme(0), m_cMax(8), m_cPrivate(false),
      m_curX(500), m_curY(500), m_color(1), m_size(2), m_penDown(false), m_penValid(false),
      m_penX(0), m_penY(0), m_penSendMs(0), m_canvasDirty(true), m_overlayKind(0), m_overlayUntil(0)
{
    m_bucket = false; m_prevDraw = false;
    m_intro = true; m_introStart = 0; m_introT = 0;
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

// balde: pinta a area de mesma cor ligada ao ponto (x, y)
void GarticApp::CanvasFill(int x, int y, unsigned col) {
    if (x < 0 || x >= CW || y < 0 || y >= CH) return;
    unsigned old = m_canvas[y * CW + x];
    if (old == col) return;
    std::vector<int> pilha;
    m_canvas[y * CW + x] = col;
    pilha.push_back(y * CW + x);
    while (!pilha.empty()) {
        int p = pilha.back(); pilha.pop_back();
        int px = p % CW, py = p / CW;
        int viz[4] = { px > 0 ? p - 1 : -1, px < CW - 1 ? p + 1 : -1, py > 0 ? p - CW : -1, py < CH - 1 ? p + CW : -1 };
        for (int i = 0; i < 4; i++)
            if (viz[i] >= 0 && m_canvas[viz[i]] == old) { m_canvas[viz[i]] = col; pilha.push_back(viz[i]); }
    }
    m_canvasDirty = true;
}

void GarticApp::CanvasSeg(const GStroke& s) {
    int x1 = s.x1 * (CW - 1) / 1000, y1 = s.y1 * (CH - 1) / 1000;
    int x2 = s.x2 * (CW - 1) / 1000, y2 = s.y2 * (CH - 1) / 1000;
    if (s.size == FILL_SIZE) { CanvasFill(x1, y1, kPalette[s.color & 15]); return; }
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
    SetTheme(true);
    r.FillRect(0, 0, 1280, 720, 0xB8101040);
    r.Panel(240, 106, 800, 510, 30, 4, C_BLUE_BORDER, C_CARD);
    r.Text(270, 130, m_oskTitle.c_str(), C_TEXT, 3);
    r.Panel(270, 178, 740, 64, 18, 3, 0xFF9DB1F5, 0xFFFFFFFF);
    std::string shown = m_oskText;
    if ((m_now / 400) % 2 == 0) shown += "_";
    r.Text(290, 196, Trunc(shown, 36).c_str(), C_ACC, 3);
    for (int row = 0; row < 4; row++)
        for (int col = 0; col < 10; col++) {
            int x = 280 + col * 72, y = 262 + row * 62;
            bool sel = (m_oskCy == row && m_oskCx == col);
            if (sel) r.Panel(x, y, 66, 56, 14, 3, 0xFF0B4DB8, 0xFF1E88FF);
            else r.Panel(x, y, 66, 56, 14, 2, 0xFFB8C6F5, 0xFFFFFFFF);
            char ch[2] = { kRows[row][col], 0 };
            r.Text(x + 33 - r.TextWidth(ch, 3) / 2, y + 18, ch, sel ? 0xFFFFFFFF : C_TEXT, 3);
        }
    int bx = 280;
    int bw[4] = { 170, 170, 140, 200 };
    for (int i = 0; i < 4; i++) {
        bool sel = (m_oskCy == 4 && m_oskCx == i);
        int by = 262 + 4 * 62;
        if (sel) r.Panel(bx, by, bw[i], 56, 14, 3, 0xFF0B4DB8, 0xFF1E88FF);
        else r.Panel(bx, by, bw[i], 56, 14, 2, 0xFFB8C6F5, 0xFFFFFFFF);
        r.Text(bx + bw[i] / 2 - r.TextWidth(kBtns[i], 2) / 2, by + 21, kBtns[i], sel ? 0xFFFFFFFF : C_TEXT, 2);
        bx += bw[i] + 8;
    }
    r.Text(270, 580, "A: DIGITAR  X: APAGAR  Y: ESPAÇO  START: OK  B: CANCELAR", C_DIM, 2);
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
        m_curX = 500; m_curY = 500; m_penValid = false; m_color = m_setColor; m_size = m_setBrush; m_bucket = false;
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

    if (m_intro) {   // A ou START pulam a abertura
        if (!m_introStart) m_introStart = t ? t : 1;
        m_introT = t - m_introStart;
        if (m_introT >= INTRO_MS || (m_introT > 400 && (pA || pStart))) m_intro = false;
        return;
    }

    if (m_oskOpen) { OskUpdate(); return; }

    switch (m_screen) {
    case SC_CONNECT: UpdateConnect(); break;
    case SC_MENU:    UpdateMenu(); break;
    case SC_ROOMS:   UpdateRooms(); break;
    case SC_CREATE:  UpdateCreate(); break;
    case SC_ROOM:    UpdateRoom(in); break;
    case SC_SETTINGS: UpdateSettings(); break;
    }
}

void GarticApp::UpdateConnect() {
    bool connecting = client.GetConn() == GarticClient::C_CONNECTING;
    if (connecting) { if (pB) client.Disconnect(); return; }
    // ordem na tela: nome (1), conectar (2). O servidor (broker MQTT) vai fixo no jogo: ninguem digita IP.
    if (nUp || nDown) m_sel = (m_sel == 1) ? 2 : 1;
    if (m_sel == 0) m_sel = 2;
    if (pA) {
        if (m_sel == 1) OskOpen(P_NICK, "SEU NOME (ATE 12 LETRAS)", m_nick, 12);
        else client.Connect(m_host.c_str(), m_port, m_nick.c_str());
    }
}

void GarticApp::UpdateMenu() {
    if (nUp)   m_sel = (m_sel + 5) % 6;
    if (nDown) m_sel = (m_sel + 1) % 6;
    if (pB) { client.Disconnect(); m_screen = SC_CONNECT; m_sel = 2; return; }
    if (!pA) return;
    switch (m_sel) {
    case 0: client.QuickMatch(m_setLang ? "es" : "pt"); break;
    case 1: m_screen = SC_ROOMS; m_sel = 0; client.RefreshRooms(); m_lastRoomsReq = m_now; break;
    case 2:
        m_screen = SC_CREATE; m_sel = 0; m_cName = "Sala de " + client.myNick; m_cPass.clear(); m_cMax = 8; m_cPrivate = false; break;
    case 3: OskOpen(P_CODE, "CODIGO DA SALA (4 CARACTERES)", "", 4); break;
    case 4: m_screen = SC_SETTINGS; m_sel = 0; break;
    case 5: client.Disconnect(); m_screen = SC_CONNECT; m_sel = 2; break;
    }
}

void GarticApp::UpdateSettings() {
    if (nUp)   m_sel = (m_sel + 6) % 7;
    if (nDown) m_sel = (m_sel + 1) % 7;
    if (pB) { m_screen = SC_MENU; m_sel = 4; return; }
    int d = 0;
    if (nLeft) d = -1;
    if (nRight || pA) d = 1;
    if (m_sel == 6) { if (pA) { m_screen = SC_MENU; m_sel = 4; } return; }
    if (!d) return;
    switch (m_sel) {
    case 0: m_setSpeed = (m_setSpeed + d + 5) % 5; break;
    case 1: m_setDead = (m_setDead + d + kDeadCount) % kDeadCount; break;
    case 2: m_setBrush = (m_setBrush + d + 8) % 8; break;
    case 3: m_setColor = (m_setColor + d + 16) % 16; break;
    case 4: m_setHints = !m_setHints; break;
    case 5:
        m_setLang = m_setLang ? 0 : 1;
        if (m_nick == "Jogador" || m_nick == "Jugador") m_nick = m_setLang ? "Jugador" : "Jogador";   // apelido padrao acompanha o idioma
        break;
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
    if (nUp)   m_sel = (m_sel + 6) % 7;
    if (nDown) m_sel = (m_sel + 1) % 7;
    if (pB) { m_screen = SC_MENU; m_sel = 2; return; }
    if (m_sel == 1) {
        if (nLeft && m_cMax > 2) m_cMax--;
        if (nRight && m_cMax < 12) m_cMax++;
    }
    if (m_sel == 2 && (nLeft || nRight)) m_cPrivate = !m_cPrivate;
    if (m_sel == 3) { if (nLeft) m_cTheme = (m_cTheme + 8) % 9; if (nRight) m_cTheme = (m_cTheme + 1) % 9; }
    if (!pA) return;
    switch (m_sel) {
    case 0: OskOpen(P_ROOMNAME, "NOME DA SALA", m_cName, 20); break;
    case 1: m_cMax = (m_cMax >= 12) ? 2 : m_cMax + 1; break;
    case 2: m_cPrivate = !m_cPrivate; break;
    case 3: m_cTheme = (m_cTheme + 1) % 9; break;
    case 4: if (!m_cPrivate) OskOpen(P_ROOMPASS, "SENHA (VAZIO = SEM SENHA)", m_cPass, 12); break;
    case 5: client.CreateRoom(m_cName, m_cMax, m_cPrivate, m_cPrivate ? std::string() : m_cPass, m_setLang ? "es" : "pt", kThemeId[m_cTheme]); break;
    case 6: m_screen = SC_MENU; m_sel = 2; break;
    }
}

void GarticApp::UpdateRoom(const GInput& in) {
    if (pBack) { client.LeaveRoom(); return; }
    GPhase ph = client.phase;
    bool drawer = (ph == GPH_DRAW) && client.iAmDrawer();

    if (ph == GPH_LOBBY && pStart && client.isHost) { client.StartGame(); return; }

    if (!drawer) {
        m_penValid = false; m_bucket = false; m_prevDraw = true;
        if (pA || pY) OskOpen(P_GUESS, ph == GPH_DRAW ? "SEU PALPITE" : "MENSAGEM", "", 40);
        return;
    }

    // ---- desenhista ----
    float lx = DeadZ(in.lx, kDeads[m_setDead]), ly = DeadZ(in.ly, kDeads[m_setDead]);
    float spd = kSpeeds[m_setSpeed] * (float)m_dt / 1000.0f;
    m_curX += lx * spd; m_curY -= ly * spd;
    if (m_curX < 0) m_curX = 0;
    if (m_curX > 1000) m_curX = 1000;
    if (m_curY < 0) m_curY = 0;
    if (m_curY > 1000) m_curY = 1000;
    if (nLeft)  m_color = (m_color + 15) & 15;
    if (nRight) m_color = (m_color + 1) & 15;
    if (pLB && m_size > 0) m_size--;
    if (pRB && m_size < 7) m_size++;
    if (pX) { m_color = 0; m_bucket = false; }             // borracha
    if (pB) { m_bucket = !m_bucket; m_penValid = false; }  // balde liga/desliga
    if (pY) { client.SendClear(); CanvasClear(); m_penValid = false; }

    bool down = in.rt > 0.3f || in.a;
    bool clicou = down && !m_prevDraw;
    m_prevDraw = down;
    if (m_bucket) {   // um toque = um preenchimento
        if (clicou) {
            GStroke s; s.color = m_color; s.size = FILL_SIZE;
            s.x1 = s.x2 = (int)m_curX; s.y1 = s.y2 = (int)m_curY;
            CanvasSeg(s); client.SendStroke(s);
        }
        return;
    }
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
static int FitScale(GRenderer& r, const char* s, int maxw, int want) {
    for (int sc = want; sc > 1; sc--) if (r.TextWidth(s, sc) <= maxw) return sc;
    return 1;
}
static int CapOf(int sc) { return sc >= 10 ? 68 : sc == 5 ? 34 : sc == 4 ? 27 : sc == 3 ? 20 : sc == 2 ? 14 : 7; }

// cartao claro com cabecalho azul (jogadores, chat)
static void Card(GRenderer& r, int x, int y, int w, int h, const char* title, int icon) {
    r.Panel(x, y, w, h, 20, 3, C_BLUE_BORDER, 0xFFFFFFFF);
    r.FillRoundRect(x, y, w, 50, 20, 0xFF2F6BFF);
    r.FillRect(x, y + 30, w, 20, 0xFF2F6BFF);
    r.FillGradV(x + 8, y + 5, w - 16, 20, 0x38FFFFFF, 0x00FFFFFF);
    r.DrawIcon(icon, x + 16, y + 3, 44, 0xFFFFFFFF);
    r.Text(x + 68, y + 14, title, 0xFFFFFFFF, 3);
}

void GarticApp::RenderBackground(GRenderer& r, const char* title) {
    SetTheme(false);
    r.DrawBg(0);
    r.DrawLogo(30, 4);
    if (title) {
        int tw = r.TextWidth(title, 3);
        bool nick = (m_screen == SC_MENU);
        int right = nick ? 1180 : 1240;
        r.Text(right - tw, 31, title, 0xFFFFFFFF, 3);
        if (nick) {   // avatar
            r.FillCircle(1226, 42, 28, 0xFFFFFFFF);
            r.FillCircle(1226, 42, 25, 0xFF1D1590);
            r.FillCircle(1226, 34, 8, 0xFFFFFFFF);
            r.FillRoundRect(1211, 46, 30, 16, 8, 0xFFFFFFFF);
        }
    }
}

void GarticApp::Button(GRenderer& r, int x, int y, int w, int h, const char* text, bool sel, int icon) {
    if (sel) {
        r.Panel(x - 3, y - 3, w + 6, h + 6, 24, 4, 0xFFFFFFFF, 0xFF1E88FF);
        r.FillGradV(x + 4, y + 2, w - 8, h / 2 - 2, 0x30FFFFFF, 0x00FFFFFF);
    } else {
        r.Panel(x, y, w, h, 22, 3, 0xFF1A1285, 0xFF2A1FB5);
    }
    int avail = w - (icon >= 0 ? 150 : 70);
    int sc = FitScale(r, text, avail, h >= 70 ? 4 : 3);
    int ty = y + (h - CapOf(sc)) / 2;
    if (icon >= 0) {
        r.DrawIcon(icon, x + 28, y + (h - 44) / 2, 44, 0xFFFFFFFF);
        r.Text(x + 28 + 44 + (w - 28 - 44 - r.TextWidth(text, sc)) / 2 - 10, ty, text, 0xFFFFFFFF, sc);
    } else {
        r.Text(x + 28, ty, text, 0xFFFFFFFF, sc);
    }
}

void GarticApp::ErrorBar(GRenderer& r) {
    if (client.lastError.empty() || m_now - client.lastErrorMs > 4000) return;
    r.FillRoundRect(20, 668, 1240, 46, 23, 0xFFE5334A);
    r.Text(48, 679, Trunc(client.lastError, 70).c_str(), 0xFFFFFFFF, 3);
}

// progresso de 0 a 1 entre os instantes a e b (ms)
static float Prog(unsigned t, unsigned a, unsigned b) { return t <= a ? 0.0f : t >= b ? 1.0f : (float)(t - a) / (float)(b - a); }

void GarticApp::RenderIntro(GRenderer& r) {
    const char* a = "CREATED BY";
    const char* n = "reddit:plucas5432";
    r.FillRect(0, 0, 1280, 720, 0xFF000000u);
    const unsigned al = (unsigned)(255 * Prog(m_introT, 0, 800) * (1.0f - Prog(m_introT, INTRO_MS - 800, INTRO_MS)));
    r.Text(640 - r.TextWidth(a, 4) / 2, 300, a, (al << 24) | 0xBBBBBBu, 4);
    r.Text(640 - r.TextWidth(n, 5) / 2, 370, n, (al << 24) | 0xFFFFFFu, 5);
}

void GarticApp::Render(GRenderer& r) {
    if (m_intro) { RenderIntro(r); return; }
    g_lang = m_setLang;
    if (g_lang) { LangRenderer lr(r); RenderAll(lr); } else RenderAll(r);
}

void GarticApp::RenderAll(GRenderer& r) {
    switch (m_screen) {
    case SC_CONNECT: RenderConnect(r); break;
    case SC_MENU:    RenderMenu(r); break;
    case SC_ROOMS:   RenderRooms(r); break;
    case SC_CREATE:  RenderCreate(r); break;
    case SC_ROOM:    RenderRoom(r); break;
    case SC_SETTINGS: RenderSettings(r); break;
    }
    ErrorBar(r);
    if (m_oskOpen) OskRender(r);
}

void GarticApp::RenderConnect(GRenderer& r) {
    RenderBackground(r, "CONECTAR");
    bool connecting = client.GetConn() == GarticClient::C_CONNECTING;
    r.Text(200, 150, "SEU NOME", C_DIM, 2);
    Button(r, 200, 182, 880, 80, m_nick.c_str(), m_sel == 1 && !connecting);
    Button(r, 200, 304, 880, 96, connecting ? "CONECTANDO..." : "CONECTAR", m_sel == 2 || connecting, ICON_WIFI);
    r.Text(200, 460, "NAO PRECISA DE IP: O JOGO ENTRA SOZINHO NO SERVIDOR ONLINE.", C_DIM, 2);
    r.Text(200, 492, "DEPOIS, CRIE UMA SALA (COM SENHA, SE QUISER) OU ENTRE NA DE UM AMIGO.", C_DIM, 2);
    r.Text(200, 616, "CIMA/BAIXO: ESCOLHER    A: SELECIONAR", C_DIM, 2);
}

void GarticApp::RenderMenu(GRenderer& r) {
    RenderBackground(r, client.myNick.c_str());
    const char* items[6] = { "PARTIDA RÁPIDA", "SALAS DISPONÍVEIS", "CRIAR SALA", "ENTRAR COM CÓDIGO", "CONFIGURAÇÕES", "DESCONECTAR" };
    const int icons[6] = { ICON_PLAY, ICON_PEOPLE, ICON_PLUS, ICON_ENTER, ICON_GEAR, ICON_WIFI };
    for (int i = 0; i < 6; i++) Button(r, 340, 112 + i * 76, 600, 66, items[i], m_sel == i, icons[i]);
    char buf[64]; snprintf(buf, sizeof(buf), "SALAS ABERTAS AGORA: %d", (int)client.rooms.size());
    r.FillRoundRect(409, 618, 462, 46, 23, 0xFF1D1590);
    r.Text(640 - r.TextWidth(buf, 2) / 2, 632, buf, 0xFFFFFFFF, 2);
}

void GarticApp::RenderSettings(GRenderer& r) {
    RenderBackground(r, "CONFIGURAÇÕES");
    char b[64];
    snprintf(b, sizeof(b), "VELOCIDADE DO CURSOR: < %d >", m_setSpeed + 1);
    Button(r, 240, 104, 800, 66, b, m_sel == 0);
    snprintf(b, sizeof(b), "ZONA MORTA DO ANALÓGICO: < %d%% >", (int)(kDeads[m_setDead] * 100.0f + 0.5f));
    Button(r, 240, 180, 800, 66, b, m_sel == 1);
    snprintf(b, sizeof(b), "PINCEL INICIAL: < %d >", m_setBrush + 1);
    Button(r, 240, 256, 800, 66, b, m_sel == 2);
    Button(r, 240, 332, 800, 66, "COR INICIAL DO PINCEL", m_sel == 3);
    {   // amostra da cor escolhida
        int sx = 240 + 800 - 80, sy = 332 + 11;
        r.FillRoundRect(sx - 3, sy - 3, 50, 50, 14, 0xFFFFFFFF);
        r.FillRoundRect(sx, sy, 44, 44, 11, kPalette[m_setColor]);
    }
    Button(r, 240, 408, 800, 66, m_setHints ? "DICAS DE CONTROLE: < LIGADAS >" : "DICAS DE CONTROLE: < DESLIGADAS >", m_sel == 4);
    Button(r, 240, 484, 800, 66, m_setLang ? "IDIOMA: < ESPAÑOL >" : "IDIOMA: < PORTUGUÊS >", m_sel == 5);
    Button(r, 240, 570, 800, 66, "VOLTAR", m_sel == 6);
    r.Text(240, 646, "ESQUERDA/DIREITA: MUDAR    A: PRÓXIMO    B: VOLTAR", C_DIM, 2);
}

void GarticApp::RenderRooms(GRenderer& r) {
    RenderBackground(r, "SALAS DISPONÍVEIS");
    int n = (int)client.rooms.size();
    if (n == 0) {
        r.Text(160, 180, "NENHUMA SALA ABERTA NO MOMENTO", C_TEXT, 3);
        r.Text(160, 226, "CRIE UMA (Y) OU USE PARTIDA RÁPIDA NO MENU", C_DIM, 2);
    }
    int first = m_sel >= 7 ? m_sel - 6 : 0;
    for (int i = first; i < n && i < first + 7; i++) {
        const GRoom& rm = client.rooms[i];
        int y = 112 + (i - first) * 74;
        bool sel = (i == m_sel);
        if (sel) r.Panel(57, y - 3, 1166, 70, 22, 4, 0xFFFFFFFF, 0xFF1E88FF);
        else r.Panel(60, y, 1160, 64, 20, 3, 0xFF1A1285, 0xFF2A1FB5);
        r.Text(90, y + 21, Trunc(rm.name, 22).c_str(), 0xFFFFFFFF, 3);
        char b[32]; snprintf(b, sizeof(b), "%d/%d", rm.cur, rm.max);
        r.DrawIcon(ICON_PEOPLE, 690, y + 10, 44, 0xFFFFFFFF);
        r.Text(744, y + 21, b, 0xFFFFFFFF, 3);
        if (rm.locked) r.Text(850, y + 21, "SENHA", 0xFFFFD43B, 3);
        r.FillRoundRect(600, y + 16, 62, 32, 16, 0xFF1D1590);
        { const char* lg = rm.lang == "es" ? "ES" : "PT"; r.Text(631 - r.TextWidth(lg, 2) / 2, y + 22, lg, 0xFFFFFFFF, 2); }
        r.Text(1010, y + 25, rm.playing ? "EM JOGO" : "AGUARDANDO", rm.playing ? 0xFFC4C6FF : 0xFF7DF0A8, 2);
    }
    r.Text(60, 650, "A: ENTRAR   X: ATUALIZAR   Y: CRIAR SALA   B: VOLTAR", C_DIM, 2);
}

void GarticApp::RenderCreate(GRenderer& r) {
    RenderBackground(r, "CRIAR SALA");
    char b[64];
    std::string l0 = "NOME: " + Trunc(m_cName, 20);
    snprintf(b, sizeof(b), "JOGADORES: < %d >", m_cMax);
    std::string l2 = std::string("TIPO: < ") + (m_cPrivate ? "PRIVADA (POR CÓDIGO)" : "PÚBLICA") + " >";
    std::string l3 = "TEMA: < " + ThemeLabel(kThemeId[m_cTheme]) + " >";
    std::string l4 = m_cPrivate ? "SENHA: (NÃO PRECISA, USA CÓDIGO)" : (m_cPass.empty() ? "SENHA: NENHUMA" : "SENHA: " + m_cPass);
    Button(r, 240, 108, 800, 64, l0.c_str(), m_sel == 0);
    Button(r, 240, 182, 800, 64, b, m_sel == 1);
    Button(r, 240, 256, 800, 64, l2.c_str(), m_sel == 2);
    Button(r, 240, 330, 800, 64, l3.c_str(), m_sel == 3);
    Button(r, 240, 404, 800, 64, l4.c_str(), m_sel == 4);
    Button(r, 240, 500, 390, 76, "CRIAR", m_sel == 5, ICON_PLUS);
    Button(r, 650, 500, 390, 76, "VOLTAR", m_sel == 6);
    r.Text(240, 600, m_cPrivate ? "SALA PRIVADA NÃO APARECE NA LISTA. O CÓDIGO SERÁ MOSTRADO DENTRO DA SALA." : "SALA PÚBLICA APARECE NA LISTA E COMEÇA SOZINHA COM 2+ JOGADORES.", C_DIM, 2);
}

void GarticApp::RenderRoom(GRenderer& r) {
    SetTheme(true);
    r.DrawBg(1);
    // barra do topo
    r.FillRect(0, 0, 1280, 70, 0xF2FFFFFF);
    r.FillRect(0, 70, 1280, 6, 0xFF2F6BFF);
    if (client.phase == GPH_LOBBY) r.DrawLogo(30, -2);
    else {
        r.Text(24, 10, Trunc(client.roomName, 26).c_str(), C_TEXT, 3);
        if (!client.roomCode.empty()) {
            std::string c = "CÓDIGO: " + client.roomCode;
            r.Text(24, 40, c.c_str(), C_GOLD, 2);
        } else r.Text(24, 40, client.isPrivate ? "PRIVADA" : "PÚBLICA", C_DIM, 2);
        { std::string tl = "TEMA: " + ThemeLabel(client.roomTheme.empty() ? "todos" : client.roomTheme);
          r.Text(250, 40, tl.c_str(), C_ACC, 2); }
    }

    GPhase ph = client.phase;
    char b[64];
    if (ph != GPH_LOBBY) {
        snprintf(b, sizeof(b), "%d", client.timeLeft < 0 ? 0 : client.timeLeft);
        r.FillRoundRect(580, 6, 120, 60, 28, 0xFFE8ECFF);
        r.Text(640 - r.TextWidth(b, 5) / 2, 18, b, client.timeLeft <= 10 && ph == GPH_DRAW ? C_ERR : C_ACC, 5);
        snprintf(b, sizeof(b), "RODADA %d/%d", client.round, client.totalRounds);
        r.Text(1250 - r.TextWidth(b, 3), 24, b, C_TEXT, 3);
        int w = (ph == GPH_DRAW) ? (1280 * client.timeLeft / 80) : 0;
        r.FillRect(0, 70, 1280, 6, C_PANEL2);
        if (w > 0) r.FillRect(0, 70, w > 1280 ? 1280 : w, 6, client.timeLeft <= 10 ? C_ERR : C_OK);
    }

    bool drawer = (ph == GPH_DRAW) && client.iAmDrawer();

    // ---- area esquerda ----
    if (ph == GPH_LOBBY) {
        r.Panel(30, 92, 640, 568, 28, 4, C_BLUE_BORDER, C_CARD);
        std::string nm = Trunc(client.roomName, 22);
        r.Text(350 - r.TextWidth(nm.c_str(), 4) / 2, 108, nm.c_str(), C_TEXT, 4);
        if (!client.roomCode.empty()) {
            std::string c = std::string("CÓDIGO: ");
            int w1 = r.TextWidth(c.c_str(), 4), w2 = r.TextWidth(client.roomCode.c_str(), 5) + 6;
            int x0 = 350 - (w1 + w2) / 2;
            r.Text(x0, 150, c.c_str(), C_TEXT, 4);
            r.TextOutlined(x0 + w1, 143, client.roomCode.c_str(), 0xFFFFC21A, 0xFF1B2A7A, 5, 2);
        } else {
            r.Text(350 - r.TextWidth("SALA PÚBLICA", 4) / 2, 150, "SALA PÚBLICA", C_ACC, 4);
        }
        { std::string tl = "TEMA: " + ThemeLabel(client.roomTheme.empty() ? "todos" : client.roomTheme);
          r.Text(350 - r.TextWidth(tl.c_str(), 2) / 2, 192, tl.c_str(), C_ACC, 2); }
        r.DrawIllustration(200, 215);
        bool can = client.players.size() >= 2 && client.isHost;
        const char* st = client.players.size() < 2 ? "AGUARDANDO MAIS JOGADORES..." :
                         (client.isHost ? "APERTE START PARA COMEÇAR" : "AGUARDANDO O INÍCIO...");
        if (can) {
            r.Panel(110, 400, 480, 88, 44, 4, 0xFFE59500, 0xFFFFC21A);
            r.FillGradV(116, 404, 468, 40, 0x50FFFFFF, 0x00FFFFFF);
            r.DrawIcon(ICON_PLAY, 130, 422, 44, 0xFF1B2A7A);
            int sc = FitScale(r, st, 360, 3);
            r.Text(190 + (380 - r.TextWidth(st, sc)) / 2, 444 - CapOf(sc) / 2, st, 0xFF1B2A7A, sc);
        } else {
            r.Panel(110, 400, 480, 88, 44, 4, 0xFFB8C6F5, 0xFFE8ECFF);
            int sc = FitScale(r, st, 430, 3);
            r.Text(350 - r.TextWidth(st, sc) / 2, 444 - CapOf(sc) / 2, st, C_DIM, sc);
        }
        if (client.roomCode.empty()) {
            const char* t2 = "COMEÇA SOZINHA COM 2+ JOGADORES";
            r.Text(350 - r.TextWidth(t2, 2) / 2, 506, t2, C_DIM, 2);
        } else {
            const char* t2 = "PASSE ESTE CÓDIGO AOS AMIGOS";
            r.Text(350 - r.TextWidth(t2, 2) / 2, 506, t2, C_DIM, 2);
        }
        r.FillRoundRect(90, 590, 520, 52, 26, 0xFFE8ECFF);
        const char* hint = "A/Y: CONVERSAR     BACK: SAIR";
        r.Text(350 - r.TextWidth(hint, 2) / 2, 606, hint, C_TEXT, 2);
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
                    r.FillRoundRect(sx + 3, 122, slot - 6, 4, 2, C_DIM);     // sublinhado da casa
                    if (hc[k] != '_') {
                        char one[2] = { hc[k], 0 };
                        r.Text(sx + (slot - r.TextWidth(one, ls)) / 2, 122 - CapOf(ls) - 4, one, C_GOLD, ls);
                    }
                }
            }
        } else {
            std::string top = (ph == GPH_DRAW) ? (std::string("DESENHE: ") + client.word) : std::string("PRÓXIMO DESENHISTA...");
            int sc = r.TextWidth(top.c_str(), 3) <= 640 ? 3 : 2;
            r.Text(350 - r.TextWidth(top.c_str(), sc) / 2, 94, top.c_str(), drawer ? C_GOLD : C_TEXT, sc);
        }

        r.Panel(22, 126, 656, 496, 18, 3, C_BLUE_BORDER, 0xFFE8ECFF);
        r.Blit(30, 134, CW, CH, &m_canvas[0], 2);

        if (drawer) {   // cursor
            int cx = 30 + (int)(m_curX * (CW - 1) / 1000.0f) * 2, cy = 134 + (int)(m_curY * (CH - 1) / 1000.0f) * 2;
            r.FillRect(cx - 12, cy - 1, 25, 3, 0xFFFF1744); r.FillRect(cx - 1, cy - 12, 3, 25, 0xFFFF1744);
            if (m_bucket) {   // baldinho com a cor escolhida ao lado do cursor
                r.FillRect(cx + 9, cy + 6, 20, 3, 0xFF000000);
                r.FillRoundRect(cx + 10, cy + 9, 18, 18, 4, 0xFF000000);
                r.FillRoundRect(cx + 12, cy + 11, 14, 14, 3, kPalette[m_color]);
            }
            // paleta
            for (int i = 0; i < 16; i++) {
                int x = 30 + i * 40;
                if (i == m_color) r.FillRoundRect(x - 4, 623, 40, 40, 10, 0xFF2F6BFF);
                r.FillRoundRect(x, 627, 32, 32, 8, kPalette[i]);
                if (i == 0) r.FillRoundRect(x + 1, 628, 30, 30, 7, 0xFFEEEEEE);
            }
            if (m_setHints) r.Text(30, 668, "STICK MOVE  RT/A DESENHA  < > COR  LB/RB TAMANHO", C_DIM, 2);
            if (m_bucket) snprintf(b, sizeof(b), m_setHints ? "B PINCEL  X BORRACHA  Y LIMPA  BACK SAIR  BALDE" : "BALDE");
            else snprintf(b, sizeof(b), m_setHints ? "B BALDE  X BORRACHA  Y LIMPA  BACK SAIR  PINCEL %d" : "PINCEL %d", m_size + 1);
            r.Text(30, 692, b, C_DIM, 2);
        } else {
            if (m_setHints) {
                r.Text(30, 640, "A/Y: DIGITAR PALPITE", C_ACC, 2);
                r.Text(30, 668, "BACK: SAIR DA SALA", C_DIM, 2);
            }
        }

        // avisos sobre o canvas
        if (m_overlayKind == 1) {
            r.FillRoundRect(100, 304, 500, 130, 26, 0xE61B2A7A);
            r.Text(350 - r.TextWidth(m_overlayText.c_str(), 3) / 2, 332, Trunc(m_overlayText, 24).c_str(), 0xFFFFD43B, 3);
            r.Text(350 - r.TextWidth(m_overlayText2.c_str(), 2) / 2, 380, Trunc(m_overlayText2, 36).c_str(), 0xFFFFFFFF, 2);
        }
    }

    // ---- direita: jogadores ----
    Card(r, 700, 90, 550, 250, "JOGADORES", ICON_PEOPLE_H);
    int n = (int)client.players.size();
    std::vector<int> idx;
    for (int i = 0; i < n; i++) idx.push_back(i);
    for (int i = 0; i < n; i++) for (int j = i + 1; j < n; j++)
        if (client.players[idx[j]].score > client.players[idx[i]].score) std::swap(idx[i], idx[j]);
    for (int k = 0; k < n && k < 8; k++) {
        const GPlayer& p = client.players[idx[k]];
        int y = 152 + k * 23;
        bool me = (p.id == client.myId);
        if (k > 0) r.FillRect(716, y - 4, 518, 1, 0xFFD8DEFA);
        if (p.host) r.DrawCrown(724, y - 1, 30);
        r.Text(768, y, Trunc(p.nick, 12).c_str(), me ? C_ACC : C_TEXT, 2);
        if (p.drawing) {
            r.FillRoundRect(930, y - 3, 110, 21, 10, 0xFFFFE08A);
            r.Text(985 - r.TextWidth("DESENHA", 1) / 2 - 8, y, "DESENHA", 0xFF8A5A00, 1 + (r.TextWidth("DESENHA", 2) <= 100 ? 1 : 0));
        }
        snprintf(b, sizeof(b), "%d", p.score);
        r.Text(1230 - r.TextWidth(b, 2), y, b, C_TEXT, 2);
    }
    // ---- direita: chat ----
    Card(r, 700, 350, 550, 310, "CHAT", ICON_CHAT_H);
    int lines = 8, start = (int)client.chat.size() > lines ? (int)client.chat.size() - lines : 0;
    for (int i = start; i < (int)client.chat.size(); i++) {
        const GChat& c = client.chat[i];
        int y = 412 + (i - start) * 24;
        std::string line; unsigned col = C_TEXT;
        if (c.kind == 1) { line = c.text; col = C_DIM; }
        else if (c.kind == 2) { line = c.nick + " " + c.text; col = C_OK; }
        else if (c.kind == 3) { line = c.text; col = C_GOLD; }
        else line = c.nick + ": " + c.text;
        r.Text(716, y, Trunc(line, 38).c_str(), col, 2);
    }
    r.Panel(714, 612, 458, 38, 19, 2, 0xFFB8C6F5, 0xFFF1F3FF);
    r.Text(734, 620, "A/Y: DIGITE UMA MENSAGEM...", 0xFF9AA6D8, 2);
    r.FillCircle(1210, 631, 21, 0xFF2F6BFF);
    r.DrawIcon(ICON_SEND, 1192, 613, 36, 0xFFFFFFFF);

    if (m_overlayKind == 2) {
        r.FillRect(0, 0, 1280, 720, 0xA0101040);
        r.Panel(280, 140, 720, 440, 30, 4, C_BLUE_BORDER, C_CARD);
        r.TextOutlined(640 - r.TextWidth("FIM DE JOGO", 5) / 2, 172, "FIM DE JOGO", 0xFFFFC21A, 0xFF1B2A7A, 5, 2);
        for (int k = 0; k < n && k < 5; k++) {
            const GPlayer& p = client.players[idx[k]];
            char l[64]; snprintf(l, sizeof(l), "%d. %s", k + 1, Trunc(p.nick, 12).c_str());
            unsigned col = k == 0 ? C_GOLD : C_TEXT;
            if (k == 0) r.DrawCrown(308, 268 + k * 56 + 2, 44);
            r.Text(k == 0 ? 365 : 340, 268 + k * 56, l, col, 3);
            snprintf(l, sizeof(l), "%d", p.score);
            r.Text(960 - r.TextWidth(l, 3), 268 + k * 56, l, col, 3);
        }
    }
}
