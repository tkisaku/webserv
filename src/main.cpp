#include <errno.h>
#include <string.h>

#include <iostream>
#include <string>

int server_core(const std::string& conf_file_name);

int main(int argc, char* argv[])
{
	if (argc != 2)
	{
		std::cerr << "Usage: " << std::string(argv[0]) << " <config file path>"
				  << std::endl;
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
