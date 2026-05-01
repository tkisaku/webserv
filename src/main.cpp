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
