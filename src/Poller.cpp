#include "Poller.hpp"
#include <cstring>
#include <stdexcept>
#include <sys/epoll.h>
#include <unistd.h>

Poller::Poller(void) : watching_fds_() {
  epoll_fd_ = epoll_create1(0);
  if (epoll_fd_ == -1)
    throw std::runtime_error("epoll_create1() failed");
}

Poller::~Poller() { close(epoll_fd_); }

void Poller::add(int fd, Event event) {
  watching_fds_.push_back(fd);
  struct epoll_event ev;
  memset(&ev, 0, sizeof(ev));
  ev.events = event_to_flag(event);
  ev.data.fd = fd;
  if (epoll_ctl(epoll_fd_, EPOLL_CTL_ADD, fd, &ev) == -1)
    throw std::runtime_error(std::string("epoll_ctl() failed: ") +
                             strerror(errno));
}

uint32_t Poller::event_to_flag(Event event) {
  switch (event) {
  case READ:
    return (EPOLLIN);
  case WRITE:
    return (EPOLLOUT);
  default:
    throw std::runtime_error("unknown event");
  }
}

void Poller::remove(int fd) {
  if (epoll_ctl(epoll_fd_, EPOLL_CTL_DEL, fd, NULL) == -1)
    throw std::runtime_error(std::string("epoll_ctl() failed: ") +
                             strerror(errno));
  for (std::vector<int>::iterator it = watching_fds_.begin();
       it != watching_fds_.end(); ++it) {
    if (*it == fd) {
      watching_fds_.erase(it);
      return;
    }
  }
}

void Poller::modify(int fd, Event event) {
  struct epoll_event ev;
  memset(&ev, 0, sizeof(ev));
  ev.events = event_to_flag(event);
  ev.data.fd = fd;
  if (epoll_ctl(epoll_fd_, EPOLL_CTL_MOD, fd, &ev) == -1)
    throw std::runtime_error(std::string("epoll_ctl() failed: ") +
                             strerror(errno));
}

std::vector<int> Poller::poll(int timeout_sec) {
  std::vector<int> fired_fds;
  static const int MAX_EVENTS = 100;
  struct epoll_event events[MAX_EVENTS];
  int timeout_ms = timeout_sec < 0 ? -1 : timeout_sec * 1000;
  int num_fd = epoll_wait(epoll_fd_, events, MAX_EVENTS, timeout_ms);
  if (num_fd == -1)
    throw std::runtime_error("epoll_wait() failed");
  else if (num_fd == 0)
    return (std::vector<int>());
  for (int i = 0; i < num_fd; ++i)
    fired_fds.push_back(events[i].data.fd);
  return (fired_fds);
}
