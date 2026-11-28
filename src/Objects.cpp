#include "../include/Objects.h"

#include "../include/FileList.h"

#include <cstdio>
#include <vector>

#include "../include/Utils.h"

namespace {
// 读取一个文本文件；文件不存在时返回空串。
std::string readIfExists(const std::string& path) {
    if (!Utils::isFile(path)) {
        return "";
    }
    return Utils::readContentsAsString(path);
}

// 把字符串按行切分（保留每行内容，丢弃换行符）。
std::vector<std::string> splitLines(const std::string& text) {
    std::vector<std::string> lines;
    std::string current;
    for (char ch : text) {
        if (ch == '\n') {
            lines.push_back(current);
            current.clear();
        } else {
            current.push_back(ch);
        }
    }
    if (!current.empty()) {
        lines.push_back(current);
    }
    return lines;
}
}  // namespace

ObjectStore::ObjectStore(const std::string& gitliteDir) : dir_(gitliteDir) {}

std::string ObjectStore::blobPath(const std::string& id) const {
    if (id.size() < 2) {
        return Utils::join(dir_, "objects/blobs") + "/" + id;
    }
    return Utils::join(dir_, "objects/blobs") + "/" + id.substr(0, 2) + "/" + id.substr(2);
}

std::string ObjectStore::commitPath(const std::string& id) const {
    if (id.size() < 2) {
        return Utils::join(dir_, "objects/commits") + "/" + id;
    }
    return Utils::join(dir_, "objects/commits") + "/" + id.substr(0, 2) + "/" + id.substr(2);
}

std::string ObjectStore::writeBlob(const std::string& content) {
    std::string id = Utils::sha1(content);
    std::string path = blobPath(id);
    if (!Utils::isFile(path)) {
        Utils::writeContents(path, content);
    }
    return id;
}

bool ObjectStore::hasBlob(const std::string& id) const {
    return Utils::isFile(blobPath(id));
}

std::string ObjectStore::readBlob(const std::string& id) const {
    return Utils::readContentsAsString(blobPath(id));
}

std::string ObjectStore::serializeCommit(const Commit& commit) {
    std::string out = "commit\n";
    out += "time " + std::to_string(commit.time) + "\n";
    out += "msg " + std::to_string(commit.message.size()) + "\n";
    out += commit.message + "\n";
    out += "parents " + std::to_string(commit.parents.size()) + "\n";
    for (const auto& parent : commit.parents) {
        out += "parent " + parent + "\n";
    }
    out += "files " + std::to_string(commit.files.size()) + "\n";
    // std::map 保证按文件名有序，序列化结果确定。
    for (const auto& entry : commit.files) {
        out += "f " + entry.second + " " + std::to_string(entry.first.size()) + "\n";
        out += entry.first + "\n";
    }
    return out;
}

Commit ObjectStore::parseCommit(const std::string& text) {
    Commit commit;
    std::vector<std::string> lines = splitLines(text);
    size_t i = 0;
    if (i < lines.size() && lines[i] == "commit") {
        ++i;
    }
    while (i < lines.size()) {
        const std::string& line = lines[i];
        if (line.rfind("time ", 0) == 0) {
            commit.time = std::stoll(line.substr(5));
            ++i;
        } else if (line.rfind("msg ", 0) == 0) {
            size_t length = std::stoul(line.substr(4));
            ++i;
            std::string message;
            while (i < lines.size() && message.size() < length) {
                message += lines[i];
                if (message.size() < length) {
                    message += "\n";
                }
                ++i;
            }
            if (message.size() > length) {
                message.resize(length);
            }
            commit.message = message;
        } else if (line.rfind("parents ", 0) == 0) {
            ++i;
        } else if (line.rfind("parent ", 0) == 0) {
            commit.parents.push_back(line.substr(7));
            ++i;
        } else if (line.rfind("files ", 0) == 0) {
            ++i;
        } else if (line.rfind("f ", 0) == 0) {
            // f <blob id> <name length>
            size_t space = line.find(' ', 2);
            std::string blob = line.substr(2, space - 2);
            size_t length = std::stoul(line.substr(space + 1));
            ++i;
            std::string name;
            while (i < lines.size() && name.size() < length) {
                name += lines[i];
                if (name.size() < length) {
                    name += "\n";
                }
                ++i;
            }
            if (name.size() > length) {
                name.resize(length);
            }
            commit.files[name] = blob;
        } else {
            ++i;
        }
    }
    return commit;
}

std::string ObjectStore::writeCommit(const Commit& commit) {
    std::string text = serializeCommit(commit);
    std::string id = Utils::sha1(text);
    std::string path = commitPath(id);
    if (!Utils::isFile(path)) {
        Utils::writeContents(path, text);
    }
    return id;
}

bool ObjectStore::hasCommit(const std::string& id) const {
    return Utils::isFile(commitPath(id));
}

Commit ObjectStore::readCommit(const std::string& id) const {
    std::string path = commitPath(id);
    if (!Utils::isFile(path)) {
        Utils::exitWithMessage("No commit with that id exists.");
    }
    return parseCommit(readIfExists(path));
}

std::vector<std::string> ObjectStore::commitIds() const {
    std::vector<std::string> ids;
    std::string root = Utils::join(dir_, "objects/commits");
    if (!Utils::isDirectory(root)) {
        return ids;
    }
    for (const auto& prefix : FileList::directories(root)) {
        std::string subdir = Utils::join(root, prefix);
        for (const auto& rest : FileList::files(subdir)) {
            ids.push_back(prefix + rest);
        }
    }
    std::sort(ids.begin(), ids.end());
    return ids;
}

void ObjectStore::copyAllTo(ObjectStore& other) const {
    // 复制全部 blob 与 commit；目标已存在的对象保持不变。
    std::string blobRoot = Utils::join(dir_, "objects/blobs");
    if (Utils::isDirectory(blobRoot)) {
        for (const auto& prefix : FileList::directories(blobRoot)) {
            std::string subdir = Utils::join(blobRoot, prefix);
            for (const auto& rest : FileList::files(subdir)) {
                std::string id = prefix + rest;
                if (!other.hasBlob(id)) {
                    other.writeBlob(readBlob(id));
                }
            }
        }
    }
    std::string commitRoot = Utils::join(dir_, "objects/commits");
    if (Utils::isDirectory(commitRoot)) {
        for (const auto& prefix : FileList::directories(commitRoot)) {
            std::string subdir = Utils::join(commitRoot, prefix);
            for (const auto& rest : FileList::files(subdir)) {
                std::string id = prefix + rest;
                if (!other.hasCommit(id)) {
                    other.writeCommit(readCommit(id));
                }
            }
        }
    }
}
