#include <iostream>
#include <fstream>
#include "sender.hpp"

Sender::Sender(const std::string &host, int port) : Node(host, port)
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
        string file_path;
        mode = SendMode::FILE_INPUT;
        std::cout << "[?] File mode chosen, please enter the file path: ";
        std::cin >> file_path;

        file_data = fileToBinary(file_path);

        if (!file_data)
        {
            std::cerr << "[!] Error: Could not read file.\n";
            throw std::runtime_error("Could not read file");
        }
        std::cout << "[+] File has been successfully read.\n";
    }
}

void Sender::run()
{
    try
    {
        if (sock)
        {
            sock->listen();
        }
    }
    catch (const std::runtime_error &e)
    {
        std::cerr << "[!] Error: " << e.what() << "\n";
    }
}