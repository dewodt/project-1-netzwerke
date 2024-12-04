#ifndef SENDER_HPP
#define SENDER_HPP

#include <string>
#include "node.hpp"

enum class SendMode
{
  USER_INPUT,
  FILE_INPUT
};

class Sender : public Node
{
private:
  SendMode mode;
  std::string input_data;
  std::string file_path;
  void initialize();

public:
  Sender(const std::string &host, int port);
  void handshake() override;
  void transfer() override;
  void close_connection() override;
  void run() override;
};

#endif // SENDER_HPP