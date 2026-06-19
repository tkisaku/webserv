#ifndef WEBSERV_UTILS_HPP
#define WEBSERV_UTILS_HPP
#include <string>
#include <vector>

#include "Config.hpp"
#include "HTTPStatusCode.hpp"
#include "strMap.hpp"

std::string to_lower(const std::string& input);
bool        all_of(const std::string& s, bool (*pred)(unsigned char));
std::string escape_crlf(const std::string& str);

void set_normal_header(StrMap& headers, const std::string& name, const std::string& value);
void set_cookie_header(StrMap& headers, const std::string& name, const std::string& value);
void set_set_cookie_header(std::vector<std::string>& cookie_headers, const std::string& name, const std::string& value);
void set_content_length(StrMap& headers, size_t& content_length, const std::string& name, const std::string& value);
void set_status(HTTPStatusCode& status_code, const std::string& value);

bool is_ows(char c);

bool expect_directory(const std::string& path);
bool expect_file(std::string const& file_path);

template <typename Pred>
void remove_prefix(std::string& s, Pred target);
template <typename Pred>
void remove_suffix(std::string& s, Pred target);

bool start_with(const std::string& str, const std::string& old_prefix);

template <typename T>
std::string num_to_str(T number);

#include "num_to_str.tpp"
#include "trim.tpp"
const int         MKSTEMP_TRYAL_MAX = 20;
int               ft_mkstemp(char* template_str);
const std::string webserv_mkstemp(const std::string& template_str);

std::string normalize_path(std::string const& path);
std::string join_path(const std::string& base, const std::string& child);

void                                     copy_stream(std::ofstream& dst, std::ifstream& src, const std::string& ctx);
void                                     copy_file_with_overwrite(const std::string& src_file_path, const std::string& dst_file_path);
std::basic_string<char>::const_reference last(const std::string& str);
std::string                              join_path(const std::string& base, const std::string& child);

const LocationConf* detect_location(const ServerConf& server_conf, std::string const& req_path);
bool                is_absolute_path(const std::string& path);

std::string consume_socket_address(std::string::const_iterator& cur, std::string::const_iterator& end);
std::string consume_ip_address(std::string::const_iterator& cur, std::string::const_iterator& end);
char        consume_char(std::string::const_iterator& cur, std::string::const_iterator& end);
int         consume_port_number(std::string::const_iterator& cur, std::string::const_iterator& end);

#endif
