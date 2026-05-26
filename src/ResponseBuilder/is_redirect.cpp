#include "Config.hpp"

bool	is_redirect(const LocationConf& location)
{
	return (location.redirect().is_set());
}
