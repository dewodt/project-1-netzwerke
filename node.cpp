#include <iostream>
#include <string>
#include "node.hpp"
#include "sender.hpp"
#include "receiver.hpp"

// Main program entry point
int main(int argc, char *argv[])
{
  // if (argc < 3)
  // {
    // argv[1] = "127.0.0.1";
    // argv[2] = "6970";
    // std::cerr << "Usage: " << argv[0] << " <host> <port>\n";
    // return 1;
  // }

  // std::string host = argv[1];
  // int port = std::atoi(argv[2]);

  std::string host; cin >> host;
  int port; cin >> port;

  std::cout << "[i] Node started at " << host << ":" << port << "\n";

  int mode;

  do
  {
    std::cout << "[?] Please choose the operating mode\n";
    std::cout << "[?] 1. Sender\n";
    std::cout << "[?] 2. Receiver\n";
    std::cout << "[?] Input: ";
    std::cin >> mode;
  } while (mode != 1 && mode != 2);

  std::unique_ptr<Node> node;
  if (mode == 1)
  {
    node = std::make_unique<Sender>(host, port);
  }
  else
  {
    node = std::make_unique<Receiver>(host, port);
  }

  node->run();

  return 0;
}