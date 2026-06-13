#include <sstream>

#include "Config.hpp"
#include "utils.hpp"
#include "Logger.hpp"

ServerConf::ServerConf(const JSONObject& obj)
{
	set_server_name(obj);
	set_listens_(obj);
	set_error_pages_(obj);
	set_locations_(obj);
	return;
}

std::ostream& operator<<(std::ostream& os, const ServerConf& server_conf)
{
	os << "{";
	os << "listen:";
	for (std::set<std::string>::const_iterator it = server_conf.listens().begin();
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

void	ServerConf::set_server_name(const JSONObject& obj)
{
	JSONString* server_name_string = dynamic_cast<JSONString*>(expect_key(obj, "server_name"));
	if (!server_name_string || server_name_string->data().empty())
		throw std::invalid_argument("invalid value in \"server_name\"");
	server_name_ = server_name_string->data();
}

namespace
{
	bool	is_valid_socket_address(const std::string& target)
	{
		try
		{
			std::string::const_iterator cur = target.begin();
			std::string::const_iterator end = target.end();
			consume_socket_address(cur, end);
			return (true);
		}
		catch (const std::exception& e)
		{
			Logger::debug() << e.what();
		}
		return (false); 
	}
}

void ServerConf::set_listens_(const JSONObject& obj)
{
	JSONArray* listen_array = dynamic_cast<JSONArray*>(expect_key(obj, "listens"));
	if (!listen_array || listen_array->data().empty())
		throw std::invalid_argument("invalid value in \"listens\"");
	for (std::vector<IJSONValue*>::const_iterator it = listen_array->data().begin(); it != listen_array->data().end(); ++it)
	{
		JSONString* listen_string = dynamic_cast<JSONString*>(*it);
		if (!listen_string)
			throw std::invalid_argument("invalid value in array of \"listens\"");
		if (!is_valid_socket_address(listen_string->data()))
			throw std::invalid_argument("invalid value in array of \"listens\": invalid format of socket address");;
		listens_.insert(listen_string->data());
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

