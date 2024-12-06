#include <iostream>
#include "receiver.hpp"
#include "utils/utils.hpp"

Receiver::Receiver(const std::string &host, int port) : Node(host, port), server_port(0) {
    std::cout << "[+] Node is now a receiver\n";
    std::cout << "[?] Input the server program's port: ";
    do {
        std::cin >> server_port;
    } while (server_port < 0 || server_port > 65535);
    std::cout << "[+] Trying to contact the sender at " << host << ":" << server_port << "\n";
}

void Receiver::run() {
    try {
        if (sock) {
            sock->init_client(server_port);
        }
    } catch (const std::runtime_error& e) {
        std::cerr << "[!] Error: " << e.what() << "\n";
    }

    char* buf = (char*) malloc(1e7);
    size_t size = this->sock->recv(buf, 1e7, server_port);

    if (buf[0]) {
        binaryToFile("out/", buf, size);
    } else {
        printf("Input message received: %s\n", buf + 1);
    } 

    this->sock->close_client();
}