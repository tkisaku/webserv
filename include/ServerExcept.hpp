#ifndef SERVEREXTENTION_HPP_
# define SERVEREXTENTION_HPP_

# include <stdexcept>

class ProtcolError: public std::runtime_error
{
	public:
		ProtcolError(const std::string& msg):std::runtime_error(msg) {}
};

class TimeoutError: public ProtcolError
{
	public:
		TimeoutError(const std::string& msg, double to_sec): ProtcolError(msg), timeout_sec_(to_sec) {}
		double	timeout_sec(void) const { return (timeout_sec_); }
	private:
		double	timeout_sec_;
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
