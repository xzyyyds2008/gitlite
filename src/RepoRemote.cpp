#include <iostream>
#include <set>
#include <string>

#include "../include/Repo.h"
#include "../include/Utils.h"

std::string Repo::remoteDir(const std::string& remoteName) const {
    if (!refs_.hasRemote(remoteName)) {
        return "";
    }
    return refs_.remotePath(remoteName);
}

void Repo::addRemote(const std::string& name, const std::string& path) {
    if (refs_.hasRemote(name) || refs_.hasBranch(name)) {
        Utils::exitWithMessage("A remote with that name already exists.");
    }
    refs_.setRemote(name, path);
}

void Repo::rmRemote(const std::string& name) {
    if (!refs_.hasRemote(name)) {
        Utils::exitWithMessage("A remote with that name does not exist.");
    }
    refs_.removeRemote(name);
}

void Repo::push(const std::string& remoteName, const std::string& branchName) {
    std::string path = remoteDir(remoteName);
    if (path.empty() || !Utils::isDirectory(path)) {
        Utils::exitWithMessage("Remote directory not found.");
    }
    Refs remoteRefs(path);
    ObjectStore remoteObjects(path);
    std::string localHead = headId();
    if (remoteRefs.hasBranch(branchName)) {
        std::string remoteHead = remoteRefs.branchId(branchName);
        std::set<std::string> reachable = ancestors(localHead);
        if (reachable.count(remoteHead) == 0) {
            Utils::exitWithMessage("Please pull down remote changes before pushing.");
        }
    }
    objects_.copyAllTo(remoteObjects);
    remoteRefs.setBranch(branchName, localHead);
}

void Repo::fetch(const std::string& remoteName, const std::string& branchName) {
    std::string path = remoteDir(remoteName);
    if (path.empty() || !Utils::isDirectory(path)) {
        Utils::exitWithMessage("Remote directory not found.");
    }
    Refs remoteRefs(path);
    if (!remoteRefs.hasBranch(branchName)) {
        Utils::exitWithMessage("That remote does not have that branch.");
    }
    ObjectStore remoteObjects(path);
    remoteObjects.copyAllTo(objects_);
    refs_.setBranch(remoteName + "/" + branchName, remoteRefs.branchId(branchName));
}

void Repo::pull(const std::string& remoteName, const std::string& branchName) {
    fetch(remoteName, branchName);
    merge(remoteName + "/" + branchName);
}
