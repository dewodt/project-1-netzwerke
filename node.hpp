#ifndef node_h
#define node_h

#include <iostream>
#include <string>
#include <memory>
#include <cstdlib>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
#include "socket.hpp"

class Node {
protected:
    std::string host;
    int port;
    int sock_fd;
    TCPSocket* sock;
    
    void initializeSocket() {
        try {
            sock = new TCPSocket();
            sock->setPort(port);
        } catch (const std::exception& e) {
            std::cerr << "Error creating TCP socket\n";
            throw;
        }
    }

public:
    Node(const std::string &host, int port) : host(host), port(port), sock_fd(-1), sock(nullptr) {
        initializeSocket();
    }

    virtual ~Node() {
        if (sock) {
            delete sock;
        }
        if (sock_fd >= 0) {
            close(sock_fd);
        }
    }

    virtual void run() = 0;
};

#endif