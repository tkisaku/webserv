#ifndef HTTP_HPP_
#define HTTP_HPP_
#include <string>

struct HttpRequest
{
	enum Step
	{
		P_METHOD,
		COMPLETE,
	} step;
	std::string method_;
};

struct HttpResponse
{
	enum Step
	{
		REQUESTING_CGI,
		WRITING_CGI,
		READING_CGI,
		COMPLETE
	} step;
	HttpRequest req_;
	//あんまりこの構造体に持たせるの気に入ってない
	//<--ここから-->
	std::string file_path_;
	std::string interp_;
	//<--ここまで-->
	std::string to_str();
};

#endif
