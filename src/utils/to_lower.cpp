#include <algorithm>
#include <cctype>

#include "utils.hpp"

std::string toLower(const std::string &input)
{
	std::string result = input;

	std::transform(result.begin(), result.end(), result.begin(), static_cast<int (*)(int)>(std::tolower));

	return result;
}
