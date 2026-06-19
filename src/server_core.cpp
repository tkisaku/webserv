#include <cstdlib>
#include <fstream>
#include <iostream>
#include <stdexcept>

#include "Config.hpp"
#include "JSONParser.hpp"
#include "Logger.hpp"
#include "Server.hpp"

namespace
{
void init_log_level_from_env(void)
{
	if (const char* env_level = std::getenv("LOG_LEVEL"))
	{
		std::string level_str(env_level);
		if (level_str == "DEBUG")
			Logger::set_level(Logger::DEBUG_LEVEL);
		else if (level_str == "INFO")
			Logger::set_level(Logger::INFO_LEVEL);
		else if (level_str == "WARN")
			Logger::set_level(Logger::WARNING_LEVEL);
		else if (level_str == "ERROR")
			Logger::set_level(Logger::ERROR_LEVEL);
		else if (level_str == "OFF")
			Logger::set_level(Logger::OFF_LEVEL);
		std::cout << "level:" << level_str << std::endl;
	}
	else
		Logger::set_level(Logger::INFO_LEVEL);
}

void init_log_output_from_env(void)
{
	if (const char* env_out = std::getenv("LOG_OUTPUT"))
	{
		std::string out_str(env_out);
		if (out_str == "stdout")
			Logger::set_output_stream(std::cout);
		else if (out_str == "stderr")
			Logger::set_output_stream(std::cerr);
		else
		{
			static std::ofstream file_stream(out_str.c_str(), std::ios::app);
			if (file_stream.is_open())
				Logger::set_output_stream(file_stream);
			else
			{
				std::cerr << "Failed to open log file: " << out_str << ", fallback to stdout.\n";
				Logger::set_output_stream(std::cerr);
			}
		}
	}
	else
		Logger::set_output_stream(std::cerr);
}
}  // namespace

int server_core(const std::string& conf_file_path)
{
	init_log_level_from_env();
	init_log_output_from_env();
	try
	{
		std::ifstream ifs(conf_file_path.c_str());
		if (!ifs) throw std::runtime_error("file open failed");
		Logger::info() << "success to open file" << conf_file_path;
		Config config(JSONParser()(ifs));
		Logger::info() << "success to load config";
		Logger::debug() << "Config:" << config;
		Server server(config);
		Logger::info() << "success to construct server instance";
		server.run();
		return (0);
	}
	catch (std::exception& e)
	{
		std::cerr << "Error:webserv:" << e.what() << ":" << std::endl;
		return (1);
	}
}
