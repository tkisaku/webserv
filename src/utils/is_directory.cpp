// #include <sys/stat.h>
// #include <errno.h>

// #include <string>

// #include "HTTPError.hpp"
// #include "Logger.hpp"

// bool is_directory(const std::string& path)
// {
// 	struct stat st;

// 	if (stat(path.c_str(), &st) == 0)
// 	{
// 		if (S_ISDIR(st.st_mode)) return (true);
// 		return (false);
// 	}
// 	Logger::error() << "stat() failed";
// 	if (errno == ENOENT) throw(HTTPError(SC_NOT_FOUND));
// 	throw(HTTPError(SC_INTERNAL_SERVER_ERROR));
// }
