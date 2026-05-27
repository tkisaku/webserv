#include "utils.hpp"
template <typename Pred>
void remove_prefix(std::string& s, Pred target)
{
	std::string::size_type removeSize = 0;
	while (removeSize < s.size() && target(s[removeSize])) removeSize++;
	s.erase(0, removeSize);
}

template <typename Pred>
void remove_suffix(std::string& s, Pred target)
{
	std::string::size_type pos = s.size();

	while (pos > 0 && target(s[pos - 1])) --pos;

	s.erase(pos);
}
