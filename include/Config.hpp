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
	bool	is_set(void) const { return (code_ != 0); }
};

class LocationConf
{
	public:
		LocationConf(const JSONObject& obj);
		const std::string&	path(void) const { return (path_); }
		const std::set<std::string>&	methods(void) const { return (methods_); }
		const std::string&	root(void) const { return (root_); }
		const std::string&	index(void) const { return (index_); }
		const std::string&	upload_store(void) const { return (upload_store_); }
		const std::map<std::string, std::string>&	cgi_table(void) const { return (cgi_table_); }
		const RedirectConf&	redirect(void) const { return (redirect_); }
	private:
		void	set_path_(const JSONObject& obj);
		void	set_methods_(const JSONObject& obj);
		void	set_root_(const JSONObject& obj);
		void	set_index_(const JSONObject& obj);
		void	set_upload_store_(const JSONObject& obj);
		void	set_cgi_(const JSONObject& obj);
		void	set_redirect_(const JSONObject& obj);
		std::string				path_;
		std::set<std::string>	methods_;
		std::string				root_; // nullable
		std::string				index_; // nullable
		std::string				upload_store_; // nullable
		std::map<std::string, std::string>	cgi_table_; // nullable
		RedirectConf			redirect_; // nullable
};

class ServerConf
{
	public:
		ServerConf(const JSONObject& obj);
		const std::set<int>&				listens(void) const { return (listens_); }
		std::size_t							client_max_body_size(void) const { return (client_max_body_size_); }
		const std::map<int, std::string>&	error_pages(void) const { return (error_pages_); }
		const std::vector<LocationConf>&	locations(void) const { return (locations_); }
	private:
		void	set_listens_(const JSONObject& obj);
		void	set_client_max_body_size_(const JSONObject& obj);
		void	set_error_pages_(const JSONObject& obj);
		void	set_locations_(const JSONObject& obj);
		std::set<int>				listens_;
		std::size_t					client_max_body_size_;
		std::map<int, std::string>	error_pages_;
		std::vector<LocationConf>	locations_;
};

class Config
{
	public:
<<<<<<< feat/cgi-Server
		Config(const IJSONValue* obj);
		const std::map<int, ServerConf>&	servers(void) const { return (servers_); }
	private:
		std::map<int, ServerConf>	servers_;
=======
		Config(IJSONValue* conf_json_value);
		~Config() { delete conf_json_value_;}
		const std::vector<ServerConf>&	servers(void) const { return (servers_); }
	private:
		std::vector<ServerConf>	servers_; // is std::vector<Server> servers_;
		IJSONValue* conf_json_value_;
>>>>>>> feat/Server
};

// for debug
std::ostream&	operator<<(std::ostream& os, const Config& conf);
std::ostream&	operator<<(std::ostream& os, const ServerConf& server_conf);
std::ostream&	operator<<(std::ostream& os, const LocationConf& location_conf);
std::ostream&	operator<<(std::ostream& os, const RedirectConf& redirect_conf);

#endif
