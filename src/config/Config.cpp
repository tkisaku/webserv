#include "Config.hpp"
#include <cmath>
#include <set>
#include <sys/socket.h>
#include <netinet/in.h>
#include <cstring>
#include <unistd.h>
#include <sstream>
#include <sys/stat.h>

namespace
{
	IJSONValue*	find_key(const JSONObject& obj, const std::string& key)
	{
		std::map<std::string, IJSONValue*>::const_iterator it = obj.data().find(key);
		if (it == obj.data().end())
			return (NULL);
		return (it->second);
	}
	IJSONValue*	expect_key(const JSONObject& obj, const std::string& key)
	{
		IJSONValue*	value = find_key(obj, key);
		if (!value)
			throw std::invalid_argument("\"" + key + "\" not found");
		return (value);
	}

	bool is_integer(double d) 
	{
		return (std::floor(d) == d);
	}

	bool	is_listen_duplicated(const std::vector<int>& listens)
	{
		std::set<int> seen_ports;
		for (std::vector<int>::const_iterator it = listens.begin(); it != listens.end(); ++it)
		{
			if (seen_ports.find(*it) != seen_ports.end())
				return (true);
			seen_ports.insert(*it);
		}
		return (false);
	}

	bool	is_listen_duplicated_with_servers(const std::vector<ServerConf>& servers)
	{
		std::set<int> seen_ports;
		for (std::vector<ServerConf>::const_iterator server_it = servers.begin(); server_it != servers.end(); ++server_it)
		{
			for (std::vector<int>::const_iterator listen_it = server_it->listens().begin(); listen_it != server_it->listens().end(); ++listen_it)
			{
				if (seen_ports.find(*listen_it) != seen_ports.end())
					return (true);
				seen_ports.insert(*listen_it);
			}
		}
		return (false);
	}
}

Config::Config(IJSONValue* conf_json_value)
:conf_json_value_(conf_json_value)
{
	const JSONObject*	obj = dynamic_cast<const JSONObject*>(conf_json_value);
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
		servers_.push_back(*serv_obj);
	}
	if (is_listen_duplicated_with_servers(servers_))
		throw std::invalid_argument("dupulicatoin of listen port");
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
	set_listens_(obj);
	set_client_max_body_size_(obj);
	set_error_pages_(obj);
	set_locations_(obj);
	return;
}

std::ostream&	operator<<(std::ostream& os, const ServerConf& server_conf)
{
	os << "{";
	os << "client max body size:" << server_conf.client_max_body_size() << ", ";
	os << "listen:";
	for (std::vector<int>::const_iterator it = server_conf.listens().begin(); it != server_conf.listens().end(); ++it)
		os << *it << ", ";
	os << "error pages:";
	for (std::map<int, std::string>::const_iterator it = server_conf.error_pages().begin(); it != server_conf.error_pages().end(); ++it)
		os << it->first << ":" << it->second << ", ";
	os << "locations:";
	for (std::vector<LocationConf>::const_iterator it = server_conf.locations().begin(); it != server_conf.locations().end(); ++it)
		os << *it << ", ";
	os << "}";
	return (os);
}

namespace
{
	bool	is_port_available(int port)
	{
		int	fd = socket(PF_INET, SOCK_STREAM, IPPROTO_TCP);
		if (fd < 0)
			return (false);
		sockaddr_in addr;
		std::memset(&addr, 0, sizeof(addr));
		addr.sin_family = AF_INET;
		addr.sin_port = htons(static_cast<uint16_t>(port));
		addr.sin_addr.s_addr = INADDR_ANY;
		int result = bind(fd, (struct sockaddr*)&addr, sizeof(addr));
		close(fd);
		return (result == 0);
	}
	
}

void ServerConf::set_listens_(const JSONObject& obj)
{
	JSONArray* listen_array = dynamic_cast<JSONArray*>(expect_key(obj, "listens"));
	if (!listen_array || listen_array->data().empty())
		throw std::invalid_argument("invalid value in \"listens\"");
	for (std::vector<IJSONValue*>::const_iterator it = listen_array->data().begin(); it != listen_array->data().end(); ++it)
	{
		JSONNumber* listen_number = dynamic_cast<JSONNumber*>(*it);
		if (!listen_number)
			throw std::invalid_argument("invalid value in array of \"listens\"");
		if (!is_port_available(listen_number->data()))
		{
			std::stringstream ss;
			ss << "the port " << listen_number->data() << " is not available";
			throw std::invalid_argument(ss.str());
		}
		if (!is_integer(listen_number->data()) || listen_number->data() < 1024 || 65535 < listen_number->data())
			throw std::runtime_error("invalid value in \"listen\"");
		listens_.push_back(listen_number->data());
	}
	if (is_listen_duplicated(listens_))
		throw std::invalid_argument("dupulicatoin of listen port");
}

void ServerConf::set_client_max_body_size_(const JSONObject& obj)
{
	JSONNumber* max_size_number = dynamic_cast<JSONNumber*>(expect_key(obj, "client_max_body_size"));
	if (!max_size_number)
		throw std::invalid_argument("invalid value in \"client_max_body_size\"");
	double tmp_data = max_size_number->data();
	if (tmp_data < 0 || !is_integer(tmp_data) || tmp_data > MAX_CLIENT_MAX_BODY_SIZE)
		throw std::invalid_argument("invalid value in \"client_max_body_size\"");
	client_max_body_size_ = static_cast<std::size_t>(tmp_data);
}

void ServerConf::set_error_pages_(const JSONObject& obj)
{
	JSONObject* error_pages_obj = dynamic_cast<JSONObject*>(expect_key(obj, "error_pages"));
	if (!error_pages_obj)
		throw std::invalid_argument("invalid value in \"error_pages\"");
	for (std::map<std::string, IJSONValue*>::const_iterator it = error_pages_obj->data().begin(); it != error_pages_obj->data().end(); ++it)
	{
		int	code;
		std::stringstream	ss(it->first);
		if (!(ss >> code) || !ss.eof() || code < 400 | 599 < code)
			throw std::invalid_argument("invalid status code");
		JSONString*	path = dynamic_cast<JSONString*>(it->second);
		if (!path)
			throw std::invalid_argument("invalid value in \"error_pages\"");
		error_pages_.insert(std::make_pair(code, path->data()));
	}
}

void ServerConf::set_locations_(const JSONObject& obj)
{
	JSONArray* locatioin_array = dynamic_cast<JSONArray*>(expect_key(obj, "locations"));
	if (!locatioin_array || locatioin_array->data().empty())
		throw std::invalid_argument("invalid value in \"locations\"");
	for (std::vector<IJSONValue*>::const_iterator it = locatioin_array->data().begin(); it != locatioin_array->data().end(); ++it)
	{
		JSONObject* locatoin_obj = dynamic_cast<JSONObject*>(*it);
		if (!locatoin_obj)
			throw std::invalid_argument("invalid value in array of \"locations\"");
		locations_.push_back(LocationConf(*locatoin_obj));
	}
}

LocationConf::LocationConf(const JSONObject& obj)
{
	set_path_(obj);
	set_methods_(obj);
	set_root_(obj);
	set_index_(obj);
	set_upload_store_(obj);
	set_cgi_(obj);
	set_redirect_(obj);
	if (root_.empty() && !redirect_.is_set())
		throw std::invalid_argument("Either \"root\" or \"redirect\" must be configured");
}


std::ostream&	operator<<(std::ostream& os, const LocationConf& location_conf)
{
	os << "{";
	os << "path:" << location_conf.path() << ", ";
	os << "methods:";
	for (std::set<std::string>::const_iterator it = location_conf.methods().begin(); it != location_conf.methods().end(); ++it)
		os << *it << ", ";
	os << "root:" << (location_conf.root().empty() ? "null" : location_conf.root()) << ", ";
	os << "index:" << (location_conf.index().empty() ? "null" : location_conf.index()) << ", ";
	os << "upload store:" << (location_conf.upload_store().empty() ? "null" : location_conf.upload_store()) << ", ";
	for (std::map<std::string, std::string>::const_iterator it = location_conf.cgi_table().begin(); it != location_conf.cgi_table().end(); ++it)
		os << it->first << ":" << it->second << ", ";
	os << "redirect:";
	if (location_conf.redirect().is_set())
		os << location_conf.redirect();
	else
		os << "null";
	os << " }";
	return (os);
}

void	LocationConf::set_path_(const JSONObject& obj)
{
	JSONString* path_string = dynamic_cast<JSONString*>(expect_key(obj, "path"));
	if (!path_string)
		throw std::invalid_argument("invalid value in array of \"path\"");
	path_ = path_string->data();
}

void	LocationConf::set_methods_(const JSONObject& obj)
{
	JSONArray* methods_array = dynamic_cast<JSONArray*>(expect_key(obj, "methods"));
	if (!methods_array)
		throw std::invalid_argument("invalid value in array of \"methods\"");
	for (std::vector<IJSONValue*>::const_iterator it = methods_array->data().begin(); it != methods_array->data().end(); ++it)
	{
		JSONString*	method = dynamic_cast<JSONString*>(*it);
		if (!method)
			throw std::invalid_argument("invalid value in array of \"methods\"");
		if (method->data() != "GET" && method->data() != "POST" && method->data() != "DELETE")
			throw std::invalid_argument("invalid HTTP method" + method->data());
		methods_.insert(method->data());
	}
}

void	LocationConf::set_root_(const JSONObject& obj)
{
	IJSONValue*	value = find_key(obj, "root");
	JSONNull*	null_root = dynamic_cast<JSONNull*>(value);
	if (null_root)
		return;
	JSONString* root_string = dynamic_cast<JSONString*>(value);
	if (!root_string)
		throw std::invalid_argument("invalid value in array of \"root\"");
	root_ = root_string->data();
}

void	LocationConf::set_index_(const JSONObject& obj)
{
	IJSONValue*	value = find_key(obj, "index");
	JSONNull*	null_index = dynamic_cast<JSONNull*>(value);
	if (null_index)
		return;
	JSONString* index_string = dynamic_cast<JSONString*>(value);
	if (!index_string)
		throw std::invalid_argument("invalid value in array of \"index\"");
	index_ = index_string->data();
}

void	LocationConf::set_upload_store_(const JSONObject& obj)
{
	IJSONValue*	value = find_key(obj, "upload_store");
	JSONNull*	null_upload_store = dynamic_cast<JSONNull*>(value);
	if (null_upload_store)
		return;
	JSONString* upload_store_string = dynamic_cast<JSONString*>(value);
	if (!upload_store_string)
		throw std::invalid_argument("invalid value in array of \"upload_store\"");
	upload_store_ = upload_store_string->data();
}

void	LocationConf::set_cgi_(const JSONObject& obj)
{
	IJSONValue*	value = find_key(obj, "cgi");
	JSONNull*	null_cgi = dynamic_cast<JSONNull*>(value);
	if (null_cgi)
		return;
	JSONObject* cgi_obj = dynamic_cast<JSONObject*>(value);
	if (!cgi_obj)
		throw std::invalid_argument("invalid value in array of \"cgi\"");
	for (std::map<std::string, IJSONValue*>::const_iterator it = cgi_obj->data().begin(); it != cgi_obj->data().end(); ++it)
	{
		std::string	extention = it->first;
		if (extention.empty() || extention[0] != '.')
			throw std::invalid_argument("invalid value for cgi");
		JSONString	*exe_path = dynamic_cast<JSONString*>(it->second);
		if (!exe_path || exe_path->data().empty())
			throw std::invalid_argument("invalid value for cgi");
		cgi_table_.insert(std::make_pair(extention, exe_path->data()));
	}
}

void	LocationConf::set_redirect_(const JSONObject& obj)
{
	IJSONValue*	value = find_key(obj, "redirect");
	JSONNull*	null_rediretc = dynamic_cast<JSONNull*>(value);
	if (null_rediretc)
		return;
	JSONObject* redirect_obj = dynamic_cast<JSONObject*>(value);
	if (!redirect_obj)
		throw std::invalid_argument("invalid value in array of \"redirect\"");
	redirect_ = RedirectConf(*redirect_obj);
}

RedirectConf::RedirectConf(const JSONObject& obj)
{
	JSONNumber* code_number = dynamic_cast<JSONNumber*>(expect_key(obj, "code"));
	if (!code_number)
		throw std::invalid_argument("invalid value of \"code\"");
	if (!is_integer(code_number->data()) || code_number->data() < 300 || 399 < code_number->data())
		throw std::invalid_argument("invalid value of \"code\"");
	code_ = code_number->data();
	JSONString* url_string = dynamic_cast<JSONString*>(expect_key(obj, "url"));
	if (!url_string || url_string->data().empty())
		throw std::invalid_argument("invalid value of \"url\"");
	url_ = url_string->data();
}

std::ostream&	operator<<(std::ostream& os, const RedirectConf& redirect_conf)
{
	os << "{";
	os << "code:" << redirect_conf.code_ << ", ";
	os << "url:" << redirect_conf.url_ << " ";
	os << "}";
	return (os);
}
