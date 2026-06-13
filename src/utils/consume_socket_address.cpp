#include <string>
#include <stdexcept>
#include "Logger.hpp"

int	consume_digit(std::string::const_iterator& cur, std::string::const_iterator& end)
{
	if (cur == end)
		throw std::invalid_argument("string ended unexpectedly");
	if (!std::isdigit(*cur))
		throw std::invalid_argument("it's not digit");
	return (*cur++ - '0');
}

int	consume_eight_bit_unsigned_number(std::string::const_iterator& cur, std::string::const_iterator& end)
{
	int result = 0;
	int digit;
	for (int i = 0; i < 3; ++i)
	{
		try
		{
			digit = consume_digit(cur, end);
			if (i == 0 && digit == 0)
			{
				if (cur != end && !std::isdigit(*cur))
					return (0);
				throw std::invalid_argument("starts with zero");
			}
			result = result * 10 + digit;
		}
		catch (const std::invalid_argument& e)
		{
			if (digit == 0) throw;
			if (i == 0) throw std::invalid_argument("it's not number");
			return (result);
		}
	}
	if (result < 0x00 || 0xFF < result)
		throw std::out_of_range("out of range of unsigned 8 bit");
	return (result);
}

char	consume_char(std::string::const_iterator& cur, std::string::const_iterator& end)
{
	if (cur == end)
		throw std::invalid_argument("string ended unexpectedly");
	return (*cur++);
}

std::string	consume_ip_address(std::string::const_iterator& cur, std::string::const_iterator& end)
{
	std::string::const_iterator start = cur;
	consume_eight_bit_unsigned_number(cur, end);
	for (int i = 0; i < 3; ++i)
	{
		if (consume_char(cur, end) != '.')
			throw std::invalid_argument("invalid ip address format: need '.'");
		consume_eight_bit_unsigned_number(cur, end);
	}
	return (std::string(start, cur));
}

int consume_port_number(std::string::const_iterator& cur, std::string::const_iterator& end)
{
	int	result = 0;
	try
	{
		while (cur != end)
		{
			result = result * 10 + consume_digit(cur, end);
			if (result > 65535)
				throw std::out_of_range("out of range of port number");
		}
	}
	catch (...)
	{
		if (result < 1024 || 65535 < result)
			throw std::out_of_range("out of range of port number");
	}
	return (result);
}

std::string	consume_socket_address(std::string::const_iterator& cur, std::string::const_iterator& end)
{
	std::string::const_iterator start = cur;
	consume_ip_address(cur, end);
	if (consume_char(cur, end) != ':')
		throw std::invalid_argument("invalid socket address format: need ':'");
	consume_port_number(cur, end);
	if (cur != end)
		throw std::invalid_argument("invalid socket address format");
	return (std::string(start, cur));
}
