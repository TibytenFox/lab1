#pragma once
#include <string>


enum class EntryType {
    File,
    Directory
};

struct FileSystemEntry {
    std::string name;
    EntryType type;
    std::string physical_path;
};

