// gartic_net.h - camada de socket nao-bloqueante (Xbox 360 Winsock / POSIX para testes no PC)
#pragma once
#include <string>

unsigned GarticTickMs();   // relogio em milissegundos

class GarticSocket {
public:
    enum State { S_CLOSED, S_CONNECTING, S_CONNECTED };

    GarticSocket();
    ~GarticSocket();

    // Inicia a conexao sem travar. host = IP em texto, ex.: "203.0.113.10"
    bool Begin(const char* host, int port);
    // Chame todo frame enquanto S_CONNECTING; devolve o estado atual
    State Poll();
    State GetState() const { return m_state; }
    void Close();

    // Envia tudo (copia para um buffer interno se o socket estiver cheio)
    bool Send(const std::string& data);
    // Le o que houver; devolve bytes lidos, 0 se nada, -1 se a conexao caiu
    int Recv(char* buf, int maxlen);

private:
    void Flush();
    State m_state;
    int m_sock;            // SOCKET no Windows/Xbox
    std::string m_out;     // dados pendentes de envio
    unsigned m_startMs;
};
