#include "HttpMethod.hpp"

#include <cstring>

const MethodEntry method_table[] = {
	{"GET", GET}, {"POST", POST}, {"DELETE", DELETE}};

const size_t method_table_size = sizeof(method_table) / sizeof(method_table[0]);

Method get_method(const std::string& str)
{
	for (size_t i = 0; i < method_table_size; ++i)
	{
		size_t len = std::strlen(method_table[i].name);
		if (str.size() >= len && str.compare(0, len, method_table[i].name) == 0)
		{
			return method_table[i].value;
		}
	}
	return UNKNOWN;
}

std::string get_method_str(Method method)
{
	for (size_t i = 0; i < method_table_size; ++i)
	{
		if (method_table[i].value == method) return method_table[i].name;
	}
	return NULL;
}

size_t get_max_method_length()
{
	static size_t max_len = 0;
	static bool initialized = false;

	if (!initialized)
	{
		for (size_t i = 0; i < method_table_size; ++i)
		{
			size_t len = std::strlen(method_table[i].name);
			if (len > max_len)
			{
				max_len = len;
			}
		}
		initialized = true;
	}
	return max_len;
}

size_t get_min_method_length()
{
	static size_t min_len = 0;
	static bool initialized = false;

	if (!initialized)
	{
		for (size_t i = 0; i < method_table_size; ++i)
		{
			size_t len = std::strlen(method_table[i].name);
			if (len < min_len)
			{
				min_len = len;
			}
		}
		initialized = true;
	}
	return min_len;
}
