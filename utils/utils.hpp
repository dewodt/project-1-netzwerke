#include <iostream>
#include <fstream>
#include <vector>
#include <cstring>
#include <string.h>

void *fileToBinary(const std::string &filePath);
void binaryToFile(const std::string &outputDir, void *binaryData, size_t dataSize);
bool isFile(void *data);