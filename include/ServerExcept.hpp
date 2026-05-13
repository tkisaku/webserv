#ifndef SERVEREXTENTION_HPP_
# define SERVEREXTENTION_HPP_

# include <stdexcept>

class ProtcolError: public std::runtime_error
{
	public:
		ProtcolError(const std::string& msg):std::runtime_error(msg) {}
};

class ConnectionError: public std::runtime_error
{
	public:
		ConnectionError(const std::string& msg):std::runtime_error(msg) {}
};

class SystemError: public std::runtime_error
{
	public:
		SystemError(const std::string& msg):std::runtime_error(msg) {}
};

#endif
