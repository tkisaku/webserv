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
	IJSONValue*	expect_key(const JSONObject& obj, const std::string& key)
	{
		std::map<std::string, IJSONValue*>::const_iterator it = obj.data().find(key);
		if (it == obj.data().end())
			throw std::invalid_argument("\"" + key + "\" not found");
		return (it->second);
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
	setListens(obj);
	set_client_max_body_size(obj);
	setErrorPages(obj);
	//setLocations(obj);
	return;
}

std::ostream&	operator<<(std::ostream& os, const ServerConf& server_conf)
{
	os << "{";
	os << "client max body size:" << server_conf.client_max_body_size() << ", ";
	os << "listen:";
	for (std::vector<ListenPort>::const_iterator it = server_conf.listens().begin(); it != server_conf.listens().end(); ++it)
		os << it->port_number() << ", ";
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

void ServerConf::setListens(const JSONObject& obj)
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
		listens_.push_back(ListenPort(*listen_number));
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

FilePath::FilePath(const std::string& path_string)
{
	struct stat st;
	if (stat(path_string.c_str(), &st) != 0)
		throw std::runtime_error("Path does not exist: " + path_string);
	if (access(path_string.c_str(), R_OK) != 0)
		throw std::runtime_error("Permission denied: " + path_string);
	if (S_ISDIR(st.st_mode))
	{
		if (access(path_string.c_str(), R_OK) != 0) {
			throw std::runtime_error("Directory not searchable: " + path_string);
		}
	}
	path_string_ = path_string;
}

void	StatusCode::match_value(int value)
{
	switch (value)
	{
		case OK: value_ = static_cast<Value>(value);
			return ;
		case MovedPermanently: value_ = static_cast<Value>(value);
			return ;
		case NotFound: value_ = static_cast<Value>(value);
			return ;
		case InternalServerError: value_ = static_cast<Value>(value);
			return ;
		default:
			throw std::invalid_argument("the status code is not surported");
	}
}

StatusCode::StatusCode(int value)
{
	match_value(value);
}

StatusCode::StatusCode(const std::string& value_string)
{
	int	value;
	std::stringstream	ss(value_string);
	if (!(ss >> value) || !ss.eof())
		throw std::invalid_argument("invalid status code value");
	match_value(value);
}

void ServerConf::setErrorPages(const JSONObject& obj)
{
	JSONObject* error_pages_obj = dynamic_cast<JSONObject*>(expect_key(obj, "error_pages"));
	if (!error_pages_obj)
		throw std::invalid_argument("invalid value in \"error_pages\"");
	for (std::map<std::string, IJSONValue*>::const_iterator it = error_pages_obj->data().begin(); it != error_pages_obj->data().end(); ++it)
	{
		StatusCode	key_code(it->first);
		JSONString*	path = dynamic_cast<JSONString*>(it->second);
		if (!path)
			throw std::invalid_argument("invalid value in \"error_pages\"");
		if (key_code.value() < 400)
			throw std::invalid_argument("invalid status code in \"error_pages\"");
		error_pages_.insert(std::make_pair(key_code, FilePath("." + path->data())));
	}
}

//void Server::setLocations(const JSONObject& obj) {}

ListenPort::ListenPort(const JSONNumber& number)
{
	// well known ports cant be used.
	if (!is_integer(number.data()) || number.data() < 1024 || 65535 < number.data())
		throw std::runtime_error("invalid value in \"listen\"");
	port_number_ = number.data();
}
