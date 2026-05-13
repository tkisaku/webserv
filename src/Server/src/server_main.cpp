#include "JSONParser.hpp"
#include "Config.hpp"
#include "Server.hpp"
#include "Logger.hpp"
#include <fstream>
#include <iostream>
#include <stdexcept>

int	server_core(const std::string& conf_file_name)
{
	Logger::set_level(DEBUG_LEVEL);
	Logger::set_output_stream(std::cout);
	try
	{
		std::ifstream	ifs(conf_file_name.c_str());
		if (!ifs) throw std::runtime_error("file open failed");
		Logger::debug() << "success to open file" << conf_file_name;
		Config	config(JSONParser()(ifs));
		Logger::debug() << "Config:" << config;
		Server	server(config);
		Logger::debug() << "success to construct server instance";
		server.start();
		return (0);
	}
	catch (std::exception& e)
	{
		std::cerr << e.what() << ":" << strerror(errno) << std::endl;
		return (1);
	}
}

int main(int argc, char* argv[])
{
	if (argc != 2)
	{
		std::cerr << "Usage: " << std::string(argv[0]) << " <config file path>" << std::endl;
		return (1);
	}
	try
	{
		return (server_core(argv[1]));
	}
	catch (...)
	{
		std::cerr << "Unknown Error:" << strerror(errno) << std::endl;
		return (1);
	}
}
