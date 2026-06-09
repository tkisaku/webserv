#include "Config.hpp"
#include "utils.hpp"

const ServerConf* detect_server(Config const& conf, int port)
{
	std::map<int, ServerConf>::const_iterator it = conf.servers().find(port);
	if (it == conf.servers().end()) return NULL;
	return &(it->second);
}

namespace
{
typedef std::vector<LocationConf> LocVec;
typedef LocVec::const_iterator LocationIt;
}  // namespace

const LocationConf* detect_location(Config const& conf, int port,
									std::string const& req_path)
{
	const LocationConf* matched_loc = NULL;

	const ServerConf* server = detect_server(conf, port);
	if (!server) return NULL;
	const LocVec& locations = server->locations();

	size_t max_matched = 0;
	for (LocationIt it = locations.begin(); it != locations.end(); it++)
	{
		if (start_with(req_path, it->path()) && it->path().size() > max_matched)
		{
			max_matched = it->path().size();
			matched_loc = &(*it);
		}
	}

	return matched_loc;
}
