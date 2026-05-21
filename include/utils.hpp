#ifndef WEBSERV_UTILS_HPP
#define WEBSERV_UTILS_HPP

#include <algorithm>
#include <string>

std::string toLower(const std::string &input);
std::string escape_crlf(const std::string &str);

const int MKSTEMP_TRYAL_MAX = 20;
int ft_mkstemp(char *template_str);

#endif
