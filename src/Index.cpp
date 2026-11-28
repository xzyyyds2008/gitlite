#include "../include/Index.h"

#include <sstream>

#include "../include/Utils.h"

Index::Index(const std::string& gitliteDir) : dir_(gitliteDir) {}

void Index::load() {
    adds_.clear();
    deletes_.clear();
    std::string path = Utils::join(dir_, "index");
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
        if (line[0] == 'a' && line.size() > 2 && line[1] == '\t') {
            // a\t<blob>\t<name>
            size_t second = line.find('\t', 2);
            if (second == std::string::npos) {
                continue;
            }
            adds_[line.substr(second + 1)] = line.substr(2, second - 2);
        } else if (line[0] == 'd' && line.size() > 2 && line[1] == '\t') {
            deletes_.insert(line.substr(2));
        }
    }
}

void Index::save() const {
    std::ostringstream out;
    for (const auto& entry : adds_) {
        out << "a\t" << entry.second << "\t" << entry.first << "\n";
    }
    for (const auto& name : deletes_) {
        out << "d\t" << name << "\n";
    }
    Utils::writeContents(Utils::join(dir_, "index"), out.str());
}

void Index::clear() {
    adds_.clear();
    deletes_.clear();
    save();
}

bool Index::hasStagedAdd(const std::string& name) const {
    return adds_.count(name) != 0;
}

bool Index::hasStagedDelete(const std::string& name) const {
    return deletes_.count(name) != 0;
}

std::string Index::stagedBlob(const std::string& name) const {
    auto it = adds_.find(name);
    return it == adds_.end() ? "" : it->second;
}

void Index::stageAdd(const std::string& name, const std::string& blob) {
    adds_[name] = blob;
    deletes_.erase(name);
}

void Index::unstageAdd(const std::string& name) {
    adds_.erase(name);
}

void Index::stageDelete(const std::string& name) {
    adds_.erase(name);
    deletes_.insert(name);
}

void Index::unstageDelete(const std::string& name) {
    deletes_.erase(name);
}
