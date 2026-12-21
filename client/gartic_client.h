// gartic_client.h - logica de rede e estado do jogo (sem desenho de tela). C++03 puro.
#pragma once
#include <string>
#include <vector>
#include "gartic_net.h"
#include "gartic_mqtt.h"
#include "gartic_hub.h"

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
    // brokers: lista "ip1,ip2" de brokers MQTT (o jogador nunca digita isso)
    bool Connect(const char* brokers, int port, const char* nick);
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
    void SendCmd(const std::vector<std::string>& f);      // comando do jogador -> dono da sala
    void SendCmd1(const std::string& a);
    void SendCmd2(const std::string& a, const std::string& b);
    void AddChat(int kind, const std::string& nick, const std::string& text);
    void ResetRoom();
    void SetError(const std::string& e);
    void PumpMqtt(unsigned now);
    void DrainHub();
    void StartHosting(const std::string& name, int maxPlayers, bool priv, const std::string& pass, const std::string& lang, const std::string& theme);
    void StopHosting();
    void JoinRemote(const std::string& roomId, const std::string& pass);
    void LeaveRemoteTopics();
    void FinishListing();
    void NewRoomId(bool priv, std::string& id);
    static std::string T(const std::string& a, const std::string& b = std::string(), const std::string& c = std::string(), const std::string& d = std::string());

    GarticMqtt m_mqtt;
    GarticHub m_hub;
    Conn m_conn;
    std::string m_nick;
    bool m_hosting, m_hasRemote;
    std::string m_remoteRoom;            // sala em que entrei como convidado (ou tentando entrar)
    bool m_joinWait; unsigned m_joinStart; bool m_joinByCode;
    bool m_listing; unsigned m_listStart;
    bool m_quick; std::string m_quickLang;
    unsigned m_lastDn, m_lastPingMs, m_rng;
    std::vector<GRoom> m_tmpRooms;
};

// helpers
std::string GarticInt(int v);
