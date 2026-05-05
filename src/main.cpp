#include "JSONValue.hpp"
#include "JSONParser.hpp"
#include "Config.hpp"
#include <fstream>
#include <iostream>
#include <stdexcept>

int server_core(const std::string& confFileName)
{
	std::ifstream ifs(confFileName.c_str());
	if (!ifs) throw std::runtime_error("file open failed");
	JSONParser	json_parser;
	IJSONValue* value = 0;
	try
	{
		Config	config(json_parser(ifs));
		//std::cout << config << std::endl;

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
