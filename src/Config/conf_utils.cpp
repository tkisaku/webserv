#include <cmath>

#include "Config.hpp"
IJSONValue* find_key(const JSONObject& obj, const std::string& key)
{
	std::map<std::string, IJSONValue*>::const_iterator it =
		obj.data().find(key);
	if (it == obj.data().end()) return (NULL);
	return (it->second);
}
IJSONValue* expect_key(const JSONObject& obj, const std::string& key)
{
	IJSONValue* value = find_key(obj, key);
	if (!value) throw std::invalid_argument("\"" + key + "\" not found");
	return (value);
}

bool is_integer(double d) { return (std::floor(d) == d); }
