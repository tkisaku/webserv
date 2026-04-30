#ifndef CONFIG_HPP_
#define CONFIG_HPP_

#include <map>
#include <string>
#include <vector>

#include "JSONValue.hpp"

//class Listen
//{
//	public:
//	explicit Listen(const JSONNumber&);

//	private:
//	int port_number_;
//};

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

//class Server
//{
//	public:
//	Server(const JSONObject& obj);

//	private:
//	void setListens(const JSONObject& obj);
//	void setClientMaxBodySize(const JSONObject& obj);
//	void setErrorPages(const JSONObject& obj);
//	void setLocations(const JSONObject& obj);
//	std::vector<Listen> listens_;
//	std::size_t client_max_body_size_;
//	std::map<StatusCode, FilePath> error_pages_;
//	std::vector<Location> locations_;
//};

class Config
{
	public:
		Config(const IJSONValue* obj);
		const std::vector<JSONObject*>&	servers(void) const { return (servers_); }
	private:
		std::vector<JSONObject*> servers_; // is std::vector<Server> servers_;
};

// for debug
std::ostream&	operator<<(std::ostream& os, const Config& conf);


#endif
