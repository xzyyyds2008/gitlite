#include <algorithm>
#include <cstdio>
#include <set>
#include <vector>

#include "../include/Repo.h"
#include "../include/Utils.h"

// ---------------- 提交图 ----------------

std::set<std::string> Repo::ancestors(const std::string& commitId) const {
    std::set<std::string> result;
    std::vector<std::string> stack;
    stack.push_back(commitId);
    while (!stack.empty()) {
        std::string id = stack.back();
        stack.pop_back();
        if (id.empty() || result.count(id) != 0 || !objects_.hasCommit(id)) {
            continue;
        }
        result.insert(id);
        Commit commit = objects_.readCommit(id);
        for (const auto& parent : commit.parents) {
            stack.push_back(parent);
        }
    }
    return result;
}

// ---------------- 工作目录与未跟踪文件 ----------------

bool Repo::untrackedInTheWay(const std::vector<std::string>& paths) const {
    Commit head = headCommit();
    Index staging(".gitlite");
    staging.load();
    for (const auto& path : paths) {
        if (!workingFileExists(path)) {
            continue;
        }
        if (head.files.count(path) != 0) {
            continue;
        }
        if (staging.hasStagedAdd(path)) {
            continue;
        }
        if (isIgnored(path)) {
            continue;
        }
        return true;
    }
    return false;
}

void Repo::writeSnapshotFile(const std::string& filename, const std::string& blobId) const {
    writeWorkingFile(filename, objects_.readBlob(blobId));
}

void Repo::applySnapshot(const std::map<std::string, std::string>& targetFiles,
                         const std::map<std::string, std::string>& currentFiles) const {
    for (const auto& entry : targetFiles) {
        writeSnapshotFile(entry.first, entry.second);
    }
    for (const auto& entry : currentFiles) {
        if (targetFiles.count(entry.first) == 0) {
            deleteWorkingFile(entry.first);
        }
    }
}

// ---------------- Subtask 4 ----------------

void Repo::checkoutFile(const std::string& filename) {
    Commit head = headCommit();
    auto it = head.files.find(filename);
    if (it == head.files.end()) {
        Utils::exitWithMessage("File does not exist in that commit.");
    }
    writeSnapshotFile(it->first, it->second);
}

void Repo::checkoutFileInCommit(const std::string& revision, const std::string& filename) {
    std::string id = resolveRevision(revision);
    Commit commit = objects_.readCommit(id);
    auto it = commit.files.find(filename);
    if (it == commit.files.end()) {
        Utils::exitWithMessage("File does not exist in that commit.");
    }
    writeSnapshotFile(it->first, it->second);
}

void Repo::checkoutBranch(const std::string& name) {
    if (!refs_.hasBranch(name)) {
        Utils::exitWithMessage("No such branch exists.");
    }
    if (name == headBranch()) {
        Utils::exitWithMessage("No need to checkout the current branch.");
    }
    std::string targetId = refs_.branchId(name);
    Commit target = objects_.readCommit(targetId);
    Commit current = headCommit();

    std::vector<std::string> touched;
    for (const auto& entry : target.files) {
        touched.push_back(entry.first);
    }
    for (const auto& entry : current.files) {
        if (target.files.count(entry.first) == 0) {
            touched.push_back(entry.first);
        }
    }
    if (untrackedInTheWay(touched)) {
        Utils::exitWithMessage("There is an untracked file in the way; delete it, or add and commit it first.");
    }
    applySnapshot(target.files, current.files);
    refs_.setCurrentBranch(name);
    index_.clear();
}

void Repo::reset(const std::string& revision) {
    std::string targetId = resolveRevision(revision);
    Commit target = objects_.readCommit(targetId);
    Commit current = headCommit();

    std::vector<std::string> touched;
    for (const auto& entry : target.files) {
        touched.push_back(entry.first);
    }
    for (const auto& entry : current.files) {
        if (target.files.count(entry.first) == 0) {
            touched.push_back(entry.first);
        }
    }
    if (untrackedInTheWay(touched)) {
        Utils::exitWithMessage("There is an untracked file in the way; delete it, or add and commit it first.");
    }
    applySnapshot(target.files, current.files);
    refs_.setBranch(headBranch(), targetId);
    index_.clear();
}
