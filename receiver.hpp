#ifndef RECEIVER_HPP
#define RECEIVER_HPP

#include "node.hpp"

class Receiver : public Node {
private:
    int server_port;

public:
    Receiver(const std::string &host, int port);
    void run() override;
    virtual ~Receiver() override = default;
};

#endif