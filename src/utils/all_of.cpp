#include <string>
bool all_of(const std::string &s, bool (*pred)(unsigned char))
{
	for (size_t i = 0; i < s.size(); i++)
		if (!pred(static_cast<unsigned char>(s[i]))) return false;
	return true;
}
