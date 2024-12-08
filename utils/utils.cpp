#include "utils.hpp"

int fileToBinary(const std::string &filePath, char** buffer)
{
    size_t dotPos = filePath.find_last_of('.');
    std::string extension = (dotPos != std::string::npos) ? filePath.substr(dotPos) : "";

    std::ifstream file(filePath, std::ios::binary | std::ios::ate);
    if (!file)
    {
        throw std::runtime_error("Error: Could not open file.\n");
    }

    std::streamsize fileSize = file.tellg();
    file.seekg(0, std::ios::beg);

    size_t extensionSize = extension.size();

    (*buffer) = new char[2 + extensionSize + fileSize];

    (*buffer)[0] = 1;
    (*buffer)[1] = static_cast<char>(extensionSize);

    std::memcpy((*buffer) + 2, extension.data(), extensionSize);

    if (!file.read((*buffer) + 2 + extensionSize, fileSize))
    {
        std::cerr << "Error: Could not read file.\n";
        throw std::runtime_error("Error: Could not open file.\n");
    }

    file.close();

    return 2 + extensionSize + fileSize;
}

void binaryToFile(const std::string &outputDir, void *binaryData, size_t dataSize)
{
    char *data = static_cast<char *>(binaryData);

    char roleByte = data[0];
    size_t extensionSize = static_cast<unsigned char>(data[1]);

    std::string extension(data + 2, extensionSize);

    char *fileContent = data + 2 + extensionSize;

    std::string outputPath = outputDir + "/output" + extension;

    std::ofstream file(outputPath, std::ios::binary);

    file.write(fileContent, dataSize - 2 - extensionSize);
    std::cout << "\n\033[1mFile received and created successfully: \033[0m" << outputPath << "\n";
}

bool isFile(void *data)
{
    char *dataPtr = static_cast<char *>(data);
    return dataPtr[0] == 0;
}
