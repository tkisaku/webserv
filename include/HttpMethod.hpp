#ifndef HTTP_METHOD_HPP
#define HTTP_METHOD_HPP

#include <string>

enum Method
{
	GET,
	POST,
	DELETE,
	UNKNOWN
};

struct MethodEntry
{
	const char* name;
	Method value;
};

extern const MethodEntry method_table[];
extern const size_t method_table_size;

Method get_method(const std::string& str);
std::string get_method_str(Method method);
size_t get_max_method_length();
size_t get_min_method_length();

#endif
