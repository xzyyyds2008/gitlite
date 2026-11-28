#ifndef OBJECTS_H
#define OBJECTS_H

#include <map>
#include <string>
#include <vector>

// 一次提交的快照与元信息。
// files: 工作文件名 -> 文件内容 blob 的 id（根目录普通文件，扁平结构）。
struct Commit {
    long long time = 0;
    std::string message;
    std::vector<std::string> parents;
    std::map<std::string, std::string> files;
};

// 对象库：以 SHA-1 为 id 保存 blob 与 commit 对象。
// 存储在 .gitlite/objects/blobs/xx/yyyy 与 .gitlite/objects/commits/xx/yyyy。
class ObjectStore {
public:
    explicit ObjectStore(const std::string& gitliteDir = ".gitlite");

    std::string writeBlob(const std::string& content);
    bool hasBlob(const std::string& id) const;
    std::string readBlob(const std::string& id) const;

    std::string writeCommit(const Commit& commit);
    bool hasCommit(const std::string& id) const;
    Commit readCommit(const std::string& id) const;
    std::vector<std::string> commitIds() const;

    // 供 remote 使用：把本仓库对象复制到另一个对象库（不覆盖已有对象）。
    void copyAllTo(ObjectStore& other) const;

    static std::string serializeCommit(const Commit& commit);
    static Commit parseCommit(const std::string& text);

    const std::string& dir() const { return dir_; }

private:
    std::string dir_;
    std::string blobPath(const std::string& id) const;
    std::string commitPath(const std::string& id) const;
};

#endif // OBJECTS_H
