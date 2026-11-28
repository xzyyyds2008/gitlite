#include "../include/Repo.h"

#include <algorithm>
#include <cstdio>
#include <ctime>
#include <iostream>
#include <sstream>

#include "../include/FileList.h"
#include "../include/Utils.h"

Repo::Repo() : dir_(".gitlite"), objects_(".gitlite"), refs_(".gitlite"), index_(".gitlite") {
    ignore_.load();
}

// ---------------- 通用状态 ----------------

void Repo::reloadIndex() {
    index_.load();
}

void Repo::saveIndex() {
    index_.save();
}

std::string Repo::headBranch() const {
    return refs_.currentBranch();
}

std::string Repo::headId() const {
    return refs_.branchId(headBranch());
}

Commit Repo::headCommit() const {
    return objects_.readCommit(headId());
}

std::string Repo::resolveRevision(const std::string& revision) const {
    if (refs_.hasTag(revision)) {
        return refs_.tagId(revision);
    }
    bool allHex = !revision.empty() && revision.size() <= 40;
    for (char ch : revision) {
        if (!((ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f'))) {
            allHex = false;
            break;
        }
    }
    if (allHex && revision.size() == 40 && objects_.hasCommit(revision)) {
        return revision;
    }
    std::string best;
    if (allHex) {
        for (const auto& id : objects_.commitIds()) {
            if (id.rfind(revision, 0) == 0) {
                if (best.empty() || id < best) {
                    best = id;
                }
            }
        }
    }
    if (best.empty()) {
        Utils::exitWithMessage("No commit with that id exists.");
    }
    return best;
}

bool Repo::isIgnored(const std::string& filename) const {
    return ignore_.ignored(filename);
}

// ---------------- 工作目录 ----------------

bool Repo::workingFileExists(const std::string& filename) const {
    return Utils::isFile(filename);
}

std::string Repo::readWorkingFile(const std::string& filename) const {
    return Utils::readContentsAsString(filename);
}

void Repo::writeWorkingFile(const std::string& filename, const std::string& content) const {
    Utils::writeContents(filename, content);
}

void Repo::deleteWorkingFile(const std::string& filename) const {
    std::remove(filename.c_str());
}

std::vector<std::string> Repo::rootFiles() const {
    return FileList::files(".");
}

// ---------------- 时间格式 ----------------

std::string Repo::formatDate(long long timestamp) const {
    time_t ticks = static_cast<time_t>(timestamp);
    struct tm local;
#if defined(_WIN32)
    localtime_s(&local, &ticks);
#else
    localtime_r(&ticks, &local);
#endif
    static const char* weekdays[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
    static const char* months[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                   "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    long offset = 0;
#if defined(__GLIBC__) || defined(__linux__)
    offset = local.tm_gmtoff;
#endif
    char sign = offset < 0 ? '-' : '+';
    long absolute = offset < 0 ? -offset : offset;
    char buffer[64];
    std::snprintf(buffer, sizeof(buffer), "%s %s %02d %02d:%02d:%02d %04d %c%02ld%02ld",
                  weekdays[local.tm_wday % 7], months[local.tm_mon % 12],
                  local.tm_mday, local.tm_hour, local.tm_min, local.tm_sec,
                  local.tm_year + 1900, sign, absolute / 3600, (absolute % 3600) / 60);
    return std::string(buffer);
}

void Repo::printLogEntry(const std::string& commitId) const {
    Commit commit = objects_.readCommit(commitId);
    std::cout << "===\n";
    std::cout << "commit " << commitId << "\n";
    if (commit.parents.size() > 1) {
        std::cout << "Merge: " << commit.parents[0].substr(0, 7) << " "
                  << commit.parents[1].substr(0, 7) << "\n";
    }
    std::cout << "Date: " << formatDate(commit.time) << "\n";
    std::cout << commit.message << "\n\n";
}

// ---------------- Subtask 1 ----------------

void Repo::init() {
    if (Utils::isDirectory(dir_)) {
        Utils::exitWithMessage("A Gitlite version-control system already exists in the current directory.");
    }
    Utils::createDirectories(Utils::join(dir_, "objects/blobs"));
    Utils::createDirectories(Utils::join(dir_, "objects/commits"));
    Utils::createDirectories(Utils::join(dir_, "refs/heads"));
    Utils::createDirectories(Utils::join(dir_, "refs/tags"));
    Utils::createDirectories(Utils::join(dir_, "refs/remotes"));
    Utils::createDirectories(Utils::join(dir_, "remotes"));

    Commit initial;
    initial.time = 0;
    initial.message = "initial commit";
    std::string id = objects_.writeCommit(initial);
    refs_.setBranch("master", id);
    refs_.setCurrentBranch("master");
    index_.clear();
}

void Repo::add(const std::string& filename) {
    if (!workingFileExists(filename)) {
        Utils::exitWithMessage("File does not exist.");
    }
    Commit head = headCommit();
    bool tracked = head.files.count(filename) != 0;
    reloadIndex();
    bool stagedAdd = index_.hasStagedAdd(filename);
    if (isIgnored(filename) && !tracked && !stagedAdd) {
        return;
    }
    std::string content = readWorkingFile(filename);
    std::string blob = objects_.writeBlob(content);
    if (tracked && head.files.at(filename) == blob) {
        index_.unstageAdd(filename);
        index_.unstageDelete(filename);
        saveIndex();
        return;
    }
    index_.stageAdd(filename, blob);
    saveIndex();
}

void Repo::commit(const std::string& message) {
    if (message.empty()) {
        Utils::exitWithMessage("Please enter a commit message.");
    }
    reloadIndex();
    if (index_.empty()) {
        Utils::exitWithMessage("No changes added to the commit.");
    }
    Commit parent = headCommit();
    Commit next;
    next.time = static_cast<long long>(std::time(nullptr));
    next.message = message;
    next.parents.push_back(headId());
    next.files = parent.files;
    for (const auto& entry : index_.additions()) {
        next.files[entry.first] = entry.second;
    }
    for (const auto& name : index_.deletions()) {
        next.files.erase(name);
    }
    std::string id = objects_.writeCommit(next);
    refs_.setBranch(headBranch(), id);
    index_.clear();
}

void Repo::rm(const std::string& filename) {
    reloadIndex();
    Commit head = headCommit();
    bool tracked = head.files.count(filename) != 0;
    bool stagedAdd = index_.hasStagedAdd(filename);
    if (!tracked && !stagedAdd) {
        Utils::exitWithMessage("No reason to remove the file.");
    }
    if (stagedAdd && !tracked) {
        index_.unstageAdd(filename);
        saveIndex();
        return;
    }
    index_.stageDelete(filename);
    if (workingFileExists(filename)) {
        deleteWorkingFile(filename);
    }
    saveIndex();
}

// ---------------- Subtask 2 ----------------

void Repo::log() {
    std::string id = headId();
    while (!id.empty()) {
        printLogEntry(id);
        Commit commit = objects_.readCommit(id);
        if (commit.parents.empty()) {
            break;
        }
        id = commit.parents[0];
    }
}

void Repo::globalLog() {
    std::map<std::string, Commit> commits;
    std::set<std::string> visited;
    std::vector<std::string> stack;
    for (const auto& entry : refs_.allBranches()) {
        stack.push_back(entry.second);
    }
    for (const auto& entry : refs_.allTags()) {
        stack.push_back(entry.second);
    }
    while (!stack.empty()) {
        std::string id = stack.back();
        stack.pop_back();
        if (id.empty() || visited.count(id) != 0 || !objects_.hasCommit(id)) {
            continue;
        }
        visited.insert(id);
        Commit commit = objects_.readCommit(id);
        commits[id] = commit;
        for (const auto& parent : commit.parents) {
            stack.push_back(parent);
        }
    }
    std::vector<std::string> ids;
    for (const auto& entry : commits) {
        ids.push_back(entry.first);
    }
    std::sort(ids.begin(), ids.end(), [&commits](const std::string& a, const std::string& b) {
        const Commit& ca = commits.at(a);
        const Commit& cb = commits.at(b);
        if (ca.time != cb.time) {
            return ca.time > cb.time;
        }
        return a < b;
    });
    for (const auto& id : ids) {
        printLogEntry(id);
    }
}

void Repo::listTags() {
    for (const auto& entry : refs_.allTags()) {
        std::cout << entry.first << " " << entry.second << "\n";
    }
}

void Repo::tag(const std::string& name) {
    if (refs_.hasTag(name)) {
        Utils::exitWithMessage("A tag with that name already exists.");
    }
    refs_.setTag(name, headId());
}

void Repo::tag(const std::string& name, const std::string& revision) {
    if (refs_.hasTag(name)) {
        Utils::exitWithMessage("A tag with that name already exists.");
    }
    std::string id = resolveRevision(revision);
    refs_.setTag(name, id);
}

// ---------------- Subtask 3 ----------------

void Repo::status() {
    reloadIndex();
    Commit head = headCommit();
    const std::map<std::string, std::string>& tracked = head.files;

    std::string current = headBranch();
    std::map<std::string, std::string> branches = refs_.allBranches();

    std::ostringstream out;
    out << "=== Branches ===\n";
    for (const auto& entry : branches) {
        out << (entry.first == current ? "*" : "") << entry.first << "\n";
    }
    out << "\n=== Staged Files ===\n";
    for (const auto& entry : index_.additions()) {
        out << entry.first << "\n";
    }
    out << "\n=== Removed Files ===\n";
    for (const auto& name : index_.deletions()) {
        out << name << "\n";
    }
    out << "\n=== Modifications Not Staged For Commit ===\n";
    std::set<std::string> modCandidates;
    for (const auto& entry : tracked) {
        modCandidates.insert(entry.first);
    }
    for (const auto& entry : index_.additions()) {
        modCandidates.insert(entry.first);
    }
    for (const auto& name : modCandidates) {
        if (index_.hasStagedDelete(name)) {
            continue;
        }
        if (index_.hasStagedAdd(name)) {
            if (!workingFileExists(name)) {
                out << name << " (deleted)\n";
            } else if (readWorkingFile(name) != objects_.readBlob(index_.stagedBlob(name))) {
                out << name << " (modified)\n";
            }
            continue;
        }
        if (!workingFileExists(name)) {
            out << name << " (deleted)\n";
        } else if (readWorkingFile(name) != objects_.readBlob(tracked.at(name))) {
            out << name << " (modified)\n";
        }
    }
    out << "\n=== Untracked Files ===\n";
    for (const auto& name : rootFiles()) {
        bool isTracked = tracked.count(name) != 0;
        bool stagedAdd = index_.hasStagedAdd(name);
        bool stagedDelete = index_.hasStagedDelete(name);
        if (stagedAdd) {
            continue;
        }
        if (isTracked && !stagedDelete) {
            continue;
        }
        // 当前提交跟踪、已暂存删除、但工作目录又出现了同名文件：必须显示为未跟踪。
        if (isTracked && stagedDelete) {
            out << name << "\n";
            continue;
        }
        if (isIgnored(name)) {
            continue;
        }
        out << name << "\n";
    }
    std::cout << out.str();
}

void Repo::branch(const std::string& name) {
    if (refs_.hasBranch(name) || refs_.hasRemote(name)) {
        Utils::exitWithMessage("A branch with that name already exists.");
    }
    refs_.setBranch(name, headId());
}

void Repo::rmBranch(const std::string& name) {
    if (!refs_.hasBranch(name)) {
        Utils::exitWithMessage("A branch with that name does not exist.");
    }
    if (name == headBranch()) {
        Utils::exitWithMessage("Cannot remove the current branch.");
    }
    refs_.removeBranch(name);
}
