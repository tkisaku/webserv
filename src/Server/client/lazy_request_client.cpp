#include <string>
#include "TCPEchoClient.hpp"

int	client(const std::string& server_ip, unsigned short server_port)
{
	try
	{
		TCPEchoClient	client(server_ip, server_port);
		int total_sent = 0;
		while (total_sent < 10)
		{
			int needed = 10 - total_sent;
			std::cout << "(" << total_sent << "/10) Input message (max " << needed << " chars): " << std::flush;
			std::string line;
			if (!std::getline(std::cin, line)) {
				// EOF (Ctrl+D) もしくは入力エラー時
				std::cout << "\n[*] Closing connection..." << std::endl;
				return (-1);
			}
			std::string chunk = line.substr(0, needed);
				if (chunk.empty()) {
				continue;
			}
			std::cout << "[*] Sending chunk: " << chunk << std::endl;

			// ソケット送信
			client.send_request(chunk);
			// 送信に成功したバイト数を加算
			total_sent += static_cast<int>(chunk.length());
		}
		client.receive_response(10);
		return (0);
	}
	catch (std::exception& e)
	{
		std::cerr << "Error:" << e.what() << std::endl;
		return (1);
	}
	return (0);
}

int	main(void)
{
	unsigned short	server_port = 8080;
	std::string		server_ip = "127.0.0.1";
	return (client(server_ip, server_port));
}
