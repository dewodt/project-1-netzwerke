#ifndef UTILS_HPP
#define UTILS_HPP

#include <iostream>
#include <fstream>
#include <vector>
#include <cstring>
#include <string.h>

/**
 * @return size of file
 */
int fileToBinary(const std::string &filePath, char** buf);
void binaryToFile(const std::string &outputDir, void *binaryData, size_t dataSize);
bool isFile(void *data);

#endif