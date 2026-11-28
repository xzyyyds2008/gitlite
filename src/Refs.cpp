#include "../include/Refs.h"

#include <dirent.h>
#include <sys/stat.h>

#include "../include/Utils.h"
#include "../include/FileList.h"

namespace {
std::string trim(const std::string& text) {
    size_t begin = 0;
    while (begin < text.size() && (text[begin] == ' ' || text[begin] == '\r' ||
                                   text[begin] == '\n' || text[begin] == '\t')) {
        ++begin;
    }
    size_t end = text.size();
    while (end > begin && (text[end - 1] == ' ' || text[end - 1] == '\r' ||
                           text[end - 1] == '\n' || text[end - 1] == '\t')) {
        --end;
    }
    return text.substr(begin, end - begin);
}
}  // namespace

Refs::Refs(const std::string& gitliteDir) : dir_(gitliteDir) {}

std::string Refs::headPath() const {
    return Utils::join(dir_, "HEAD");
}

std::string Refs::currentBranch() const {
    std::string path = headPath();
    if (!Utils::isFile(path)) {
        return "master";
    }
    std::string text = trim(Utils::readContentsAsString(path));
    const std::string prefix = "ref: refs/heads/";
    if (text.rfind(prefix, 0) == 0) {
        return text.substr(prefix.size());
    }
    return "master";
}

void Refs::setCurrentBranch(const std::string& branch) {
    Utils::writeContents(headPath(), "ref: refs/heads/" + branch + "\n");
}

void Refs::collect(const std::string& base, const std::string& prefix,
                   std::map<std::string, std::string>& out) const {
    DIR* dir = opendir(base.c_str());
    if (dir == nullptr) {
        return;
    }
    struct dirent* entry;
    while ((entry = readdir(dir)) != nullptr) {
        std::string name = entry->d_name;
        if (name == "." || name == "..") {
            continue;
        }
        std::string path = Utils::join(base, name);
        if (Utils::isDirectory(path)) {
            collect(path, prefix + name + "/", out);
        } else if (Utils::isFile(path)) {
            std::string id = trim(Utils::readContentsAsString(path));
            if (!id.empty()) {
                out[prefix + name] = id;
            }
        }
    }
    closedir(dir);
}

std::map<std::string, std::string> Refs::allBranches() const {
    std::map<std::string, std::string> out;
    collect(Utils::join(dir_, "refs/heads"), "", out);
    return out;
}

bool Refs::hasBranch(const std::string& name) const {
    std::map<std::string, std::string> branches = allBranches();
    return branches.count(name) != 0;
}

std::string Refs::branchId(const std::string& name) const {
    std::map<std::string, std::string> branches = allBranches();
    auto it = branches.find(name);
    return it == branches.end() ? "" : it->second;
}

void Refs::setBranch(const std::string& name, const std::string& id) {
    Utils::writeContents(Utils::join(dir_, "refs/heads") + "/" + name, id + "\n");
}

void Refs::removeBranch(const std::string& name) {
    std::remove((Utils::join(dir_, "refs/heads") + "/" + name).c_str());
}

std::map<std::string, std::string> Refs::allTags() const {
    std::map<std::string, std::string> out;
    collect(Utils::join(dir_, "refs/tags"), "", out);
    return out;
}

bool Refs::hasTag(const std::string& name) const {
    return allTags().count(name) != 0;
}

std::string Refs::tagId(const std::string& name) const {
    auto tags = allTags();
    auto it = tags.find(name);
    return it == tags.end() ? "" : it->second;
}

void Refs::setTag(const std::string& name, const std::string& id) {
    Utils::writeContents(Utils::join(dir_, "refs/tags") + "/" + name, id + "\n");
}

std::map<std::string, std::string> Refs::allRemotes() const {
    std::map<std::string, std::string> out;
    std::string base = Utils::join(dir_, "remotes");
    for (const auto& name : FileList::files(base)) {
        std::string path = Utils::join(base, name);
        if (Utils::isFile(path)) {
            out[name] = trim(Utils::readContentsAsString(path));
        }
    }
    return out;
}

bool Refs::hasRemote(const std::string& name) const {
    return allRemotes().count(name) != 0;
}

std::string Refs::remotePath(const std::string& name) const {
    auto remotes = allRemotes();
    auto it = remotes.find(name);
    return it == remotes.end() ? "" : it->second;
}

void Refs::setRemote(const std::string& name, const std::string& path) {
    Utils::writeContents(Utils::join(dir_, "remotes") + "/" + name, path + "\n");
}

void Refs::removeRemote(const std::string& name) {
    std::remove((Utils::join(dir_, "remotes") + "/" + name).c_str());
}
