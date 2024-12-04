#include <iostream>
#include "receiver.hpp"

Receiver::Receiver(const std::string &host, int port) : Node(host, port)
{
  initialize();
}

void Receiver::initialize()
{
  std::cout << "[+] Node is now a receiver\n";
  std::cout << "[?] Input the server program's port: ";
  do
  {
    std::cin >> server_port;
  } while (server_port < 0 || server_port > 65535);
  std::cout << "[+] Trying to contact the sender at " << host << ":" << server_port << "\n";
}

void Receiver::handshake()
{
  // TODO: Implement receiver handshake logic
  std::cout << "[i] [Handshake] [S=2266133599] Sending SYN request to " << host << ":" << server_port << "\n";
  std::cout << "[+] [Handshake] [S=3165500899] [A=2266133600] Received SYN-ACK request from " << host << ":" << server_port << "\n";
  std::cout << "[i] [Handshake] [A=3165500900] Sending ACK request to " << host << ":" << server_port << "\n";
  std::cout << "[i] Ready to receive input from " << host << ":" << server_port << "\n";
}

void Receiver::transfer()
{
  // TODO: Implement receiver transfer logic
  std::cout << "[~] [Established] Waiting for segments to be sent\n";
  std::cout << "[i] [Established] [Seg 1] [S=2266133600] ACKed\n";
  std::cout << "[i] [Established] [Seg 2] [S=2266135060] ACKed\n";
  std::cout << "[i] [Established] [Seg 1] [A=2266135060] Sent\n";
  std::cout << "[i] [Established] [Seg 3] [S=2266136520] ACKed\n";
  std::cout << "[i] [Established] [Seg 2] [A=2266136520] Sent\n";
  std::cout << "[i] [Established] [Seg 3] [A=2266137980] Sent\n";
}

void Receiver::close_connection()
{
  // TODO: Implement receiver connection closing logic
  std::cout << "[i] [Closing] Received FIN request from " << host << ":" << server_port << "\n";
  std::cout << "[i] [Closing] Sending FIN-ACK request to " << host << ":" << server_port << "\n";
  std::cout << "[+] [Closing] Received ACK request from " << host << ":" << server_port << "\n";
  std::cout << "[i] Connection closed successfully\n";
}

void Receiver::run()
{
  string buf = "Hello!";
  this->sock->send("127.0.0.1", 6969, &buf, buf.length());
  // handshake();
  // transfer();
  // close_connection();
}