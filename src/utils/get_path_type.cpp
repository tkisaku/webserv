#include <sys/stat.h>

#include "utils.hpp"

PathType get_path_type(const std::string& path)
{
	struct stat st;
	if (stat(path.c_str(), &st) != 0) return PATH_NOT_FOUND;
	if (S_ISDIR(st.st_mode)) return PATH_DIR;
	if (S_ISREG(st.st_mode)) return PATH_FILE;
	return PATH_NOT_FOUND;	// socket, pipe, device, etc.
}
