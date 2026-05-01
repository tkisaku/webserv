#ifndef CONFIG_HPP_
#define CONFIG_HPP_

#include <map>
#include <string>
#include <vector>

#include "JSONValue.hpp"

//enum StatusCode
//{
//	OK = 200,
//	NOT_FOUND = 404,
//	// and so on... ...
//};

//class FilePath
//{
//	public:
//	FilePath(const JSONString& path);

//	private:
//	std::string path_string_;
//};

//class DirPath
//{
//	public:
//	DirPath(const JSONString& path);

//	private:
//	std::string path_string;
//};

//class Address
//{
//	public:
//	Address(const JSONString& url_path);

//	private:
//	std::string url_path;
//};

//class Location
//{
//	public:
//	Location(const JSONObject& addr);
//	virtual ~Location() {}
//	Address address(void) const { return (address_); }

//	private:
//	Address address_;
//};

//class Extension
//{
//	public:
//	Extension(const JSONString& ext);

//	private:
//	std::string ext_str_;
//};

//class NomalLocation : public Location
//{
//	public:
//	NomalLocation(const JSONObject& obj);

//	private:
//	std::vector<Method> methods_;
//	DirPath root_;
//	FilePath* index_path_;
//	DirPath* upload_store_;
//	std::map<Extension, FilePath>* cgi_;
//};

//class Method
//{
//	public:
//	Method(const JSONString& string);

//	private:
//	enum Type
//	{
//		GET,
//		POST,
//		DELETE
//	}	method_type_;
//};

//class RedirectLocation : public Location
//{
//	public:
//	RedirectLocation(const JSONObject& obj);

//	private:
//	StatusCode code_;
//	Address url_;
//};


class ListenPort
{
	public:
		explicit ListenPort(const JSONNumber& number);
		int	port_number(void) const { return (port_number_); }
	private:
		int	port_number_;
};

# define MAX_CLIENT_MAX_BODY_SIZE (10UL << 20)

class ServerConf
{
	public:
		ServerConf(const JSONObject& obj);
		const std::vector<ListenPort>&	listens(void) const { return (listens_); }
		std::size_t	client_max_body_size(void) const { return (client_max_body_size_); }
	private:
		void setListens(const JSONObject& obj);
		void set_client_max_body_size(const JSONObject& obj);
		//void setErrorPages(const JSONObject& obj);
		//void setLocations(const JSONObject& obj);
		std::vector<ListenPort>	listens_;
		std::size_t				client_max_body_size_;
		//std::map<StatusCode, FilePath> error_pages_;
		//std::vector<Location> locations_;
};

class Config
{
	public:
		Config(const IJSONValue* obj);
		const std::vector<ServerConf>&	servers(void) const { return (servers_); }
	private:
		std::vector<ServerConf>	servers_; // is std::vector<Server> servers_;
};

// for debug
std::ostream&	operator<<(std::ostream& os, const Config& conf);
std::ostream&	operator<<(std::ostream& os, const ServerConf& server_conf);


#endif
