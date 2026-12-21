// gartic_mqtt.h - cliente MQTT 3.1.1 minimo (QoS 0) em cima do GarticSocket. C++03.
// Aceita uma lista de brokers separados por virgula ("5.196.78.28,broker.hivemq.com"):
// tenta um, se falhar tenta o proximo. IP em texto nao precisa de DNS.
#pragma once
#include <string>
#include <vector>
#include <deque>
#include <utility>
#include "gartic_net.h"

class GarticMqtt {
public:
    enum State { M_OFF, M_TCP, M_CONNACK, M_READY };
    GarticMqtt();
    // brokers: "host[:porta],host2[:porta]". defaultPort usada quando nao tem ":porta"
    bool Begin(const std::string& brokers, int defaultPort, const std::string& clientId);
    void Close();
    State Update();                       // chame todo frame
    State GetState() const { return m_state; }
    std::string UsedBroker() const;       // broker em uso (para mostrar erro)

    bool Subscribe(const std::string& topic);
    bool Unsubscribe(const std::string& topic);
    bool Publish(const std::string& topic, const std::string& payload);
    bool Pop(std::string& topic, std::string& payload);   // proxima mensagem recebida

private:
    bool TryNext();
    void Fail();
    bool Tx(const std::string& pkt);
    void Parse();
    GarticSocket m_sock;
    State m_state;
    std::vector<std::string> m_hosts; std::vector<int> m_ports; size_t m_idx;
    std::string m_cid, m_in;
    std::deque<std::pair<std::string, std::string> > m_msgs;
    unsigned m_t0, m_lastTx;
    unsigned short m_pid;
};
