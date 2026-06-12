#include <unistd.h>

#include "Connection.hpp"
#include "HTTPResponseBuilder.hpp"

bool CgiProcess::read(Connection* conn)
{
	char buf[4096];
	while (true)
	{
		ssize_t n = ::read(conn->cgi_read, buf, sizeof(buf));
		if (n > 0)
		{
			try
			{
				cgi_rd_buf_.append(buf, static_cast<size_t>(n));
			}
			catch (const std::runtime_error& e)
			{
				throw HTTPError(SC_BAD_GATEWAY);
			}
			cgi_rd_size_ += n;
			if (cgi_rd_size_ > CGI_RD_MAX_SIZE) throw HTTPError(SC_BAD_GATEWAY);
			continue;
		}
		if (n == 0) return true;
		if (errno == EAGAIN) break;
		throw HTTPError(SC_BAD_GATEWAY);
	}
	return false;
}
