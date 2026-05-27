#include "utils.hpp"

bool start_with(const std::string& str, const std::string& old_prefix)
{
	return (str.compare(0, old_prefix.size(), old_prefix) == 0);
}
