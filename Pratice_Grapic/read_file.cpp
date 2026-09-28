#include "read_file.h"

#include <fstream>
#include <sstream>
#include <stdexcept>

std::string filetobuf(const std::string& path)
{
    std::ifstream file(path);

    if (!file.is_open())
    {
        throw std::runtime_error("Failed to open file: " + path);
    }

    std::ostringstream buffer;
    std::string line;

    while (std::getline(file, line))
    {
        buffer << line << '\n';
    }

    if (file.bad())
    {
        throw std::runtime_error("Failed to read file: " + path);
    }

    return buffer.str();
}

