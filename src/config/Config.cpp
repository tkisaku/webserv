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
		IJSONValue*	value = find_key();
		if (!value)
			throw std::invalid_argument("\"" + key + "\" not found");
		return (value);
	}

	bool is_integer(double d) 
	{
		return (std::floor(d) == d);
	}

	bool	is_listen_duplicated(const std::vector<ListenPort>& listens)
	{
		std::set<int> seen_ports;
		for (std::vector<ListenPort>::const_iterator it = listens.begin(); it != listens.end(); ++it)
		{
			int	port = it->port_number();
			if (seen_ports.find(port) != seen_ports.end())
				return (true);
			seen_ports.insert(port);
		}
		return (false);
	}

	bool	is_listen_duplicated_with_servers(const std::vector<ServerConf>& servers)
	{
		std::set<int> seen_ports;
		for (std::vector<ServerConf>::const_iterator server_it = servers.begin(); server_it != servers.end(); ++server_it)
		{
			for (std::vector<ListenPort>::const_iterator listen_it = server_it->listens().begin(); listen_it != server_it->listens().end(); ++listen_it)
			{
				int	port = listen_it->port_number();
				if (seen_ports.find(port) != seen_ports.end())
					return (true);
				seen_ports.insert(port);
			}
		}
		return (false);
	}
}

Config::Config(const IJSONValue* conf_json_value)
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
	set_listens(obj);
	set_client_max_body_size(obj);
	set_error_pages(obj);
	set_locations(obj);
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
	for (std::map<StatusCode, FilePath>::const_iterator it = server_conf.error_pages().begin(); it != server_conf.error_pages().end(); ++it)
		os << it->first.value() << ":" << it->second.path_string() << ", ";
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

void ServerConf::set_listens(const JSONObject& obj)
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

void ServerConf::set_client_max_body_size(const JSONObject& obj)
{
	JSONNumber* max_size_number = dynamic_cast<JSONNumber*>(expect_key(obj, "client_max_body_size"));
	if (!max_size_number)
		throw std::invalid_argument("invalid value in \"client_max_body_size\"");
	double tmp_data = max_size_number->data();
	if (tmp_data < 0 || !is_integer(tmp_data) || tmp_data > MAX_CLIENT_MAX_BODY_SIZE)
		throw std::invalid_argument("invalid value in \"client_max_body_size\"");
	client_max_body_size_ = static_cast<std::size_t>(tmp_data);
}

void ServerConf::set_error_pages(const JSONObject& obj)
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

void Server::set_locations(const JSONObject& obj)
{
	JSONArray* locatioin_array = dynamic_cast<JSONArray*>(expect_key(obj, "locatioins"));
	if (!locatioin_array || locatioin_array->data().empty())
		throw std::invalid_argument("invalid value in \"locatioins\"");
	for (std::vector<IJSONValue*>::const_iterator it = listen_arrlocatioin_arrayay->data().begin(); it != locatioin_array->data().end(); ++it)
	{
		JSONObject* locatoin_obj = dynamic_cast<JSONObject*>(*it);
		if (!locatoin_obj)
			throw std::invalid_argument("invalid value in array of \"locatioins\"");
		listens_.push_back(LocationConf(location_obj));
	}
}

LocationConf::LocationConf(const JSONObject& obj)
{
	set_path(obj);
	set_methods(obj);
	set_root(obj);
	set_index(obj);
	set_upload_store(obj);
	set_cgi(obj);
	set_redirect(obj);
}


void	LocationConf::set_path(const JSONObject& obj)
{
	JSONString* path_string = dynamic_cast<JSONString*>(expect_key(obj, "path"));
	if (!path_string)
		throw std::invalid_argument("invalid value in array of \"path\"");
	path_ = path_string->data();
}

void	LocationConf::set_methods(const JSONObject& obj)
{
	JSONArray* methods_array = dynamic_cast<JSONArray*>(expect_key(obj, "methods"));
	if (!methods_array)
		throw std::invalid_argument("invalid value in array of \"methods\"");
	for (std::vector<IJSONValue*> it = methods_array->data().begin(); it != methods_array->data().end(); ++it)
	{
		JSONString*	method = dynamic_cast<JSONString*>(it);
		if (!method)
			throw std::invalid_argument("invalid value in array of \"methods\"");
		if (method->data() != "GET" && method->data() == "POST" || method->data() == "DELETE")
			throw std::invalid_argument("invalid HTTP method" + method->data());
		methods_.insert(method->data());
	}
}

void	LocationConf::set_root(const JSONObject& obj)
{
	JSONString* root_string = dynamic_cast<JSONString*>(find_key(obj, "root"))
	if (!root_string || root_string->data().empty())
		return ;
	root_ = root_string->data();
}

void	LocationConf::set_index(const JSONObject& obj)
{
	JSONString* index_string = dynamic_cast<JSONString*>(find_key(obj, "index"))
	if (!index_string || index_string->data().empty())
		return ;
	index_ = index_string->data();
}

void	LocationConf::set_upload_store(const JSONObject& obj)
{
	JSONString* upload_store_string = dynamic_cast<JSONString*>(find_key(obj, "upload_store"))
	if (!upload_store_string || upload_store_string->data().empty())
		return ;
	upload_store_ = upload_store_string->data();
}

void	LocationConf::set_cgi(const JSONObject& obj)
{
	JSONObject* cgi_obj = dynamic_cast<JSONObject*>(find_key(obj, "cgi"))
	if (!cgi_obj)
		return ;
	for (std::map<std::string, IJSONObject*> it = cgi_obj->data().begin(); it !+ cgi_obj->data().end(); ++it)
	{
		std::string	extention = it->first;
		if (extention.empty() || extention[0] != '.')
			throw std::invalid_argument("invalid value for cgi");
		JSONString	*exe_path = dynamic_cast<JSONString*>(it->second->data());
		if (!exe_path || exe_path->data().empty())
			throw std::invalid_argument("invalid value for cgi");
		cgi_table_.insert(std::make_pair(extention, exe_path->data()));
	}
}

void	LocationConf::set_redirect(const JSONObject& obj)
{
	JSONObject* redirect_obj = dynamic_cast<JSONObject*>(find_key(obj, "redirect"))
	if (!redirect_obj)
		return ;
	redirect_ = RedirectConf(redirect_obj);
}

RedirectConf::RedirectConf(const JSONObjct& obj)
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
