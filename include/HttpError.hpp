#ifndef HTTPERROR_HPP_
# define HTTPERROR_HPP_

# include <stdexcept>
# include "HttpStatusCode.hpp"

class HttpError : public std::runtime_error
	{
		public:
		int status_code;
		HttpError(HttpStatusCode status_code)
			: std::runtime_error(getStatusMessage(status_code)),
			  status_code(status_code)
		{
		}
	};

#endif
