#ifndef node_h
#define node_h

#include <iostream>
#include <string>
#include <memory>
#include <cstdlib>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>

/**
 * Abstract class.
 *
 * This is the base class for Server and Client class.
 */

// Base Node class
class Node
{
protected:
    std::string host;
    int port;
    int sock_fd;

    void initializeSocket()
    {
        sock_fd = socket(AF_INET, SOCK_DGRAM, 0);
        if (sock_fd < 0)
        {
            std::cerr << "Error creating socket\n";
            exit(1);
        }

        struct sockaddr_in addr;
        addr.sin_family = AF_INET;
        addr.sin_port = htons(port);
        addr.sin_addr.s_addr = inet_addr(host.c_str());

        if (bind(sock_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0)
        {
            std::cerr << "Error binding socket\n";
            close(sock_fd);
            exit(1);
        }
    }

public:
    Node(const std::string &host, int port) : host(host), port(port)
    {
        initializeSocket();
    }

    virtual ~Node()
    {
        close(sock_fd);
    }

    virtual void handshake() = 0;
    virtual void transfer() = 0;
    virtual void close_connection() = 0;
    virtual void run() = 0;
};

#endif