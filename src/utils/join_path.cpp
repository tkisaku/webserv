#include <string>

#include "utils.hpp"

std::string join_path(const std::string& base, const std::string& child)
{
	if (base.empty()) return child;
	if (child.empty()) return base;

	bool base_last_slash   = last(base) == '/';
	bool child_first_slash = child.at(0) == '/';
	if (base_last_slash && child_first_slash) return base + child.substr(1);
	if (base_last_slash || child_first_slash) return base + child;
	return base + '/' + child;
}
