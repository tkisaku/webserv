#include <algorithm>
#include <cctype>

#include "utils.hpp"

std::string to_lower(const std::string &input)
{
	std::string result = input;

	std::transform(result.begin(), result.end(), result.begin(), static_cast<int (*)(int)>(std::tolower));

	return result;
}
