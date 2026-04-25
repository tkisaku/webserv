#ifndef REQUESTHANDLER_HPP
# define REQUESTHANDLER_HPP

#include "HttpRequest.hpp"
#include "HttpResponse.hpp"

class RequestHandler
{
	private:
		HttpRequest const _req;
		Location _location;
		FilePath _filepath;

		Status	_status;
		bool	_isCgi

		~RequestHandler( void );
	public:
		RequestHandler( HttpRequest const& req );
		~RequestHandler();
		HttpResponse BuildResponse();
};

class PathResolver
{
	private:
		/* data */
	public:
		PathResolver(/* args */);
		~PathResolver();
};

class CgiHandler
{
	private:
		/* data */
	public:
		CgiHandler(/* args */);
		~CgiHandler();
};

class FileHandler
{
	private:
		/* data */
	public:
		FileHandler(/* args */);
		~FileHandler();
};

class UploadHandler
{
	private:
		/* data */
	public:
		UploadHandler(/* args */);
		~UploadHandler();
};

class DeleteHandler
{
	private:
		/* data */
	public:
		DeleteHandler(/* args */);
		~DeleteHandler();
};

#endif