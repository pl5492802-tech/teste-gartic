// gartic_net.cpp
#include "gartic_net.h"
#include <string.h>
#include <stdlib.h>

#if defined(_XBOX)
  // ---- Xbox 360 (XDK): Winsock ----
  #include <xtl.h>
  #include <winsockx.h>
  typedef int socklen_t_;
  #define G_INVALID INVALID_SOCKET
  #define G_CLOSE closesocket
  #define G_WOULDBLOCK (WSAGetLastError() == WSAEWOULDBLOCK)
  #define G_INPROGRESS (WSAGetLastError() == WSAEWOULDBLOCK)
  static bool g_netInit = false;
  static void NetInitOnce() {
      if (g_netInit) return;
      g_netInit = true;
      XNetStartupParams xnsp; memset(&xnsp, 0, sizeof(xnsp));
      xnsp.cfgSizeOfStruct = sizeof(XNetStartupParams);
      xnsp.cfgFlags = XNET_STARTUP_BYPASS_SECURITY;   // permite falar com IPs comuns (servidor proprio)
      XNetStartup(&xnsp);
      WSADATA wd; WSAStartup(MAKEWORD(2, 2), &wd);
  }
  unsigned GarticTickMs() { return (unsigned)GetTickCount(); }
  static void SetNonBlocking(int s) { u_long m = 1; ioctlsocket((SOCKET)s, FIONBIO, &m); }
#elif defined(_WIN32)
  #include <winsock2.h>
  #define G_INVALID INVALID_SOCKET
  #define G_CLOSE closesocket
  #define G_WOULDBLOCK (WSAGetLastError() == WSAEWOULDBLOCK)
  #define G_INPROGRESS (WSAGetLastError() == WSAEWOULDBLOCK)
  static bool g_netInit = false;
  static void NetInitOnce() { if (!g_netInit) { g_netInit = true; WSADATA wd; WSAStartup(MAKEWORD(2, 2), &wd); } }
  unsigned GarticTickMs() { return (unsigned)GetTickCount(); }
  static void SetNonBlocking(int s) { u_long m = 1; ioctlsocket((SOCKET)s, FIONBIO, &m); }
#else
  // ---- POSIX (Linux/macOS): usado para testar no PC ----
  #include <sys/types.h>
  #include <sys/socket.h>
  #include <sys/select.h>
  #include <netinet/in.h>
  #include <netinet/tcp.h>
  #include <arpa/inet.h>
  #include <stdlib.h>
  #include <unistd.h>
  #include <fcntl.h>
  #include <errno.h>
  #include <time.h>
  #define G_INVALID (-1)
  #define G_CLOSE close
  #define G_WOULDBLOCK (errno == EAGAIN || errno == EWOULDBLOCK)
  #define G_INPROGRESS (errno == EINPROGRESS)
  static void NetInitOnce() {}
  unsigned GarticTickMs() { struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts); return (unsigned)(ts.tv_sec * 1000u + ts.tv_nsec / 1000000u); }
  static void SetNonBlocking(int s) { int f = fcntl(s, F_GETFL, 0); fcntl(s, F_SETFL, f | O_NONBLOCK); }
#endif

GarticSocket::GarticSocket() : m_state(S_CLOSED), m_sock(-1), m_startMs(0) {}
GarticSocket::~GarticSocket() { Close(); }

void GarticSocket::Close() {
    if (m_sock != -1 && m_sock != (int)G_INVALID) G_CLOSE(m_sock);
    m_sock = -1;
    m_state = S_CLOSED;
    m_out.clear();
}


// ---------------- resolucao de nome (DNS proprio, via UDP) ----------------
// O console/xsdk nao tem gethostbyname/getaddrinfo, entao o jogo fala DNS direto com
// servidores publicos (8.8.8.8 e 1.1.1.1). Assim o jogador nunca digita IP: o jogo usa
// um nome (ex.: meujogo.duckdns.org) e o IP do servidor pode mudar sem recompilar.
static bool ParseIpLiteral(const char* s, unsigned long& ip) {
    unsigned v[4]; int n = 0; unsigned cur = 0; bool have = false;
    for (const char* p = s;; ++p) {
        if (*p >= '0' && *p <= '9') { cur = cur * 10 + (unsigned)(*p - '0'); have = true; if (cur > 255) return false; }
        else if (*p == '.' || *p == 0) {
            if (!have || n >= 4) return false;
            v[n++] = cur; cur = 0; have = false;
            if (*p == 0) break;
        } else return false;
    }
    if (n != 4) return false;
    unsigned char b[4] = { (unsigned char)v[0], (unsigned char)v[1], (unsigned char)v[2], (unsigned char)v[3] };
    memcpy(&ip, b, 4);   // ordem de rede
    return ip != 0;
}

static bool DnsQueryA(const char* name, unsigned long dnsIp, int dnsPort, unsigned long& out, int timeoutMs) {
    unsigned char q[300]; int n = 0;
    const unsigned short id = 0x4747;
    q[n++] = id >> 8; q[n++] = id & 255; q[n++] = 0x01; q[n++] = 0x00;   // recursao desejada
    q[n++] = 0; q[n++] = 1; q[n++] = 0; q[n++] = 0; q[n++] = 0; q[n++] = 0; q[n++] = 0; q[n++] = 0;
    const char* p = name;
    while (*p) {
        const char* dot = p; while (*dot && *dot != '.') ++dot;
        int len = (int)(dot - p);
        if (len <= 0 || len > 63 || n + len + 6 > (int)sizeof(q)) return false;
        q[n++] = (unsigned char)len; memcpy(q + n, p, (size_t)len); n += len;
        p = *dot ? dot + 1 : dot;
    }
    q[n++] = 0; q[n++] = 0; q[n++] = 1; q[n++] = 0; q[n++] = 1;           // tipo A, classe IN

    int s = (int)socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s == (int)G_INVALID) return false;
    sockaddr_in a; memset(&a, 0, sizeof(a));
    a.sin_family = AF_INET; a.sin_port = htons((unsigned short)dnsPort); a.sin_addr.s_addr = dnsIp;
    bool ok = false;
    if (sendto(s, (const char*)q, n, 0, (sockaddr*)&a, sizeof(a)) == n) {
        unsigned start = GarticTickMs();
        for (;;) {
            int left = timeoutMs - (int)(GarticTickMs() - start);
            if (left <= 0) break;
            fd_set rf; FD_ZERO(&rf); FD_SET((unsigned)s, &rf);
            timeval tv; tv.tv_sec = left / 1000; tv.tv_usec = (left % 1000) * 1000;
            if (select(s + 1, &rf, NULL, NULL, &tv) <= 0) break;
            unsigned char r[512];
            int len = (int)recvfrom(s, (char*)r, sizeof(r), 0, NULL, NULL);
            if (len < 12 || r[0] != (id >> 8) || r[1] != (id & 255)) continue;   // resposta de outra coisa
            if ((r[3] & 15) != 0) break;                                         // erro do DNS (nome nao existe)
            int qd = (r[4] << 8) | r[5], an = (r[6] << 8) | r[7];
            int i = 12;
            for (int k = 0; k < qd && i < len; k++) {   // pula as perguntas
                while (i < len && r[i]) { if ((r[i] & 0xC0) == 0xC0) { i++; break; } i += r[i] + 1; }
                i += 1 + 4;
            }
            for (int k = 0; k < an && i + 10 <= len; k++) {
                while (i < len && r[i]) { if ((r[i] & 0xC0) == 0xC0) { i++; break; } i += r[i] + 1; }
                i += 1;
                if (i + 10 > len) break;
                int type = (r[i] << 8) | r[i + 1], rdlen = (r[i + 8] << 8) | r[i + 9];
                i += 10;
                if (i + rdlen > len) break;
                if (type == 1 && rdlen == 4) { memcpy(&out, r + i, 4); ok = (out != 0); break; }
                i += rdlen;   // CNAME etc.: segue para o proximo
            }
            break;
        }
    }
    G_CLOSE(s);
    return ok;
}

// Aceita IP em texto (203.0.113.10) ou nome (meujogo.duckdns.org).
static bool ResolveHost(const char* host, unsigned long& ip) {
    if (!host || !*host) return false;
    if (ParseIpLiteral(host, ip)) return true;
    if (strcmp(host, "localhost") == 0) { ParseIpLiteral("127.0.0.1", ip); return true; }
    unsigned long dns[3]; int nd = 0;
#if !defined(_XBOX) && !defined(_WIN32)
    const char* env = getenv("GARTIC_DNS");            // so para testar no PC: "127.0.0.1:5353"
    int port = 53;
    if (env && *env) {
        char tmp[64]; strncpy(tmp, env, sizeof(tmp) - 1); tmp[sizeof(tmp) - 1] = 0;
        char* c = strchr(tmp, ':'); if (c) { *c = 0; port = atoi(c + 1); }
        unsigned long e; if (ParseIpLiteral(tmp, e)) { dns[nd++] = e; return DnsQueryA(host, dns[0], port, ip, 1500); }
    }
#else
    const int port = 53;
#endif
    unsigned long d; 
    if (ParseIpLiteral("8.8.8.8", d)) dns[nd++] = d;
    if (ParseIpLiteral("1.1.1.1", d)) dns[nd++] = d;
    for (int i = 0; i < nd; i++)
        if (DnsQueryA(host, dns[i], port, ip, 2000)) return true;
    return false;
}

bool GarticSocket::Begin(const char* host, int port) {
    Close();
    NetInitOnce();
    unsigned long ip = 0;
    if (!ResolveHost(host, ip)) return false;
    int s = (int)socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == (int)G_INVALID) return false;
    SetNonBlocking(s);
    int one = 1;
    setsockopt(s, IPPROTO_TCP, TCP_NODELAY, (const char*)&one, sizeof(one));
    sockaddr_in a; memset(&a, 0, sizeof(a));
    a.sin_family = AF_INET;
    a.sin_port = htons((unsigned short)port);
    a.sin_addr.s_addr = ip;
    int r = connect(s, (sockaddr*)&a, sizeof(a));
    m_sock = s;
    m_startMs = GarticTickMs();
    if (r == 0) { m_state = S_CONNECTED; return true; }
    if (G_INPROGRESS) { m_state = S_CONNECTING; return true; }
    Close();
    return false;
}

GarticSocket::State GarticSocket::Poll() {
    if (m_state != S_CONNECTING) return m_state;
    if (GarticTickMs() - m_startMs > 8000) { Close(); return m_state; }   // 8 s de limite
    fd_set wf, ef; FD_ZERO(&wf); FD_ZERO(&ef);
    FD_SET((unsigned)m_sock, &wf); FD_SET((unsigned)m_sock, &ef);
    timeval tv; tv.tv_sec = 0; tv.tv_usec = 0;
    int r = select(m_sock + 1, NULL, &wf, &ef, &tv);
    if (r > 0) {
        if (FD_ISSET((unsigned)m_sock, &ef)) { Close(); return m_state; }
        int err = 0;
#if defined(_XBOX) || defined(_WIN32)
        int len = sizeof(err);
#else
        socklen_t len = sizeof(err);
#endif
#if defined(__XSDK__)
        // xsdk: o XAM recusa SO_ERROR, entao confirma a conexao com um recv sem bloquear
        (void)err; (void)len;
        char probe;
        int pr = (int)recv(m_sock, &probe, 1, 0);
        if (pr == 0 || (pr < 0 && !G_WOULDBLOCK)) { Close(); return m_state; }
#else
        getsockopt(m_sock, SOL_SOCKET, SO_ERROR, (char*)&err, &len);
        if (err != 0) { Close(); return m_state; }
#endif
        m_state = S_CONNECTED;
    }
    return m_state;
}

void GarticSocket::Flush() {
    while (!m_out.empty() && m_state == S_CONNECTED) {
        int n = (int)send(m_sock, m_out.data(), (int)m_out.size(), 0);
        if (n > 0) { m_out.erase(0, n); continue; }
        if (n < 0 && G_WOULDBLOCK) return;
        Close();
        return;
    }
}

bool GarticSocket::Send(const std::string& data) {
    if (m_state != S_CONNECTED) return false;
    if (m_out.size() > 64 * 1024) { Close(); return false; }   // fila travada: derruba
    m_out += data;
    Flush();
    return m_state == S_CONNECTED;
}

int GarticSocket::Recv(char* buf, int maxlen) {
    if (m_state != S_CONNECTED) return -1;
    Flush();
    int n = (int)recv(m_sock, buf, maxlen, 0);
    if (n > 0) return n;
    if (n == 0) { Close(); return -1; }
    if (G_WOULDBLOCK) return 0;
    Close();
    return -1;
}
