#ifndef SENDER_HPP
#define SENDER_HPP

#include <string>
#include "node.hpp"

enum class SendMode {
    USER_INPUT,
    FILE_INPUT
};

class Sender : public Node {
private:
    SendMode mode;
    std::string input_data;
    std::string file_path;

public:
    Sender(const std::string &host, int port);
    void run() override;
    virtual ~Sender() override = default;
};

#endif
