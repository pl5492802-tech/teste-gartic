// gartic_net.cpp
#include "gartic_net.h"
#include <string.h>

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
  #include <netdb.h>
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


// Aceita IP em texto (203.0.113.10) ou nome (meujogo.duckdns.org). Nome usa o DNS do console.
static bool ResolveHost(const char* host, unsigned long& ip) {
    if (!host || !*host) return false;
#if defined(_XBOX) || defined(_WIN32)
    ip = inet_addr(host);
    if (ip != 0xFFFFFFFFul && ip != 0) return true;
  #if defined(_WIN32) && !defined(_XBOX)
    { hostent* he = gethostbyname(host); if (he && he->h_addrtype == AF_INET && he->h_addr_list[0]) { memcpy(&ip, he->h_addr_list[0], 4); return ip != 0; } }
  #endif
    return false;
#else
    { struct in_addr ia; if (inet_pton(AF_INET, host, &ia) == 1) { ip = ia.s_addr; return ip != 0; } }
    struct addrinfo hints; memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET; hints.ai_socktype = SOCK_STREAM;
    struct addrinfo* res = 0;
    if (getaddrinfo(host, 0, &hints, &res) != 0 || !res) return false;
    bool ok = false;
    for (struct addrinfo* p = res; p; p = p->ai_next)
        if (p->ai_family == AF_INET && p->ai_addr) { ip = ((struct sockaddr_in*)p->ai_addr)->sin_addr.s_addr; ok = (ip != 0); break; }
    freeaddrinfo(res);
    return ok;
#endif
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
