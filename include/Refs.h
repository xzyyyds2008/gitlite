#ifndef REFS_H
#define REFS_H

#include <map>
#include <string>

// 引用存储：HEAD、本地分支（含远程跟踪分支）、标签与远程仓库地址。
// 分支：.gitlite/refs/heads/<name>            内容为提交 id
// 标签：.gitlite/refs/tags/<name>             内容为提交 id
// 远程：.gitlite/remotes/<name>               内容为远程 .gitlite 路径
// 远程跟踪分支与普通分支共用 refs/heads 命名空间，形如 origin/master。
class Refs {
public:
    explicit Refs(const std::string& gitliteDir = ".gitlite");

    std::string currentBranch() const;
    void setCurrentBranch(const std::string& branch);

    std::map<std::string, std::string> allBranches() const;
    bool hasBranch(const std::string& name) const;
    std::string branchId(const std::string& name) const;
    void setBranch(const std::string& name, const std::string& id);
    void removeBranch(const std::string& name);

    std::map<std::string, std::string> allTags() const;
    bool hasTag(const std::string& name) const;
    std::string tagId(const std::string& name) const;
    void setTag(const std::string& name, const std::string& id);

    std::map<std::string, std::string> allRemotes() const;
    bool hasRemote(const std::string& name) const;
    std::string remotePath(const std::string& name) const;
    void setRemote(const std::string& name, const std::string& path);
    void removeRemote(const std::string& name);

private:
    std::string dir_;
    std::string headPath() const;
    void collect(const std::string& base, const std::string& prefix,
                 std::map<std::string, std::string>& out) const;
};

#endif // REFS_H
