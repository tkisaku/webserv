#ifndef WEBSERV_UTILS_HPP
#define WEBSERV_UTILS_HPP

#include <algorithm>
#include <sstream>
#include <string>
#include <vector>

#include "strMap.hpp"
#include "HTTPStatusCode.hpp"

std::string toLower(const std::string& input);
std::string escape_crlf(const std::string& str);

void set_normal(StrMap& headers, const std::string& name,
				const std::string& value);
void set_cookie_header(std::vector<std::string>& cookie_headers,
					   const std::string& name, const std::string& value);
void set_content_length(StrMap& headers, size_t& content_length,
						const std::string& name, const std::string& value);
void set_status(HTTPStatusCode& status_code, const std::string& value);

bool is_ows(char c);

bool is_directory(const std::string& path);

template <typename Pred>
void remove_prefix(std::string& s, Pred target);
template <typename Pred>
void remove_suffix(std::string &s, Pred target);


bool start_with(const std::string& str, const std::string& old_prefix);
std::string replace_prefix(const std::string& str,
						   const std::string& old_prefix,
						   const std::string& new_prefix);

template <typename T>
std::string num_to_str(T Number);

#include "num_to_str.tpp"
#include "trim.tpp"
const int MKSTEMP_TRYAL_MAX = 20;
int ft_mkstemp(char* template_str);
const std::string webserv_mkstemp(const std::string& template_str);

std::string normalize_path(std::string path);
std::string join_path(const std::string& base, const std::string& child);

// bool is_directory(const std::string& path);

void copy_file_with_overwrite(const std::string& src_file_path,
							  const std::string& dst_file_path);
std::basic_string<char>::const_reference last(const std::string& str);
std::string join_path(const std::string& base, const std::string& child);

#endif
