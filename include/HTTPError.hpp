#ifndef HTTPERROR_HPP_
# define HTTPERROR_HPP_

# include "ServerExcept.hpp"
# include "HTTPStatusCode.hpp"


class HTTPError: public ProtcolError
{
	public:
		HTTPError(HTTPStatusCode code): ProtcolError(getStatusMessage(code)), status_code_(code) {}
		HTTPStatusCode	status_code(void) const { return (status_code_); }
	private:
		HTTPStatusCode	status_code_;
};

#endif
