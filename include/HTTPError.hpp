#ifndef HTTPERROR_HPP_
# define HTTPERROR_HPP_

# include "ServerExcept.hpp"

class HTTPError: public ProtcolError
{
	public:
		HTTPError(const std::string& msg): ProtcolError(msg) {}
		int	statuc_code(void) const { return (status_code_); }
	private:
		int	status_code_;
};

#endif
