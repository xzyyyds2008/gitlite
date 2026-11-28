#include "../include/FileList.h"

#include <dirent.h>
#include <sys/stat.h>

#include <algorithm>

#include "../include/Utils.h"

namespace FileList {

std::vector<std::string> entries(const std::string& dirPath) {
    std::vector<std::string> names;
    DIR* dir = opendir(dirPath.c_str());
    if (dir == nullptr) {
        return names;
    }
    struct dirent* entry;
    while ((entry = readdir(dir)) != nullptr) {
        std::string name = entry->d_name;
        if (name == "." || name == "..") {
            continue;
        }
        names.push_back(name);
    }
    closedir(dir);
    std::sort(names.begin(), names.end());
    return names;
}

std::vector<std::string> files(const std::string& dirPath) {
    std::vector<std::string> result;
    for (const auto& name : entries(dirPath)) {
        if (Utils::isFile(Utils::join(dirPath, name))) {
            result.push_back(name);
        }
    }
    return result;
}

std::vector<std::string> directories(const std::string& dirPath) {
    std::vector<std::string> result;
    for (const auto& name : entries(dirPath)) {
        if (Utils::isDirectory(Utils::join(dirPath, name))) {
            result.push_back(name);
        }
    }
    return result;
}

}  // namespace FileList
