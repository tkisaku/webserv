<<<<<<< HEAD:vogsphere/src/config/main.cpp
#include "JSONValue.hpp"
#include "JSONParser.hpp"
#include "Config.hpp"
#include <fstream>
#include <iostream>
#include <stdexcept>

int json_parser_core(const std::string& confFileName)
{
	std::ifstream ifs(confFileName.c_str());
	if (!ifs) throw std::runtime_error("file open failed");
	JSONParser	json_parser;
	IJSONValue* value = 0;
	try
	{
		value = json_parser(ifs);
		std::cout << *value << std::endl;
		Config	config(value);
		std::cout << config << std::endl;
		delete value;
		return (0);
	}
	catch (std::exception& e)
	{
		delete value;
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
		json_parser_core(argv[1]);
	}
	catch (std::exception& e)
	{
		std::cerr << "Error:" << e.what() << std::endl;
		return (1);
	}
	return (0);
}
=======
// #include <fstream>
// #include <iostream>

// #include "JsonValue.hpp"
// #include "Parser.hpp"

// int json_parser_core(const std::string& confFileName)
// {
// 	std::ifstream ifs(confFileName);
// 	if (!ifs) throw std::runtime_error("file open failed");
// 	try
// 	{
// 		JSONParser json_parser;
// 		IJsonValue* value = json_parser(ifs);
// 		std::cout << value << std::endl;
// 		delete value;
// 		return (0);
// 	}
// 	catch (std::exception& e)
// 	{
// 		std::cerr << e.what() << std::endl;
// 		return (1);
// 	}
// }

// int main(int argc, char* argv[])
// {
// 	if (argc != 2)
// 	{
// 		std::cerr << "Usage: " << std::string(argv[0]) << " <config file path>"
// 				  << std::endl;
// 		return (1);
// 	}
// 	try
// 	{
// 		json_parser_core(argv[1]);
// 	}
// 	catch (std::exception& e)
// 	{
// 		std::cerr << "Error:" << e.what() << std::endl;
// 		return (1);
// 	}
// 	return (0);
// }

int main(void) { return (0); }
>>>>>>> main:vogsphere/src/main.cpp
