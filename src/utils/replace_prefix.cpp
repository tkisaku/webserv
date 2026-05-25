#include "utils.hpp"

std::string replace_prefix(const std::string& str,
						   const std::string& old_prefix,
						   const std::string& new_prefix)
{
	if (!start_with(str, old_prefix))
		throw std::invalid_argument("Prefix mismatch: cannot replace");
	return new_prefix + str.substr(old_prefix.size());
}
