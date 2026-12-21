// gartic_app.h - telas e controles do Gartic 360. C++03, sem dependencias de plataforma.
// Integracao: a cada frame
//     GInput in = ...;  (preencha com o estado do controle)
//     app.Update(in);
//     app.Render(renderer);   // 1280x720
#pragma once
#include <string>
#include <vector>
#include "gartic_client.h"
#include "gartic_render.h"
#include "gartic_assets.h"

#ifndef GARTIC_DEFAULT_HOST
#define GARTIC_DEFAULT_HOST "5.196.78.28"   // brokers MQTT separados por virgula (IP primeiro; nomes so se o DNS do console funcionar)
#endif
#ifndef GARTIC_DEFAULT_PORT
#define GARTIC_DEFAULT_PORT 1883
#endif

struct GInput {
    bool up, down, left, right;      // direcional
    bool a, b, x, y;
    bool lb, rb, start, back;
    float lx, ly;                    // analogico esquerdo, -1..1 (ly positivo = para cima)
    float lt, rt;                    // gatilhos 0..1
    GInput() : up(false), down(false), left(false), right(false), a(false), b(false), x(false), y(false),
               lb(false), rb(false), start(false), back(false), lx(0), ly(0), lt(0), rt(0) {}
};

class GarticApp {
public:
    GarticApp();
    void SetDefaults(const char* host, int port, const char* nick);
    void Update(const GInput& in);
    void Render(GRenderer& r);

    GarticClient client;

    // para testes
    int ScreenId() const { return (int)m_screen; }
    bool OskIsOpen() const { return m_oskOpen; }
    int CanvasInkPixels() const { int n = 0; for (size_t i = 0; i < m_canvas.size(); i++) if (m_canvas[i] != 0xFFFFFFFFu) n++; return n; }

private:
    enum Screen { SC_CONNECT, SC_MENU, SC_ROOMS, SC_CREATE, SC_ROOM, SC_SETTINGS };
    enum OskPurpose { P_NONE, P_IP, P_NICK, P_ROOMNAME, P_ROOMPASS, P_JOINPASS, P_CODE, P_GUESS };
    struct Rep { unsigned next; bool held; Rep() : next(0), held(false) {} };

    // entrada
    bool Repeat(bool now, Rep& r, unsigned t);
    bool m_prevA, m_prevB, m_prevX, m_prevY, m_prevLB, m_prevRB, m_prevStart, m_prevBack;
    Rep m_rUp, m_rDown, m_rLeft, m_rRight;
    bool nUp, nDown, nLeft, nRight, pA, pB, pX, pY, pLB, pRB, pStart, pBack;   // pulsos deste frame
    unsigned m_now, m_dt;

    // teclado na tela
    void OskOpen(OskPurpose p, const char* title, const std::string& initial, int maxLen);
    void OskUpdate();
    void OskRender(GRenderer& r);
    void OskFinish(bool ok);
    bool m_oskOpen; OskPurpose m_oskPurpose; std::string m_oskTitle, m_oskText;
    int m_oskMax, m_oskCx, m_oskCy;

    // telas
    void UpdateConnect(); void UpdateSettings(); void UpdateMenu(); void UpdateRooms(); void UpdateCreate(); void UpdateRoom(const GInput& in);
    void RenderConnect(GRenderer& r); void RenderSettings(GRenderer& r); void RenderMenu(GRenderer& r); void RenderRooms(GRenderer& r);
    void RenderCreate(GRenderer& r); void RenderRoom(GRenderer& r);
    void RenderAll(GRenderer& r);
    void RenderIntro(GRenderer& r);          // abertura: creditos
    static const unsigned INTRO_MS = 5000;
    unsigned m_introStart, m_introT;
    bool m_intro;
    void RenderBackground(GRenderer& r, const char* title);
    void Button(GRenderer& r, int x, int y, int w, int h, const char* text, bool sel, int icon = -1);
    void ErrorBar(GRenderer& r);

    Screen m_screen;
    int m_sel;
    std::string m_host, m_nick, m_pendingJoinId;
    int m_port;
    unsigned m_lastRoomsReq;

    // configuracoes (valem ate fechar o jogo)
    int m_setSpeed, m_setDead, m_setBrush, m_setColor, m_setLang; bool m_setHints;
    int m_cTheme;

    // criar sala
    std::string m_cName, m_cPass; int m_cMax; bool m_cPrivate;

    // sala / desenho
    static const int CW = 320, CH = 240;
    void CanvasClear(); void CanvasSeg(const GStroke& s); void CanvasFill(int x, int y, unsigned col);
    static const int FILL_SIZE = 8;          // "tamanho" especial de traco que significa balde
    bool m_bucket, m_prevDraw;
    std::vector<unsigned> m_canvas;
    float m_curX, m_curY; int m_color, m_size;
    bool m_penDown, m_penValid; float m_penX, m_penY; unsigned m_penSendMs;
    bool m_canvasDirty;
    int m_overlayKind; unsigned m_overlayUntil; std::string m_overlayText, m_overlayText2;
};
