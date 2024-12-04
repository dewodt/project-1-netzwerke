#include <iostream>
#include "sender.hpp"

Sender::Sender(const std::string &host, int port) : Node(host, port)
{
    initialize();
}

void Sender::initialize()
{
    std::cout << "[+] Node is now a sender\n";
    int mode_choice;
    do
    {
        std::cout << "[?] Please choose the sending mode\n";
        std::cout << "[?] 1. User input\n";
        std::cout << "[?] 2. File input\n";
        std::cout << "[?] Input: ";
        std::cin >> mode_choice;
    } while (mode_choice != 1 && mode_choice != 2);

    if (mode_choice == 1)
    {
        mode = SendMode::USER_INPUT;
        std::cout << "[?] Input mode chosen, please enter your input: ";
        std::cin.ignore();
        std::getline(std::cin, input_data);
        std::cout << "[+] User input has been successfully received.\n";
    }
    else
    {
        mode = SendMode::FILE_INPUT;
        std::cout << "[?] File mode chosen, please enter the file path: ";
        std::cin >> file_path;
        // TODO: Implement file validation
        std::cout << "[+] File has been successfully read.\n";
    }
    std::cout << "[i] Listening to the broadcast port for clients.\n";
}

void Sender::handshake()
{
    // TODO: Implement sender handshake logic
    std::cout << "[i] [Handshake] [S=2266133599] Received SYN request from " << host << ":" << port << "\n";
    std::cout << "[i] [Handshake] [S=3165500899] [A=2266133600] Sending SYN-ACK request to " << host << ":" << port << "\n";
    std::cout << "[+] [Handshake] [A=3165500900] Received ACK request from " << host << ":" << port << "\n";
    std::cout << "[i] Sending input to " << host << ":" << port << "\n";
}

void Sender::transfer()
{
    // TODO: Implement sender transfer logic
    std::cout << "[i] [Established] [Seg 1] [S=2266133600] Sent\n";
    std::cout << "[i] [Established] [Seg 2] [S=2266135060] Sent\n";
    std::cout << "[i] [Established] [Seg 3] [S=2266136520] Sent\n";
    std::cout << "[~] [Established] Waiting for segments to be ACKed\n";
    std::cout << "[i] [Established] [Seg 1] [A=2266135060] ACKed\n";
    std::cout << "[i] [Established] [Seg 3] [A=2266136520] ACKed\n";
    std::cout << "[i] [Established] [Seg 2] [A=2266137980] ACKed\n";
}

void Sender::close_connection()
{
    // TODO: Implement sender connection closing logic
    std::cout << "[i] [Closing] Sending FIN request to " << host << ":" << port << "\n";
    std::cout << "[+] [Closing] Received FIN-ACK request from " << host << ":" << port << "\n";
    std::cout << "[i] [Closing] Sending ACK request to " << host << ":" << port << "\n";
    std::cout << "[i] Connection closed successfully\n";
}

void Sender::run()
{
    this->sock->listen();
    // handshake();
    // transfer();
    // close_connection();
}