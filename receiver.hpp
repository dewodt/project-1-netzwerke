#ifndef RECEIVER_HPP
#define RECEIVER_HPP

#include <iostream>
#include <string>
#include <memory>
#include <cstdlib>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
#include "node.hpp"

class Receiver : public Node
{
private:
  int server_port;
  void initialize();

public:
  Receiver(const std::string &host, int port);
  void handshake() override;
  void transfer() override;
  void close_connection() override;
  void run() override;
};

#endif