#include <algorithm>
#include <deque>
#include <iostream>
#include <set>
#include <vector>

#include "../include/Repo.h"
#include "../include/Utils.h"

// 从给定分支头做广度优先搜索，找到第一个同时属于当前分支祖先集合的提交。
std::string Repo::findSplitPoint(const std::string& current, const std::string& given) const {
    std::set<std::string> currentAncestors = ancestors(current);
    std::set<std::string> visited;
    std::deque<std::string> queue;
    queue.push_back(given);
    while (!queue.empty()) {
        std::string id = queue.front();
        queue.pop_front();
        if (id.empty() || visited.count(id) != 0 || !objects_.hasCommit(id)) {
            continue;
        }
        if (currentAncestors.count(id) != 0) {
            return id;
        }
        visited.insert(id);
        Commit commit = objects_.readCommit(id);
        // 按父引用存储顺序入队。
        for (const auto& parent : commit.parents) {
            queue.push_back(parent);
        }
    }
    return "";
}

std::string Repo::conflictContent(const std::string& currentContent,
                                  const std::string& givenContent) const {
    std::string out = "<<<<<<< HEAD\n";
    out += currentContent;
    if (!currentContent.empty() && currentContent.back() != '\n') {
        out += "\n";
    }
    out += "=======\n";
    out += givenContent;
    if (!givenContent.empty() && givenContent.back() != '\n') {
        out += "\n";
    }
    out += ">>>>>>>\n";
    return out;
}

std::vector<Repo::MergeAction> Repo::planMerge(const std::string& baseId,
                                               const std::string& currentId,
                                               const std::string& givenId,
                                               bool& conflict) const {
    Commit base = objects_.readCommit(baseId);
    Commit current = objects_.readCommit(currentId);
    Commit given = objects_.readCommit(givenId);

    std::set<std::string> paths;
    for (const auto& entry : base.files) paths.insert(entry.first);
    for (const auto& entry : current.files) paths.insert(entry.first);
    for (const auto& entry : given.files) paths.insert(entry.first);

    std::vector<MergeAction> actions;
    for (const auto& path : paths) {
        bool hasBase = base.files.count(path) != 0;
        bool hasCurrent = current.files.count(path) != 0;
        bool hasGiven = given.files.count(path) != 0;
        std::string baseBlob = hasBase ? base.files.at(path) : "";
        std::string currentBlob = hasCurrent ? current.files.at(path) : "";
        std::string givenBlob = hasGiven ? given.files.at(path) : "";
        bool changedCurrent = (hasBase != hasCurrent) ||
                              (hasBase && hasCurrent && baseBlob != currentBlob);
        bool changedGiven = (hasBase != hasGiven) ||
                            (hasBase && hasGiven && baseBlob != givenBlob);

        if (!changedCurrent && !changedGiven) {
            continue;
        }
        if (changedGiven && !changedCurrent) {
            if (!hasGiven) {
                actions.push_back({MergeAction::DELETE, path, "", false});
            } else {
                actions.push_back({MergeAction::WRITE, path, objects_.readBlob(givenBlob), true});
            }
            continue;
        }
        if (changedCurrent && !changedGiven) {
            // 保持当前分支的版本，不覆盖工作文件。
            continue;
        }
        // 两边都改了。
        if (hasCurrent && hasGiven && currentBlob == givenBlob) {
            continue;  // 以相同方式修改
        }
        if (!hasCurrent && !hasGiven) {
            continue;  // 两边都删除了
        }
        conflict = true;
        std::string currentContent = hasCurrent ? objects_.readBlob(currentBlob) : "";
        std::string givenContent = hasGiven ? objects_.readBlob(givenBlob) : "";
        actions.push_back({MergeAction::WRITE, path,
                           conflictContent(currentContent, givenContent), true});
    }
    std::sort(actions.begin(), actions.end(),
              [](const MergeAction& a, const MergeAction& b) { return a.name < b.name; });
    return actions;
}

void Repo::merge(const std::string& branchName) {
    reloadIndex();
    if (!index_.empty()) {
        Utils::exitWithMessage("You have uncommitted changes.");
    }
    if (!refs_.hasBranch(branchName)) {
        Utils::exitWithMessage("A branch with that name does not exist.");
    }
    if (branchName == headBranch()) {
        Utils::exitWithMessage("Cannot merge a branch with itself.");
    }

    std::string currentId = headId();
    std::string givenId = refs_.branchId(branchName);
    std::string baseId = findSplitPoint(currentId, givenId);

    if (baseId == givenId) {
        Utils::exitWithMessage("Given branch is an ancestor of the current branch.");
    }

    Commit current = objects_.readCommit(currentId);
    Commit given = objects_.readCommit(givenId);

    if (baseId == currentId) {
        // 快进：更新当前分支指针并检出给定提交。
        std::vector<std::string> touched;
        for (const auto& entry : given.files) touched.push_back(entry.first);
        for (const auto& entry : current.files) {
            if (given.files.count(entry.first) == 0) touched.push_back(entry.first);
        }
        if (untrackedInTheWay(touched)) {
            Utils::exitWithMessage("There is an untracked file in the way; delete it, or add and commit it first.");
        }
        applySnapshot(given.files, current.files);
        refs_.setBranch(headBranch(), givenId);
        index_.clear();
        std::cout << "Current branch fast-forwarded.\n";
        return;
    }

    bool conflict = false;
    std::vector<MergeAction> actions = planMerge(baseId, currentId, givenId, conflict);
    std::vector<std::string> touched;
    for (const auto& action : actions) {
        touched.push_back(action.name);
    }
    if (untrackedInTheWay(touched)) {
        Utils::exitWithMessage("There is an untracked file in the way; delete it, or add and commit it first.");
    }

    Commit merged;
    merged.time = static_cast<long long>(std::time(nullptr));
    merged.message = "Merged " + branchName + " into " + headBranch() + ".";
    merged.parents.push_back(currentId);
    merged.parents.push_back(givenId);
    merged.files = current.files;

    for (const auto& action : actions) {
        if (action.kind == MergeAction::DELETE) {
            deleteWorkingFile(action.name);
            merged.files.erase(action.name);
        } else {
            writeWorkingFile(action.name, action.content);
            std::string blob = objects_.writeBlob(action.content);
            merged.files[action.name] = blob;
        }
    }

    std::string newId = objects_.writeCommit(merged);
    refs_.setBranch(headBranch(), newId);
    index_.clear();

    if (conflict) {
        std::cout << "Encountered a merge conflict.\n";
    }
}
