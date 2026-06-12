#include "JSONValue.hpp"

#include <string>
#include <vector>
#include <map>
#include <iostream>

std::ostream& operator<<(std::ostream& os, const IJSONValue& json_value)
{
	json_value.print(os);
	return os;
}

JSONNull::JSONNull(void) : JSONValue<void*>(0) {}

JSONNull::~JSONNull() {}

void JSONNull::print(std::ostream& os) const { os << "null"; }

JSONBoolean::JSONBoolean(bool value) : JSONValue<bool>(value) {}

JSONBoolean::~JSONBoolean() {}

void JSONBoolean::print(std::ostream& os) const { os << (data() ? "true" : "false"); }

JSONNumber::JSONNumber(double number) : JSONValue<double>(number) {}

JSONNumber::~JSONNumber() {}

void JSONNumber::print(std::ostream& os) const { os << data(); }

JSONString::JSONString(const std::string& string) : JSONValue<std::string>(string) {}

JSONString::~JSONString() {}

void JSONString::print(std::ostream& os) const { os << '"' << data() << '"'; }

bool JSONString::operator<(const JSONString& rhs) const { return (data() < rhs.data()); }

JSONArray::JSONArray(void): JSONValue<std::vector<IJSONValue*> >(std::vector<IJSONValue*>()) {}

JSONArray::JSONArray(const std::vector<IJSONValue*>& array): JSONValue<std::vector<IJSONValue*> >(array) {}

JSONArray::~JSONArray()
{
	for (std::vector<IJSONValue*>::const_iterator it = data().begin(); it != data().end(); ++it)
		delete *it;
}

void JSONArray::print(std::ostream& os) const
{
	os << "[";
	for (std::vector<IJSONValue*>::const_iterator it = data().begin(); it != data().end(); ++it)
	{
		if (it != data().begin())
			os << ", ";
		(*it)->print(os);
	}
	os << "]";
}

JSONObject::JSONObject(void): JSONValue<std::map<std::string, IJSONValue*> >(std::map<std::string, IJSONValue*>()) {}

JSONObject::JSONObject(const std::map<std::string, IJSONValue*> &object): JSONValue<std::map<std::string, IJSONValue*> >(object) {}

JSONObject::~JSONObject()
{
	for (std::map<std::string, IJSONValue*>::const_iterator it = data().begin(); it != data().end(); ++it)
	{
		delete it->second;
	}
}

void JSONObject::print(std::ostream& os) const
{
	os << "{";
	for (std::map<std::string, IJSONValue*>::const_iterator it = data().begin(); it != data().end(); ++it)
	{
		if (it != data().begin())
			os << ", ";
		os << '"' << it->first << '"';
		os << ":";
		it->second->print(os);
	}
	os << "}";
}
