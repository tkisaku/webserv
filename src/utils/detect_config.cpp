#include "Config.hpp"
#include "utils.hpp"

namespace
{
typedef std::vector<LocationConf> LocVec;
typedef LocVec::const_iterator    LocationIt;
}  // namespace

const LocationConf* detect_location(const ServerConf& server_conf, std::string const& req_path)
{
	const LocationConf* matched_loc = NULL;

	const LocVec& locations = server_conf.locations();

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
