#include "common/net.h"

#ifdef _WIN32
  #include <windows.h>
#else
  #include <cstring>
#endif

bool net_init() {
#ifdef _WIN32
  WSADATA wsa{};
  return WSAStartup(MAKEWORD(2, 2), &wsa) == 0;
#else
  return true;
#endif
}

void net_shutdown() {
#ifdef _WIN32
  WSACleanup();
#endif
}

bool udp_open(UdpSocket& sock, uint16_t bind_port) {
  sock.s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
  if (sock.s == INVALID_SOCKET) return false;

  sockaddr_in addr{};
  addr.sin_family = AF_INET;
  addr.sin_addr.s_addr = htonl(INADDR_ANY);
  addr.sin_port = htons(bind_port);

  if (bind(sock.s, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
    udp_close(sock);
    return false;
  }
  return true;
}

bool udp_set_target(sockaddr_in& out, const std::string& ip, uint16_t port) {
  out = {};
  out.sin_family = AF_INET;
  out.sin_port = htons(port);
#ifdef _WIN32
  return inet_pton(AF_INET, ip.c_str(), &out.sin_addr) == 1;
#else
  return inet_aton(ip.c_str(), &out.sin_addr) != 0;
#endif
}

int udp_sendto(UdpSocket& sock, const sockaddr_in& to, const void* data, int len) {
  return sendto(sock.s, (const char*)data, len, 0, (const sockaddr*)&to, sizeof(to));
}

int udp_recvfrom(UdpSocket& sock, void* data, int len, sockaddr_in& from) {
#ifdef _WIN32
  int fromlen = sizeof(from);
#else
  socklen_t fromlen = sizeof(from);
#endif
  return recvfrom(sock.s, (char*)data, len, 0, (sockaddr*)&from, &fromlen);
}

void udp_close(UdpSocket& sock) {
  if (sock.s != INVALID_SOCKET) {
#ifdef _WIN32
    closesocket(sock.s);
#else
    close(sock.s);
#endif
    sock.s = INVALID_SOCKET;
  }
}
