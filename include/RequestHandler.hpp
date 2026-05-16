#ifndef REQUESTHANDLER_HPP
#define REQUESTHANDLER_HPP

#include "HTTPRequest.hpp"
#include "HTTPResponse.hpp"

class RequestHandler
{
	private:
	HTTPRequest const _req;
	Location _location;
	FilePath _filepath;

	Status _status;
	bool _isCgi

		~RequestHandler(void);

	public:
	RequestHandler(HTTPRequest const& req);
	~RequestHandler();
	HTTPResponse BuildResponse();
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