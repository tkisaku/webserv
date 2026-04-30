#include "Connection.hpp"
#include <cstring>
#include <netinet/in.h>
#include <stdexcept>
#include <sys/socket.h>

namespace {
void init_socket_address(struct sockaddr_in &addr, in_addr_t ip_addr,
                         unsigned short port_number) {
  memset(&addr, 0, sizeof(addr));
  addr.sin_family = AF_INET;
  addr.sin_addr.s_addr = ip_addr;
  addr.sin_port = htons(port_number);
}

int init_listen_sock_fd(unsigned short port_number, int &fd,
                        struct sockaddr_in &addr) {
  static const std::size_t MAX_PENDING = 5;
  init_socket_address(addr, htonl(INADDR_ANY), port_number);
  fd = socket(PF_INET, SOCK_STREAM, IPPROTO_TCP);
  if (fd < 0)
    throw std::runtime_error("socket() failed");
  int opt = 1;
  if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0)
    throw std::runtime_error("setsockopt() failed");
  if (bind(fd, reinterpret_cast<struct sockaddr *>(&addr), sizeof(addr)) < 0)
    throw std::runtime_error("bind() failed");
  if (listen(fd, MAX_PENDING) < 0)
    throw std::runtime_error("listen() failed");
  return (fd);
}
} // namespace

// Listen Connection
// bind here
// REFACT: init_listen_sock_fd
Connection::Connection(unsigned short listen_port) {
  this->state = LISTENING_CLINENT;
  struct sockaddr_in addr;
  init_listen_sock_fd(listen_port, this->sock_fd_, addr);
}
// Client Connection
// TODO: maybe state is useless because it must be defined as RECIEVING_REQUEST
Connection::Connection(int fd, Connection::State state) {
  this->sock_fd_ = fd;
  this->state = state;
}
