#ifndef CONFIG_HPP_
# define CONFIG_HPP_

# include "JsonValue.hpp"
# include <vector>
# include <map>
# include <string>

class Listen
{
	public:
		explicit Listen(const JsonNumber&);
	private:
		int	port_number_;
};

enum StatusCode
{
	OK = 200,
	NOT_FOUND = 404,
	// and so on... ...
};

class FilePath
{
	public:
		FilePath(const JsonString& path);
	private:
		std::string	path_string_;
};

class DirPath
{
	public:
		DirPath(const JsonString& path);
	private:
		std::string	path_string;
};

class Address
{
	public:
		Address(const JsonString& url_path);
	private:
		std::string url_path;
};

class Location
{
	public:
		Location(const JsonObject& addr);
		virtual ~Location() {}
		Address	address(void) const { return (address_); }
	private:
		Address	address_;
};

class Extension
{
	public:
		Extension(const JsonString& ext);
	private:
		std::string ext_str_;
};

class NomalLocation: public Location
{
	public:
		NomalLocation(const JsonObject& obj);
	private:
		std::vector<Method>					methods_;
		DirPath								root_;
		FilePath*							index_path_;
		DirPath*							upload_store_;
		std::map<Extension, FilePath>*		cgi_;
};

class Method
{
	public:
		Method(const JsonString& string);
	private:
		enum Type
		{
			GET,
			POST,
			DELETE
		}	method_type_;
};

class RedirectLocation: public Location
{
	public:
		RedirectLocation(const JsonObject& obj);
	private:
		StatusCode	code_;
		Address		url_;
};

class Server
{
	public:
		Server(const JsonObject& obj);
	private:
		void	setListens(const JsonObject& obj);
		void	setClientMaxBodySize(const JsonObject& obj);
		void	setErrorPages(const JsonObject& obj);
		void	setLocations(const JsonObject& obj);
		std::vector<Listen>				listens_;
		std::size_t						client_max_body_size_;
		std::map<StatusCode, FilePath>	error_pages_;
		std::vector<Location>			locations_;
};

class Config
{
	public:
		Config(const JsonObject& obj);
	private:
		std::vector<Server>	servers_;
};

#endif
