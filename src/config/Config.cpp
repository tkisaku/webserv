#include "Config.hpp"
#include <cmath>

namespace
{
	IJSONValue*	expect_key(const JSONObject& obj, const std::string& key)
	{
		std::map<std::string, IJSONValue*>::const_iterator it = obj.data().find(key);
		if (it == obj.data().end())
			throw std::invalid_argument("\"" + key + "\" not found");
		return (it->second);
	}

	bool is_integer(double d) 
	{
		return std::floor(d) == d;
	}
}

Config::Config(const IJSONValue* conf_json_value)
{
	const JSONObject*	obj = dynamic_cast<const JSONObject*>(conf_json_value);
	if (!obj)
		throw std::invalid_argument("invalid config");
	JSONArray* server_obj_array = dynamic_cast<JSONArray*>(expect_key(*obj, "servers"));
	if (!server_obj_array)
		throw std::runtime_error("incvalid value in \"servers\"");
	for (std::vector<IJSONValue*>::const_iterator it = server_obj_array->data().begin(); it != server_obj_array->data().end(); ++it)
	{
		JSONObject* serv_obj = dynamic_cast<JSONObject*>(*it);
		if (!serv_obj)
			throw("invalid value in array of \"servers\"");
		servers_.push_back(*serv_obj);
	}
}

std::ostream&	operator<<(std::ostream& os, const Config& conf)
{
	os << "[";
	for (std::vector<ServerConf>::const_iterator it = conf.servers().begin(); it != conf.servers().end(); ++it)
	{
		if (it != conf.servers().begin())
			os << ", ";
		os << *it;
	}
	os << "]";
	return (os);
}

ServerConf::ServerConf(const JSONObject& obj)
{
	//setListens(obj);
	set_client_max_body_size(obj);
	//setErrorPages(obj);
	//setLocations(obj);
	return;
}

std::ostream&	operator<<(std::ostream& os, const ServerConf& server_conf)
{
	os << "{";
	os << "client max body size:" << server_conf.client_max_body_size() << ", ";
	os << "}";
	return (os);
}

//void Server::setListens(const JSONObject& obj)
//{
//	std::map<JSONString*, IJSONValue*>::const_iterator it =
//		obj.data()->find("listens");
//	if (it == obj.data()->end())
//		throw std::runtime_error("\"listens\" not found");
//	JSONArray* listen_array = dynamic_cast<JSONArray*>(it->second);
//	if (!listen_array)
//		throw std::runtime_error("incvalid value in \"listens\"");
//	for (std::vector<IJSONValue*>::const_iterator it =
//			 listen_array->data()->begin();
//		 it != listen_array->data().end(); ++it)
//	{
//		if (!(JSONNumber* listen_number = dynamic_cast<JSONNumber*>(*it)))
//			throw("invalid value in array of \"listens\"");
//		try
//		{
//			listens_.push_back(Server(*listen_number));
//		}
//		catch
//		{
//			throw;
//		}
//	}
//}

void ServerConf::set_client_max_body_size(const JSONObject& obj)
{
	JSONNumber* max_size_number = dynamic_cast<JSONNumber*>(expect_key(obj, "client_max_body_size"));
	if (!max_size_number)
		throw std::runtime_error("invalid value in \"client_max_body_size\"");
	double tmp_data = max_size_number->data();
	// validation of value
	if (tmp_data < 0 || !is_integer(tmp_data) || tmp_data > MAX_CLIENT_MAX_BODY_SIZE)
		throw std::runtime_error("invalid value in \"client_max_body_size\"");
	client_max_body_size_ = static_cast<std::size_t>(tmp_data);
}

//void Server::setErrorPages(const JSONObject& obj) {}

//void Server::setLocations(const JSONObject& obj) {}
