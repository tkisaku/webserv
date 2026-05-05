#ifndef CONFIG_HPP_
#define CONFIG_HPP_

#include <map>
#include <string>
#include <vector>
#include <set>
#include "JSONValue.hpp"

# define MAX_CLIENT_MAX_BODY_SIZE (10UL << 20)

struct RedirectConf
{
	RedirectConf(void):code_(0), url_() {}
	RedirectConf(const JSONObject& obj);
	int	code_;
	std::string	url_;
	bool	is_set(void) { return (code_ == 0); }
};

class LocationConf
{
	public:
		LocationConf(const JSONObject& obj);
	private:
		void	set_path(const JSONObject& obj);
		void	set_methods(const JSONObject& obj);
		void	set_root(const JSONObject& obj);
		void	set_index(const JSONObject& obj);
		void	set_upload_store(const JSONObject& obj);
		void	set_cgi(const JSONObject& obj);
		void	set_redirect(const JSONObject& obj);
		std::string				path_;
		std::set<std::string>	methods_;
		std::string				root_;
		std::string				index_;
		std::string				upload_store_;
		std::map<std::string, std::string>	cgi_table_;
		RedirectConf			redirect_;
};

class ServerConf
{
	public:
		ServerConf(const JSONObject& obj);
		const std::vector<int>&	listens(void) const { return (listens_); }
		std::size_t	client_max_body_size(void) const { return (client_max_body_size_); }
		const std::map<int, std::string>&	error_pages(void) const { return (error_pages_); }
	private:
		void	set_listens(const JSONObject& obj);
		void	set_client_max_body_size(const JSONObject& obj);
		void	set_error_pages(const JSONObject& obj);
		void	set_locations(const JSONObject& obj);
		std::vector<int>			listens_;
		std::size_t					client_max_body_size_;
		std::map<int, std::string>	error_pages_;
		std::vector<LocationConf>	locations_;
};

class Config
{
	public:
		Config(IJSONValue* conf_json_value);
		~Config() { delete conf_json_value_;}
		const std::vector<ServerConf>&	servers(void) const { return (servers_); }
	private:
		std::vector<ServerConf>	servers_; // is std::vector<Server> servers_;
		IJSONValue* conf_json_value_;
};

// for debug
std::ostream&	operator<<(std::ostream& os, const Config& conf);
std::ostream&	operator<<(std::ostream& os, const ServerConf& server_conf);


#endif
