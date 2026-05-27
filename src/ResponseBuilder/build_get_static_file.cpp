#include "ResponseBuilder.hpp"
#include "Logger.hpp"
#include "HTTPError.hpp"

#include <sys/stat.h>

template<typename T>
std::string num_to_str(T);

namespace
{
	std::size_t	get_file_size(const std::string& file_path)
	{
		std::size_t	file_size;
		struct stat st;
		if (stat(file_path.c_str(), &st) == 0)
			return (st.st_size);
		else
		{
			Logger::error() << "stat() failed";
			throw HTTPError(SC_INTERNAL_SERVER_ERROR);
		}
	}

	std::string	detect_content_type(const std::string& file_path)
	{
		struct MIMEType
		{
			std::string extention; std::string type_name;
		};
		static const std::vector<MIMEType>	mime_table = {
			{ "html", "text/html" },
			//{ "htm", "text/html" },
			{ "css", "text/css"},
			{ "js", "application/javascript"}
			//{ "json", "application/json"},
			//{ "png", "image/png"},
			//{ "jpg", "image/jpeg"},
			//{ "jpeg", "image/jpeg"},
			//{ "gif", "image/gif"},
			//{ "txt", "text/plain"},
			//{ "csv", "text/csv"},
			//{ "pdf", "application/pdf"},
			//{ "doc", "application/msword"},
			//{ "xml", "text/xml" },
			//{ "mp4", "application/mp4" },
		};
		std::size_t	dot_pos = file_path.rfind('.');
		if (dot_pos == std::string::npos || dot_pos == file_path.length() - 1)
			return ("");
		std::string::size_type slash_pos = file_path.rfind('/');
		if (slash_pos != std::string::npos && dot_pos < slash_pos)
			return ("");
		std::string	extention = file_path.substr(dot_pos + 1);
		for (std::vector<MIMEType>::const_iterator it = mime_table.begin(); it != mime_table.end(); ++it)
			if (it->extention == extention)
				return (it->type_name);
		return ("");
	}
}

void	build_get_static_file(HTTPResponse& res, const std::string& file_path)
{
	/* header
		Connection: close
		Content-Length
		Content-Type
	*/
	res.headers.push_back("Connection: close");
	res.status_code = SC_OK;
	res.headers.push_back("Content-Length: " + num_to_str<std::size_t>(get_file_size(file_path)));
	res.headers.push_back("Content-Type: " + detect_content_type(file_path));
	res.body = file_path; // HTTPResponse::bodyはstd::stringファイル名ならこれでOK
}
