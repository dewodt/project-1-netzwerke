#include <iostream>
#include <string>
#include <arpa/inet.h>
#include "node.hpp"
#include "sender.hpp"
#include "receiver.hpp"

bool isValidIPAddress(const std::string &ipAddress)
{
    struct sockaddr_in sa;
    int result = inet_pton(AF_INET, ipAddress.c_str(), &(sa.sin_addr));
    return result == 1;
}

int main(int argc, const char *argv[])
{
    std::string host;
    int port;

    if (argc < 2)
    {
        std::cerr << "Usage: " << argv[0] << " <port> or " << argv[0] << " <host> <port>\n";
        return 1;
    }
    else if (argc == 2)
    {
        host = "127.0.0.1";
        std::string port_input = argv[1];
        for (auto c : port_input) { if ( c - '0' < 0 or c - '0' > 9 ) { 
            std::cerr << "Error: kyaaa Onii-chan! That's not a valid port!!! >,<\n";
            return 1;
        }}

        port = std::atoi(argv[1]);
        if (port <= 0 || port > 65535)
        {
            std::cerr << "Error: Port must be between 1 and 65535\n";
            return 1;
        }
    }
    else
    {
        host = argv[1];
        if (!isValidIPAddress(host))
        {
            std::cerr << "Error: Invalid IP address format. Please use format: xxx.xxx.xxx.xxx\n";
            return 1;
        }

        std::string port_input = argv[2];
        for (auto c : port_input) { if ( c - '0' < 0 or c - '0' > 9 ) { 
            std::cerr << "Error: kyaaa Onii-chan! That's not a valid port!!! >,<\n";
            return 1;
        }}
        
        port = std::atoi(argv[2]);
        if (port <= 0 || port > 65535)
        {
            std::cerr << "Error: Port must be between 1 and 65535\n";
            return 1;
        }
    }  

    std::cout << "[i] Node started at " << host << ":" << port << "\n";

    string mode;
    do
    {
        std::cout << "[?] Please choose the operating mode\n";
        std::cout << "[?] 1. Sender\n";
        std::cout << "[?] 2. Receiver\n";
        std::cout << "[?] Input: ";
        std::cin >> mode;

    } while ((mode != "1" && mode != "2") and printf("\n\033[1mBro, please input either 1 or 2.\n\033[0m"));

    std::unique_ptr<Node> node;
    if (mode == "1")
    {
        node = std::make_unique<Sender>(host, port);
    }
    else
    {
        node = std::make_unique<Receiver>(host, port);
    }

    node->run();
    return 0;
}