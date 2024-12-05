#ifndef SENDER_HPP
#define SENDER_HPP

#include <string>
#include "node.hpp"
#include "utils/utils.hpp"

enum class SendMode
{
  USER_INPUT,
  FILE_INPUT
};

class Sender : public Node
{
private:
  SendMode mode;
  char* data;
  size_t dataSize;
  // std::string input_data;
  // void *file_data;

public:
  Sender(const std::string &host, int port);
  void run() override;
  virtual ~Sender() override = default;
};

#endif
