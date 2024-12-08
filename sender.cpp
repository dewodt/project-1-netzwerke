#include <iostream>
#include <fstream>
#include "sender.hpp"

Sender::Sender(const std::string &host, int port) : Node(host, port)
{
    std::cout << "[+] Node is now a sender\n";
    string mode_choice;
    do
    {
        std::cout << "[?] Please choose the sending mode\n";
        std::cout << "[?] 1. User input\n";
        std::cout << "[?] 2. File input\n";
        std::cout << "[?] Input: ";
        std::cin >> mode_choice;
    } while ((mode_choice != "1" && mode_choice != "2") and printf("\n\033[1mBro, please input either 1 or 2.\n\033[0m"));

    if (mode_choice == "1")
    {
        string input;
        mode = SendMode::USER_INPUT;
        std::cout << "[?] Input mode chosen, please enter your input: ";
        std::cin.ignore();
        std::getline(std::cin, input);
        std::cout << "[+] User input has been successfully received.\n";
        this->dataSize = input.length() + 20;
        char* buf = (char*) malloc ( sizeof (char) * (input.length() + 20) );
        buf[0] = 0;
        memcpy(buf + 1, input.c_str(), input.length());
        this->data = buf;        
        cout << "[+] Buffer successfully copied.\n";
    }
    else
    {
        int err = 0;
        string file_path;
        mode = SendMode::FILE_INPUT;
        size_t size;
        std::cout << "[?] File mode chosen, please enter the file path: ";
        do {
            std::cin >> file_path;
            char* buf;
            try {
                size = fileToBinary(file_path, &buf);
                this->data = buf;
                err = 0;
            } catch (std::runtime_error e) {
                err = 1;
                std::cout << "[?] File does not exist. Please enter a valid file path: ";
            }
        } while (err);
        this->dataSize = size;
        std::cout << "[+] File has been successfully read.\n";
    }
    
}

void Sender::run()
{
    try
    {
        if (sock)
        {
            auto ret = this->sock->listen();
            sockaddr_in clientAddr = ret.first;
            int port = ret.second;

            if (data == NULL) throw std::runtime_error("[X] Unknown error: data ptr is null.\n");

            sock->send(clientAddr, port, this->data, this->dataSize);
            sock->close_server(clientAddr);
            
        }

    }
    catch (const std::runtime_error &e)
    {
        std::cerr << "[X] [Error] " << e.what() << "\n";
    }
}