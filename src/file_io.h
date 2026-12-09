#pragma once

#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>

// Opens a file for reading, or throws if it cannot be opened.
inline std::ifstream openFile(const std::filesystem::path& path) {
    std::ifstream file(path);
    if (!file) throw std::runtime_error("cannot open " + path.string());
    return file;
}

// Returns the whole content of a file.
inline std::string readFile(const std::filesystem::path& path) {
    std::ifstream file = openFile(path);
    std::stringstream content;
    content << file.rdbuf();
    return content.str();
}
