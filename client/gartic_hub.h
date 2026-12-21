// gartic_hub.h - regras da partida (porta do server.js). Roda no console de QUEM CRIA A SALA.
// Nao faz rede: recebe comandos em Handle() e devolve linhas do protocolo em 'out'.
// to == "*" -> todos da sala; senao o id do jogador. C++03.
#pragma once
#include <string>
#include <vector>

struct HubOut { std::string to; std::string line; };
struct HPlayer { std::string id, nick; int score; unsigned lastSeen, lastChat; };

class GarticHub {
public:
    GarticHub();
    bool IsOpen() const { return m_open; }
    const std::string& RoomId() const { return m_id; }
    // Abre a sala e ja coloca o dono dentro.
    bool Create(const std::string& hostId, const std::string& hostNick, const std::string& roomId,
                const std::string& name, int maxPlayers, bool isPrivate, const std::string& pass,
                const std::string& lang, const std::string& theme);
    void Close(const char* why);                                   // o dono saiu: encerra
    // f[0] = comando (JOIN nick senha | LEAVE | START | STROKE ... | CLEAR | GUESS texto | PING)
    void Handle(const std::string& pid, const std::vector<std::string>& f, unsigned now);
    void Update(unsigned now);                                     // chame todo frame
    // linha do ROOM para a lista de salas ("" se nao deve aparecer)
    std::string ListLine() const;
    bool HasRemotePlayers() const { return m_players.size() > 1; }
    std::vector<HubOut> out;

private:
    enum Phase { LOBBY, DRAW, BETWEEN };
    HPlayer* Find(const std::string& id);
    void Emit(const std::string& to, const std::vector<std::string>& f);
    void Join(const std::string& id, const std::string& nick, unsigned now);
    void Leave(const std::string& id, unsigned now);
    void SendPlayers(); void SendState(); void Sys(const std::string& t);
    std::string HintText() const;
    void MaybeAutoStart(unsigned now);
    void StartGame(unsigned now); void NextRound(unsigned now);
    void Tick(unsigned now); void CheckAllGuessed(unsigned now);
    void EndRound(const char* why, unsigned now); void EndGame(const char* why, unsigned now);
    void HandleGuess(HPlayer& p, const std::string& text, unsigned now);
    unsigned Rnd(unsigned n);

    bool m_open, m_priv;
    std::string m_id, m_name, m_pass, m_lang, m_theme, m_hostId;
    int m_max;
    std::vector<HPlayer> m_players;
    Phase m_phase;
    std::vector<std::string> m_order; int m_round;
    std::string m_drawer, m_word;
    std::vector<std::string> m_guessed;
    std::vector<int> m_revealed;
    std::vector<std::vector<int> > m_strokes;
    int m_timeLeft;
    unsigned m_nextTick, m_autoAt, m_nextBeat, m_rng;
};
