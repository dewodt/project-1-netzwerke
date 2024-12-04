// node.cpp
#include <iostream>
#include <string>
#include "node.hpp"
#include "sender.hpp"
#include "receiver.hpp"

int main(int argc, const char *argv[])
{
    std::string host;
    int port;

    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <port> or " << argv[0] << " <host> <port>\n";
        return 1;
    } else if (argc == 2) {
        host = "127.0.0.1";
        port = std::atoi(argv[1]);
    } else {
        host = argv[1];
        port = std::atoi(argv[2]);
    }

    std::cout << "[i] Node started at " << host << ":" << port << "\n";

    int mode;
    do {
        std::cout << "[?] Please choose the operating mode\n";
        std::cout << "[?] 1. Sender\n";
        std::cout << "[?] 2. Receiver\n";
        std::cout << "[?] Input: ";
        std::cin >> mode;
    } while (mode != 1 && mode != 2);

    std::unique_ptr<Node> node;
    if (mode == 1) {
        node = std::make_unique<Sender>(host, port);
    } else {
        node = std::make_unique<Receiver>(host, port);
    }

    node->run();
    return 0;
}