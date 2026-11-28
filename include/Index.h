#ifndef INDEX_H
#define INDEX_H

#include <map>
#include <set>
#include <string>

// 暂存区：待添加（文件名 -> blob id）与待删除（文件名集合）。
// 持久化在 .gitlite/index，按文件名有序写出，保证多次运行可复现。
class Index {
public:
    explicit Index(const std::string& gitliteDir = ".gitlite");

    void load();
    void save() const;
    void clear();

    bool hasStagedAdd(const std::string& name) const;
    bool hasStagedDelete(const std::string& name) const;
    std::string stagedBlob(const std::string& name) const;
    bool empty() const { return adds_.empty() && deletes_.empty(); }

    void stageAdd(const std::string& name, const std::string& blob);
    void unstageAdd(const std::string& name);
    void stageDelete(const std::string& name);
    void unstageDelete(const std::string& name);

    const std::map<std::string, std::string>& additions() const { return adds_; }
    const std::set<std::string>& deletions() const { return deletes_; }

private:
    std::string dir_;
    std::map<std::string, std::string> adds_;
    std::set<std::string> deletes_;
};

#endif // INDEX_H
