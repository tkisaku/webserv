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


bool start_with(const std::string& str, const std::string& old_prefix);
std::string replace_prefix(const std::string& str,
						   const std::string& old_prefix,
						   const std::string& new_prefix);

template <typename T>
std::string num_to_str(T Number);

# include "trim.tpp"
# include "num_to_str.tpp"
const int MKSTEMP_TRYAL_MAX = 20;
int ft_mkstemp(char *template_str);
const std::string webserv_mkstemp(const std::string& template_str);

std::string normalize_path(std::string path);


enum PathType
{
	PATH_NOT_FOUND,
	PATH_FILE,
	PATH_DIR
};

PathType get_path_type(const std::string& path);

#endif
