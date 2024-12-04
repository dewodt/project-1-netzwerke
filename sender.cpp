
#include <iostream>
#include <string>
#include <memory>
#include <cstdlib>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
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

    void initialize()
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
            // TODO: validate file path
            std::cout << "[+] File has been successfully read.\n";
        }
        std::cout << "[i] Listening to the broadcast port for clients.\n";
    }

public:
    Sender(const std::string &host, int port) : Node(host, port)
    {
        initialize();
    }

    void handshake() override
    {
        // TODO: Implement sender handshake
        std::cout << "[i] [Handshake] [S=2266133599] Received SYN request from " << host << ":" << port << "\n";
        std::cout << "[i] [Handshake] [S=3165500899] [A=2266133600] Sending SYN-ACK request to " << host << ":" << port << "\n";
        std::cout << "[+] [Handshake] [A=3165500900] Received ACK request from " << host << ":" << port << "\n";
        std::cout << "[i] Sending input to " << host << ":" << port << "\n";
    }

    void transfer() override
    {
        // TODO: Implement sender transfer
        std::cout << "[i] [Established] [Seg 1] [S=2266133600] Sent\n";
        std::cout << "[i] [Established] [Seg 2] [S=2266135060] Sent\n";
        std::cout << "[i] [Established] [Seg 3] [S=2266136520] Sent\n";
        std::cout << "[~] [Established] Waiting for segments to be ACKed\n";
        std::cout << "[i] [Established] [Seg 1] [A=2266135060] ACKed\n";
        std::cout << "[i] [Established] [Seg 3] [A=2266136520] ACKed\n";
        std::cout << "[i] [Established] [Seg 2] [A=2266137980] ACKed\n";
    }

    void close_connection() override
    {
        // TODO: Implement sender connection closing
        std::cout << "[i] [Closing] Sending FIN request to " << host << ":" << port << "\n";
        std::cout << "[+] [Closing] Received FIN-ACK request from " << host << ":" << port << "\n";
        std::cout << "[i] [Closing] Sending ACK request to " << host << ":" << port << "\n";
        std::cout << "[i] Connection closed successfully\n";
    }

    void run() override
    {
        handshake();
        transfer();
        close_connection();
    }
};
