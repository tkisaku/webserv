#include "utils.hpp"
#include "Config.hpp"
#include "Logger.hpp"

std::string detect_root_path(std::string const& path, LocationConf const& location)
{
	std::string	root_path = join_path(location.root(), path);
	Logger::debug() << "root path: " << root_path;
	return root_path;
}

std::string detect_upload_path(std::string const& path,
							   LocationConf const& location)
{
	if (!location.upload_store().empty())
		return join_path(location.upload_store(), path);
	return "";
}
