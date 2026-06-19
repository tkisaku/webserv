#ifndef CONFIG_HPP
#define CONFIG_HPP

#include <map>
#include <set>
#include <string>
#include <vector>

#include "HTTPStatusCode.hpp"
#include "JSONValue.hpp"

// 200 MiB
#define MAX_CLIENT_MAX_BODY_SIZE (200UL << 20)

class RedirectConf
{
public:
	RedirectConf(void) : code_(), url_() {}
	RedirectConf(const JSONObject& obj);
	bool           is_set(void) const { return (300 <= code_ && code_ <= 399); }
	HTTPStatusCode code(void) const { return (code_); }
	std::string    url(void) const { return (url_); }
	private:
	HTTPStatusCode code_;
	std::string    url_;
};

class LocationConf
{
public:
	LocationConf() : path_("/"), client_max_body_size_(MAX_CLIENT_MAX_BODY_SIZE) {}
	LocationConf(const JSONObject& obj);
	const std::string&                        path(void) const { return (path_); }
	const std::set<std::string>&              methods(void) const { return (methods_); }
	const std::string&                        root(void) const { return (root_); }
	const std::string&                        index(void) const { return (index_); }
	std::size_t                               client_max_body_size(void) const { return (client_max_body_size_); }
	const std::string&                        upload_store(void) const { return (upload_store_); }
	const std::map<std::string, std::string>& cgi_table(void) const { return (cgi_table_); }
	const RedirectConf&                       redirect(void) const { return (redirect_); }

private:
	void                               set_path_(const JSONObject& obj);
	void                               set_methods_(const JSONObject& obj);
	void                               set_root_(const JSONObject& obj);
	void                               set_index_(const JSONObject& obj);
	void                               set_client_max_body_size_(const JSONObject& obj);
	void                               set_upload_store_(const JSONObject& obj);
	void                               set_cgi_(const JSONObject& obj);
	void                               set_redirect_(const JSONObject& obj);
	std::string                        path_;
	std::set<std::string>              methods_;
	std::string                        root_;   // nullable
	std::string                        index_;  // nullable
	std::size_t                        client_max_body_size_;
	std::string                        upload_store_;  // nullable
	std::map<std::string, std::string> cgi_table_;     // nullable
	RedirectConf                       redirect_;      // nullable
};

class ServerConf
{
public:
	ServerConf() { locations_.push_back(LocationConf()); }
	ServerConf(const JSONObject& obj);
	const std::string&                server_name(void) const { return (server_name_); }
	const std::set<std::string>&      listens(void) const { return (listens_); }
	const std::map<int, std::string>& error_pages(void) const { return (error_pages_); }
	const std::vector<LocationConf>&  locations(void) const { return (locations_); }

private:
	void                       set_server_name_(const JSONObject& obj);
	void                       set_listens_(const JSONObject& obj);
	void                       set_error_pages_(const JSONObject& obj);
	void                       set_locations_(const JSONObject& obj);
	std::string                server_name_;
	std::set<std::string>      listens_;
	std::map<int, std::string> error_pages_;
	std::vector<LocationConf>  locations_;
};

class Config
{
public:
	Config(const IJSONValue* obj);
	~Config() { delete conf_json_value_; }
	const std::map<std::string, ServerConf>& servers(void) const { return (servers_); }

private:
	Config(const Config&);
	Config&                           operator=(const Config&);
	std::map<std::string, ServerConf> servers_;
	const IJSONValue*                 conf_json_value_;
};

// utils for Config

IJSONValue* find_key(const JSONObject& obj, const std::string& key);
IJSONValue* expect_key(const JSONObject& obj, const std::string& key);
bool        is_integer(double d);

// for debug
std::ostream& operator<<(std::ostream& os, const Config& conf);
std::ostream& operator<<(std::ostream& os, const ServerConf& server_conf);
std::ostream& operator<<(std::ostream& os, const LocationConf& location_conf);
std::ostream& operator<<(std::ostream& os, const RedirectConf& redirect_conf);

#endif
