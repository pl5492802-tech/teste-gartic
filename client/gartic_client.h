// gartic_client.h - logica de rede e estado do jogo (sem desenho de tela). C++03 puro.
#pragma once
#include <string>
#include <vector>
#include "gartic_net.h"

struct GRoom   { std::string id, name; int cur, max; bool locked, playing; std::string lang, theme; };
struct GPlayer { std::string id, nick; int score; bool drawing, host; };
struct GStroke { int x1, y1, x2, y2, color, size; };   // coordenadas 0..1000
struct GChat   { int kind; std::string nick, text; };   // kind: 0 chat, 1 sistema, 2 acerto, 3 aviso

enum GPhase { GPH_LOBBY = 0, GPH_DRAW = 1, GPH_BETWEEN = 2 };

class GarticClient {
public:
    enum Conn { C_OFF, C_CONNECTING, C_ONLINE };

    GarticClient();

    // ---- conexao ----
    bool Connect(const char* host, int port, const char* nick);
    void Disconnect();
    void Update();                      // chame uma vez por frame
    Conn GetConn() const { return m_conn; }

    // ---- acoes ----
    void RefreshRooms();
    void CreateRoom(const std::string& name, int maxPlayers, bool isPrivate, const std::string& password, const char* lang = "pt", const char* theme = "todos");
    void JoinRoom(const std::string& id, const std::string& password);
    void JoinCode(const std::string& code);
    void QuickMatch(const char* lang = "pt");
    void LeaveRoom();
    void StartGame();                   // so o dono
    void SendStroke(const GStroke& s);  // so o desenhista
    void SendClear();
    void SendGuess(const std::string& text);

    // ---- estado (somente leitura para a interface) ----
    std::string myId, myNick;
    std::vector<GRoom> rooms;
    bool roomsUpdated;                  // a interface zera depois de ler

    bool inRoom, isHost, isPrivate;
    std::string roomId, roomName, roomCode, roomLang, roomTheme;
    std::vector<GPlayer> players;
    GPhase phase;
    int round, totalRounds, timeLeft;
    std::string hint;                   // "_ _ A _"
    std::string word;                   // palavra secreta (so se eu desenho)
    bool iAmDrawer() const;
    std::vector<GChat> chat;            // ultimas mensagens (max 40)

    // desenho: a interface consome estas filas
    std::vector<GStroke> newStrokes;
    bool clearRequested;

    // eventos de uma vez so (a interface zera depois de ler)
    bool evRoundEnd, evGameEnd, evClose;
    std::string roundEndWord, roundEndWhy, gameEndWhy;

    std::string lastError;              // mensagem do servidor ou de rede
    unsigned lastErrorMs;

private:
    void HandleLine(const std::string& line);
    void SendLine(const std::string& a);
    void SendLine(const std::string& a, const std::string& b);
    void SendLine(const std::string& a, const std::string& b, const std::string& c);
    void SendFields(const std::vector<std::string>& f);
    void AddChat(int kind, const std::string& nick, const std::string& text);
    void ResetRoom();
    void SetError(const std::string& e);

    GarticSocket m_sock;
    Conn m_conn;
    std::string m_inbuf;
    std::string m_nick;
    unsigned m_lastPingMs;
    bool m_hello;
    std::vector<GRoom> m_tmpRooms;
};

// helpers
std::string GarticInt(int v);
