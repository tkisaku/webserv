#ifndef WEBSERV_UTILS_HPP
#define WEBSERV_UTILS_HPP

# include <algorithm>
# include <string>
# include <sstream>
std::string toLower(const std::string &input);
std::string escape_crlf(const std::string &str);

bool is_ows(char c);

template <typename Pred>
void remove_prefix(std::string &s, Pred target);
template <typename Pred>
void remove_suffix(std::string &s, Pred target);

template <typename T>
std::string num_to_str(T Number);

# include "../src/utils/trim.tpp"
# include "../src/utils/num_to_str.tpp"
const int MKSTEMP_TRYAL_MAX = 20;
int ft_mkstemp(char *template_str);

#endif
