#include <string>

#include "utils.hpp"
std::string join_path(const std::string& base, const std::string& child)
{
	if (base.empty()) return child;
	if (child.empty()) return base;
	if (last(base) == '/') return base + child;
	return base + '/' + child;
}
