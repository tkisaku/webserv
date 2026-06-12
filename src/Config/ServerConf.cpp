#include <sstream>

#include "Config.hpp"
#include "utils.hpp"

ServerConf::ServerConf(const JSONObject& obj)
{
	set_listens_(obj);
	set_error_pages_(obj);
	set_locations_(obj);
	return;
}

std::ostream& operator<<(std::ostream& os, const ServerConf& server_conf)
{
	os << "{";
	os << "listen:";
	for (std::set<int>::const_iterator it = server_conf.listens().begin();
		 it != server_conf.listens().end(); ++it)
		os << *it << ", ";
	os << "error pages:";
	for (std::map<int, std::string>::const_iterator it =
			 server_conf.error_pages().begin();
		 it != server_conf.error_pages().end(); ++it)
		os << it->first << ":" << it->second << ", ";
	os << "locations:";
	for (std::vector<LocationConf>::const_iterator it =
			 server_conf.locations().begin();
		 it != server_conf.locations().end(); ++it)
		os << *it << ", ";
	os << "}";
	return (os);
}

void ServerConf::set_listens_(const JSONObject& obj)
{
	JSONArray* listen_array =
		dynamic_cast<JSONArray*>(expect_key(obj, "listens"));
	if (!listen_array || listen_array->data().empty())
		throw std::invalid_argument("invalid value in \"listens\"");
	for (std::vector<IJSONValue*>::const_iterator it =
			 listen_array->data().begin();
		 it != listen_array->data().end(); ++it)
	{
		JSONNumber* listen_number = dynamic_cast<JSONNumber*>(*it);
		if (!listen_number)
			throw std::invalid_argument(
				"invalid value in array of \"listens\"");
		if (!is_integer(listen_number->data()) ||
			listen_number->data() < 1024 || 65535 < listen_number->data())
			throw std::runtime_error("invalid value in \"listen\"");
		if (listens_.count(listen_number->data()))
			throw std::invalid_argument("dupulicatoin of listen port");
		listens_.insert(listen_number->data());
	}
}


void ServerConf::set_error_pages_(const JSONObject& obj)
{
	JSONObject* error_pages_obj =
		dynamic_cast<JSONObject*>(expect_key(obj, "error_pages"));
	if (!error_pages_obj)
		throw std::invalid_argument("invalid value in \"error_pages\"");
	for (std::map<std::string, IJSONValue*>::const_iterator it =
			 error_pages_obj->data().begin();
		 it != error_pages_obj->data().end(); ++it)
	{
		int code;
		std::stringstream ss(it->first);
		if (!(ss >> code) || !ss.eof() || (code < 400) | (599 < code))
			throw std::invalid_argument("invalid status code");
		JSONString* path = dynamic_cast<JSONString*>(it->second);
		if (!path)
			throw std::invalid_argument("invalid value in \"error_pages\"");
		try
		{
			error_pages_.insert(std::make_pair(code, normalize_path(path->data())));
		}
		catch (const std::invalid_argument& e)
		{
			throw std::invalid_argument("invalid value in \"error_pages\"");
		}
	}
}

void ServerConf::set_locations_(const JSONObject& obj)
{
	JSONArray* locatioin_array =
		dynamic_cast<JSONArray*>(expect_key(obj, "locations"));
	if (!locatioin_array || locatioin_array->data().empty())
		throw std::invalid_argument("invalid value in \"locations\"");
	for (std::vector<IJSONValue*>::const_iterator it =
			 locatioin_array->data().begin();
		 it != locatioin_array->data().end(); ++it)
	{
		JSONObject* locatoin_obj = dynamic_cast<JSONObject*>(*it);
		if (!locatoin_obj)
			throw std::invalid_argument(
				"invalid value in array of \"locations\"");
		locations_.push_back(LocationConf(*locatoin_obj));
	}
}

