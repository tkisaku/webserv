#include <string>

#include "Config.hpp"
#include "HTTPResponseBuilder.hpp"

bool HTTPResponseBuilder::detect_cgi_(std::string const& file_path)
{
	std::map<std::string, std::string> cgi_table = location_->cgi_table();
	if (cgi_table.empty()) return false;

	std::string extention;
	std::size_t dot_pos   = file_path.rfind('.');
	std::size_t slash_pos = file_path.rfind('/');

	if (dot_pos != std::string::npos && (slash_pos == std::string::npos || dot_pos > slash_pos))
		extention = file_path.substr(dot_pos);
	else
		return false;

	StrMap::iterator it = cgi_table.find(extention);
	if (it == cgi_table.end()) return false;
	cgi_path_ = file_path;
	interp_   = it->second;
	return true;
}
