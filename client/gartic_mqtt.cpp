// gartic_mqtt.cpp
#include "gartic_mqtt.h"
#include <stdlib.h>

static void PutStr(std::string& o, const std::string& s) {
    o += (char)((s.size() >> 8) & 255); o += (char)(s.size() & 255); o += s;
}
static void PutLen(std::string& o, size_t n) {
    do { unsigned char b = (unsigned char)(n % 128); n /= 128; if (n) b |= 128; o += (char)b; } while (n);
}
static std::string Pkt(unsigned char first, const std::string& body) {
    std::string p; p += (char)first; PutLen(p, body.size()); p += body; return p;
}

GarticMqtt::GarticMqtt() : m_state(M_OFF), m_idx(0), m_t0(0), m_lastTx(0), m_pid(1) {}

void GarticMqtt::Close() {
    if (m_state == M_READY) m_sock.Send(Pkt(0xE0, ""));   // DISCONNECT
    m_sock.Close(); m_state = M_OFF; m_in.clear(); m_msgs.clear();
}

std::string GarticMqtt::UsedBroker() const { return m_idx < m_hosts.size() ? m_hosts[m_idx] : std::string(); }

bool GarticMqtt::Begin(const std::string& brokers, int defaultPort, const std::string& clientId) {
    Close();
    m_hosts.clear(); m_ports.clear(); m_idx = 0; m_cid = clientId;
    size_t st = 0;
    while (st <= brokers.size()) {
        size_t c = brokers.find(',', st);
        std::string h = brokers.substr(st, c == std::string::npos ? std::string::npos : c - st);
        st = (c == std::string::npos) ? brokers.size() + 1 : c + 1;
        while (!h.empty() && h[0] == ' ') h.erase(0, 1);
        while (!h.empty() && h[h.size() - 1] == ' ') h.erase(h.size() - 1);
        if (h.empty()) continue;
        int port = defaultPort;
        size_t k = h.find(':');
        if (k != std::string::npos) { port = atoi(h.c_str() + k + 1); h = h.substr(0, k); }
        m_hosts.push_back(h); m_ports.push_back(port);
    }
    if (m_hosts.empty()) return false;
    m_idx = (size_t)-1;
    return TryNext();
}

bool GarticMqtt::TryNext() {
    for (;;) {
        m_idx++;
        if (m_idx >= m_hosts.size()) { m_state = M_OFF; m_idx = m_hosts.size(); return false; }
        m_sock.Close(); m_in.clear();
        if (m_sock.Begin(m_hosts[m_idx].c_str(), m_ports[m_idx])) { m_state = M_TCP; m_t0 = GarticTickMs(); return true; }
    }
}

void GarticMqtt::Fail() {
    bool was = (m_state == M_READY);
    m_sock.Close();
    if (was) { m_state = M_OFF; return; }          // caiu depois de conectar: o jogo decide
    TryNext();                                     // falhou ao conectar: proximo broker
}

bool GarticMqtt::Tx(const std::string& pkt) {
    if (!m_sock.Send(pkt)) return false;
    m_lastTx = GarticTickMs();
    return true;
}

GarticMqtt::State GarticMqtt::Update() {
    if (m_state == M_OFF) return m_state;
    unsigned now = GarticTickMs();
    if (m_state == M_TCP) {
        GarticSocket::State s = m_sock.Poll();
        if (s == GarticSocket::S_CLOSED) { Fail(); return m_state; }
        if (s == GarticSocket::S_CONNECTED) {
            std::string v; PutStr(v, "MQTT"); v += (char)4; v += (char)0x02; v += (char)0; v += (char)30;   // clean session, keepalive 30 s
            PutStr(v, m_cid);
            if (!Tx(Pkt(0x10, v))) { Fail(); return m_state; }
            m_state = M_CONNACK; m_t0 = now;
        }
        return m_state;
    }
    if (m_state == M_CONNACK && now - m_t0 > 6000) { Fail(); return m_state; }
    char buf[2048];
    for (int g = 0; g < 16; g++) {
        int n = m_sock.Recv(buf, sizeof(buf));
        if (n < 0) { Fail(); return m_state; }
        if (n == 0) break;
        m_in.append(buf, n);
        if (m_in.size() > 128 * 1024) { Fail(); return m_state; }
    }
    Parse();
    if (m_state == M_READY && now - m_lastTx > 15000) { if (!Tx(Pkt(0xC0, ""))) Fail(); }
    return m_state;
}

void GarticMqtt::Parse() {
    for (;;) {
        if (m_in.size() < 2) return;
        unsigned char b0 = (unsigned char)m_in[0];
        size_t len = 0, mul = 1, i = 1;
        for (;; i++) {
            if (i >= m_in.size()) return;                 // incompleto
            unsigned char d = (unsigned char)m_in[i];
            len += (d & 127) * mul; mul *= 128;
            if (!(d & 128)) { i++; break; }
            if (i > 4) { Fail(); return; }
        }
        if (m_in.size() < i + len) return;                // corpo incompleto
        std::string body = m_in.substr(i, len);
        m_in.erase(0, i + len);
        int type = b0 >> 4;
        if (type == 2) {                                   // CONNACK
            if (body.size() >= 2 && body[1] == 0) m_state = M_READY;
            else { Fail(); return; }
        } else if (type == 3 && body.size() >= 2) {        // PUBLISH
            size_t tl = ((unsigned char)body[0] << 8) | (unsigned char)body[1];
            if (body.size() < 2 + tl) continue;
            size_t pos = 2 + tl;
            if ((b0 >> 1) & 3) pos += 2;                   // QoS>0 traz packet id (nao usamos)
            if (pos > body.size()) continue;
            if (m_msgs.size() < 2000) m_msgs.push_back(std::make_pair(body.substr(2, tl), body.substr(pos)));
        }
        // SUBACK/UNSUBACK/PINGRESP: ignorados
    }
}

bool GarticMqtt::Subscribe(const std::string& topic) {
    if (m_state != M_READY) return false;
    std::string v; v += (char)(m_pid >> 8); v += (char)(m_pid & 255); m_pid++; if (!m_pid) m_pid = 1;
    PutStr(v, topic); v += (char)0;
    if (!Tx(Pkt(0x82, v))) { Fail(); return false; }
    return true;
}
bool GarticMqtt::Unsubscribe(const std::string& topic) {
    if (m_state != M_READY) return false;
    std::string v; v += (char)(m_pid >> 8); v += (char)(m_pid & 255); m_pid++; if (!m_pid) m_pid = 1;
    PutStr(v, topic);
    if (!Tx(Pkt(0xA2, v))) { Fail(); return false; }
    return true;
}
bool GarticMqtt::Publish(const std::string& topic, const std::string& payload) {
    if (m_state != M_READY) return false;
    std::string v; PutStr(v, topic); v += payload;
    if (!Tx(Pkt(0x30, v))) { Fail(); return false; }
    return true;
}
bool GarticMqtt::Pop(std::string& topic, std::string& payload) {
    if (m_msgs.empty()) return false;
    topic = m_msgs.front().first; payload = m_msgs.front().second; m_msgs.pop_front();
    return true;
}
