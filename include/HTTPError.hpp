#ifndef HTTPERROR_HPP_
# define HTTPERROR_HPP_

# include "ServerExcept.hpp"
# include "HttpStatusCode.hpp"

class HTTPError: public ProtcolError
{
	public:
		HTTPError(HttpStatusCode code): ProtcolError(getStatusMessage(code)), status_code_(code) {}
		int	status_code(void) const { return (status_code_); }
	private:
		HttpStatusCode	status_code_;
};

#endif
