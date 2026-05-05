#include "JSONParser.hpp"
#include "Config.hpp"
#include "Server.hpp"
#include <fstream>
#include <iostream>
#include <stdexcept>

int server_core(const std::string& confFileName)
{
	
	try
	{
		std::ifstream ifs(confFileName.c_str());
		if (!ifs) throw std::runtime_error("file open failed");
		Config	config(JSONParser()(ifs));
		std::cout << "Config:\n" << config << std::endl;
		//Server	server(config);
		//server.start();
		return (0);
	}
	catch (std::exception& e)
	{
		std::cerr << e.what() << std::endl;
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
		server_core(argv[1]);
	}
	catch (std::exception& e)
	{
		std::cerr << "Error:" << e.what() << std::endl;
		return (1);
	}
	return (0);
}
