#include "../include/IgnoreRules.h"

#include <sstream>

#include "../include/Utils.h"

namespace {
// 递归回溯的通配符匹配。
bool matchAt(const char* pattern, const char* name) {
    if (*pattern == '\0') {
        return *name == '\0';
    }
    if (*pattern == '\\' && pattern[1] != '\0') {
        return *name != '\0' && *name == pattern[1] && matchAt(pattern + 2, name + 1);
    }
    if (*pattern == '*') {
        for (const char* candidate = name;; ++candidate) {
            if (matchAt(pattern + 1, candidate)) {
                return true;
            }
            if (*candidate == '\0') {
                break;
            }
        }
        return false;
    }
    if (*pattern == '?') {
        return *name != '\0' && matchAt(pattern + 1, name + 1);
    }
    return *name != '\0' && *name == *pattern && matchAt(pattern + 1, name + 1);
}
}  // namespace

void IgnoreRules::load(const std::string& path) {
    rules_.clear();
    if (!Utils::isFile(path)) {
        return;
    }
    std::string text = Utils::readContentsAsString(path);
    std::istringstream stream(text);
    std::string line;
    while (std::getline(stream, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line.empty()) {
            continue;
        }
        if (line[0] == '#') {
            continue;
        }
        bool negate = false;
        size_t pos = 0;
        if (line[0] == '!') {
            negate = true;
            pos = 1;
        }
        std::string pattern = line.substr(pos);
        if (!pattern.empty() && pattern[0] == '/') {
            pattern = pattern.substr(1);
        }
        if (pattern.empty()) {
            continue;
        }
        rules_.push_back(std::make_pair(negate, pattern));
    }
}

bool IgnoreRules::globMatch(const std::string& pattern, const std::string& name) {
    return matchAt(pattern.c_str(), name.c_str());
}

bool IgnoreRules::ignored(const std::string& name) const {
    bool result = false;
    for (const auto& rule : rules_) {
        if (globMatch(rule.second, name)) {
            result = !rule.first;
        }
    }
    return result;
}
