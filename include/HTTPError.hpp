#ifndef HTTPERROR_HPP
#define HTTPERROR_HPP

#include "HTTPStatusCode.hpp"
#include "ServerExcept.hpp"

class HTTPError : public ProtcolError
{
public:
	HTTPError(HTTPStatusCode code) : ProtcolError(get_status_message(code)), status_code_(code) {}
	HTTPStatusCode status_code(void) const { return (status_code_); }

private:
	HTTPStatusCode status_code_;
};

#endif
