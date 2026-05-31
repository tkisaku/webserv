#include <string>

#include "utils.hpp"
std::basic_string<char>::const_reference last(const std::string& str)
{
	return str.at(str.size() - 1);
}
