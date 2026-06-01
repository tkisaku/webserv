#include <string>

#include "Config.hpp"

//Mock
bool is_cgi_file(std::string const& file_path, LocationConf const& location)
{
	static_cast<void>(location);
	static_cast<void>(file_path);
	return false;
}
