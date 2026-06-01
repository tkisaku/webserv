#include "utils.hpp"
#include "Config.hpp"

std::string detect_root_path(std::string const& path, LocationConf const& location)
{
	return join_path(location.root(), path);
}

std::string detect_upload_path(std::string const& path,
							   LocationConf const& location)
{
	if (!location.upload_store().empty())
		return join_path(location.upload_store(), path);
	return "";
}
