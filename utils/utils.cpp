#include "utils.hpp"

void *fileToBinary(const std::string &filePath)
{
    size_t dotPos = filePath.find_last_of('.');
    std::string extension = (dotPos != std::string::npos) ? filePath.substr(dotPos) : "";

    std::ifstream file(filePath, std::ios::binary | std::ios::ate);
    if (!file)
    {
        std::cerr << "Error: Could not open file.\n";
        return nullptr;
    }

    std::streamsize fileSize = file.tellg();
    file.seekg(0, std::ios::beg);

    size_t extensionSize = extension.size();

    char *buffer = new char[2 + extensionSize + fileSize];

    buffer[0] = 1;
    buffer[1] = static_cast<char>(extensionSize);

    std::memcpy(buffer + 2, extension.data(), extensionSize);

    if (!file.read(buffer + 2 + extensionSize, fileSize))
    {
        std::cerr << "Error: Could not read file.\n";
        delete[] buffer;
        return nullptr;
    }

    file.close();

    return buffer;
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
    std::cout << "File created successfully: " << outputPath << "\n";
}

bool isFile(void *data)
{
    char *dataPtr = static_cast<char *>(data);
    return dataPtr[0] == 0;
}

int main()
{
    void *binaryData = fileToBinary("./tes/tes3.mp4");

    binaryToFile("tes", binaryData, 1122 * 1460);
    return 0;
}