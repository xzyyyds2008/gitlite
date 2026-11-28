#ifndef REPO_H
#define REPO_H

#include <map>
#include <set>
#include <string>
#include <vector>

#include "Commit.h"
#include "IgnoreRules.h"
#include "Index.h"
#include "Objects.h"
#include "Refs.h"

// 仓库门面：所有命令的实现入口。
// 每个命令执行时重新加载持久化状态，命令之间不共享内存状态。
class Repo {
public:
    Repo();

    // Subtask 1
    void init();
    void add(const std::string& filename);
    void commit(const std::string& message);
    void rm(const std::string& filename);

    // Subtask 2
    void log();
    void globalLog();
    void listTags();
    void tag(const std::string& name);
    void tag(const std::string& name, const std::string& revision);

    // Subtask 3
    void status();
    void branch(const std::string& name);
    void rmBranch(const std::string& name);

    // Subtask 4
    void checkoutBranch(const std::string& name);
    void checkoutFile(const std::string& filename);
    void checkoutFileInCommit(const std::string& revision, const std::string& filename);
    void reset(const std::string& revision);

    // Subtask 5
    void merge(const std::string& branchName);

    // Bonus-1: remote
    void addRemote(const std::string& name, const std::string& path);
    void rmRemote(const std::string& name);
    void push(const std::string& remoteName, const std::string& branchName);
    void fetch(const std::string& remoteName, const std::string& branchName);
    void pull(const std::string& remoteName, const std::string& branchName);

    // Bonus-2: diff / show
    void diff();
    void diffWithCommit(const std::string& revision);
    void diffBetween(const std::string& rev1, const std::string& rev2);
    void show();
    void show(const std::string& revision);

private:
    struct MergeAction {
        enum Kind { WRITE, DELETE } kind;
        std::string name;
        std::string content;
        bool staged;
    };

    std::string dir_;
    ObjectStore objects_;
    Refs refs_;
    Index index_;
    IgnoreRules ignore_;

    // ---- 通用状态 ----
    void reloadIndex();
    void saveIndex();
    std::string headBranch() const;
    std::string headId() const;
    Commit headCommit() const;
    std::string resolveRevision(const std::string& revision) const;
    bool isIgnored(const std::string& filename) const;

    // ---- 工作目录 ----
    bool workingFileExists(const std::string& filename) const;
    std::string readWorkingFile(const std::string& filename) const;
    void writeWorkingFile(const std::string& filename, const std::string& content) const;
    void deleteWorkingFile(const std::string& filename) const;
    std::vector<std::string> rootFiles() const;

    // ---- 提交图 ----
    std::set<std::string> ancestors(const std::string& commitId) const;
    std::string findSplitPoint(const std::string& current, const std::string& given) const;

    // ---- 检出 ----
    bool untrackedInTheWay(const std::vector<std::string>& paths) const;
    void applySnapshot(const std::map<std::string, std::string>& targetFiles,
                       const std::map<std::string, std::string>& currentFiles) const;
    void writeSnapshotFile(const std::string& filename, const std::string& blobId) const;

    // ---- 输出 ----
    std::string formatDate(long long timestamp) const;
    void printLogEntry(const std::string& commitId) const;

    // ---- merge ----
    std::vector<MergeAction> planMerge(const std::string& baseId,
                                       const std::string& currentId,
                                       const std::string& givenId,
                                       bool& conflict) const;
    std::string conflictContent(const std::string& currentContent,
                                const std::string& givenContent) const;

    // ---- diff / show ----
    void printDiff(const std::map<std::string, std::string>& oldFiles,
                   const std::map<std::string, std::string>& newFiles) const;
    std::string diffText(const std::string& name, const std::string& oldContent,
                         const std::string& newContent, bool oldExists,
                         bool newExists) const;

    // ---- remote ----
    std::string remoteDir(const std::string& remoteName) const;
};

#endif // REPO_H
