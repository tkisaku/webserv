#include "Config.hpp"

namespace {
	bool are_location_paths_unique(const std::vector<LocationConf>&	locations){
    std::set<std::string> seen_paths;

		for(std::vector<LocationConf>::const_iterator it = locations.begin(); it != locations.end(); it++)
			if (!seen_paths.insert(it->path()).second)
			return false;
		return true;
	}
}

Config::Config(const IJSONValue* conf_json_value)
:conf_json_value_(conf_json_value)
{
	try
	{
		const JSONObject*	obj = dynamic_cast<const JSONObject*>(conf_json_value_);
		if (!obj)
			throw std::invalid_argument("invalid config");
		JSONArray* server_obj_array = dynamic_cast<JSONArray*>(expect_key(*obj, "servers"));
		if (!server_obj_array)
			throw std::invalid_argument("incvalid value in \"servers\"");
		for (std::vector<IJSONValue*>::const_iterator it = server_obj_array->data().begin(); it != server_obj_array->data().end(); ++it)
		{
			JSONObject* serv_obj = dynamic_cast<JSONObject*>(*it);
			if (!serv_obj)
				throw std::invalid_argument("invalid value in array of \"servers\"");
			ServerConf	serv_conf(*serv_obj);
			for (std::set<std::string>::const_iterator it = serv_conf.listens().begin(); it != serv_conf.listens().end(); ++it)
			{
				if (servers_.find(*it) != servers_.end())
					throw std::invalid_argument("dupulicatoin of listen port with other servers");
				servers_.insert(std::make_pair(*it, serv_conf));
			}
			if (servers_.find(serv_conf.server_name()) != servers_.end())
				throw std::invalid_argument("dupulicatoin of \"server_name\" with other servers");
			if(!are_location_paths_unique(serv_conf.locations()))
					throw std::invalid_argument("dupulicatoin of location.path within a server");
		}
	}
	catch (...)
	{
		delete conf_json_value_;
		throw ;
	}
}

std::ostream&	operator<<(std::ostream& os, const Config& conf)
{
	os << "[";
	for (std::map<std::string, ServerConf>::const_iterator it = conf.servers().begin(); it != conf.servers().end(); ++it)
	{
		if (it != conf.servers().begin())
			os << ", ";
		os << it->second;
	}
	os << "]";
	return (os);
}

