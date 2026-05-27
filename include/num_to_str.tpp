#include "utils.hpp"
#include <sstream>

template <typename T>
std::string num_to_str(T Number)
{
	std::ostringstream ss;
	ss << Number;
	return ss.str();
}
