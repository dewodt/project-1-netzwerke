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
    TCPSocket* sock;
    void initializeSocket()
    {
        try {
            sock = new TCPSocket();
        } catch (exception e) {
            cerr << "Error createing TCP socket\n";
        }
    }

public:
    Node(const std::string &host, int port) : host(host), port(port)
    {
        initializeSocket();
        this->sock->setPort(port);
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