#ifndef POLLER2_HPP_
#define POLLER2_HPP_

#include <sys/epoll.h>

#include <vector>

class Poller  // epoll version
{
public:
	Poller(void);
	~Poller();
	enum Event
	{
		READ,
		WRITE
	};
	void             add(int fd, Event event);
	void             remove(int fd);
	void             modify(int fd, Event event);
	std::vector<int> poll(int timeout_sec);

private:
	uint32_t event_to_flag_(Event event);
	int      epoll_fd_;
};

#endif
