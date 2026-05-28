
#ifndef HTTP_REQUEST_HPP
#define HTTP_REQUEST_HPP
#include <map>
#include <ostream>
#include <string>
#include <vector>

#include "HTTPStatusCode.hpp"
#include "strMap.hpp"

class TempFile
{
	public:
	~TempFile();

	void generate_file();
	const std::string& file_path() const;

	private:
	std::string file_path_;
};

struct HTTPRequest
{
	std::string method;
	std::string path;
	std::string queryStr;
	std::string httpVersion;

	StrMap headers;	 // name is going to be stored as lower case
	std::vector<std::string> setCookieHeaders;

	TempFile body;
};

#endif
