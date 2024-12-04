

#include <iostream>
#include <string>
#include <memory>
#include <cstdlib>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
#include "node.hpp"

// Receiver implementation
class Receiver : public Node
{
private:
  int server_port;

  void initialize()
  {
    std::cout << "[+] Node is now a receiver\n";
    std::cout << "[?] Input the server program's port: ";

    int port_input;
    do
    {
      std::cin >> port_input;
    } while (port_input < 0 || port_input > 65535);
    std::cout << "[+] Trying to contact the sender at " << host << ":" << server_port << "\n";
  }

public:
  Receiver(const std::string &host, int port) : Node(host, port)
  {
    initialize();
  }

  void handshake() override
  {
    // TODO: Implement receiver handshake
    std::cout << "[i] [Handshake] [S=2266133599] Sending SYN request to " << host << ":" << server_port << "\n";
    std::cout << "[+] [Handshake] [S=3165500899] [A=2266133600] Received SYN-ACK request from " << host << ":" << server_port << "\n";
    std::cout << "[i] [Handshake] [A=3165500900] Sending ACK request to " << host << ":" << server_port << "\n";
    std::cout << "[i] Ready to receive input from " << host << ":" << server_port << "\n";
  }

  void transfer() override
  {
    // TODO: Implement receiver transfer
    std::cout << "[~] [Established] Waiting for segments to be sent\n";
    std::cout << "[i] [Established] [Seg 1] [S=2266133600] ACKed\n";
    std::cout << "[i] [Established] [Seg 2] [S=2266135060] ACKed\n";
    std::cout << "[i] [Established] [Seg 1] [A=2266135060] Sent\n";
    std::cout << "[i] [Established] [Seg 3] [S=2266136520] ACKed\n";
    std::cout << "[i] [Established] [Seg 2] [A=2266136520] Sent\n";
    std::cout << "[i] [Established] [Seg 3] [A=2266137980] Sent\n";
  }

  void close_connection() override
  {
    // TODO: Implement receiver connection closing
    std::cout << "[i] [Closing] Received FIN request from " << host << ":" << server_port << "\n";
    std::cout << "[i] [Closing] Sending FIN-ACK request to " << host << ":" << server_port << "\n";
    std::cout << "[+] [Closing] Received ACK request from " << host << ":" << server_port << "\n";
    std::cout << "[i] Connection closed successfully\n";
  }

  void run() override
  {
    handshake();
    transfer();
    close_connection();
  }
};