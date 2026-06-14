#include "utils.hpp"
#include <algorithm>
#include <cctype>

std::string toLower(const std::string &input)
{
	std::string result = input;

	std::transform(result.begin(), result.end(), result.begin(), ::tolower);

	return result;
}
