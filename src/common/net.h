#pragma once
#include <string>

#ifdef _WIN32
  #ifndef NOMINMAX
  #define NOMINMAX
  #endif

  #define WIN32_LEAN_AND_MEAN
  #include <winsock2.h>
  #include <ws2tcpip.h>
  #pragma comment(lib, "Ws2_32.lib")
#else
  #include <sys/socket.h>
  #include <netinet/in.h>
  #include <arpa/inet.h>
  #include <unistd.h>
  using SOCKET = int;
  static constexpr int INVALID_SOCKET = -1;
  static constexpr int SOCKET_ERROR = -1;
#endif

struct UdpSocket {
  SOCKET s = INVALID_SOCKET;
};

bool net_init();
void net_shutdown();

bool udp_open(UdpSocket& sock, uint16_t bind_port);
bool udp_set_target(sockaddr_in& out, const std::string& ip, uint16_t port);

int  udp_sendto(UdpSocket& sock, const sockaddr_in& to, const void* data, int len);
int  udp_recvfrom(UdpSocket& sock, void* data, int len, sockaddr_in& from);

void udp_close(UdpSocket& sock);
