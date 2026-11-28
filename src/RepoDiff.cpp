#include <algorithm>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "../include/Repo.h"
#include "../include/Utils.h"

namespace {

struct DiffLine {
    std::string text;
    bool hasNewline;
};

struct DiffOp {
    char type;  // 'c' 上下文, '-' 删除, '+' 新增
    int oldIndex;
    int newIndex;
};

std::vector<DiffLine> splitLines(const std::string& content) {
    std::vector<DiffLine> lines;
    std::string current;
    for (char ch : content) {
        if (ch == '\n') {
            lines.push_back({current, true});
            current.clear();
        } else {
            current.push_back(ch);
        }
    }
    if (!current.empty()) {
        lines.push_back({current, false});
    }
    return lines;
}

// 按完整行求最长公共子序列，生成编辑序列。
// 删除旧行与新增新行能得到相同长度时优先删除旧行。
std::vector<DiffOp> buildOps(const std::vector<DiffLine>& oldLines,
                             const std::vector<DiffLine>& newLines) {
    size_t n = oldLines.size();
    size_t m = newLines.size();
    std::vector<DiffOp> ops;
    const size_t limit = 2000;
    if (n == 0 && m == 0) {
        return ops;
    }
    if (n * m > 4000000 || n > limit || m > limit) {
        for (size_t i = 0; i < n; ++i) ops.push_back({'-', static_cast<int>(i), -1});
        for (size_t j = 0; j < m; ++j) ops.push_back({'+', -1, static_cast<int>(j)});
        return ops;
    }
    std::vector<std::vector<int>> dp(n + 1, std::vector<int>(m + 1, 0));
    for (size_t i = n; i-- > 0;) {
        for (size_t j = m; j-- > 0;) {
            if (oldLines[i].text == newLines[j].text) {
                dp[i][j] = dp[i + 1][j + 1] + 1;
            } else {
                dp[i][j] = std::max(dp[i + 1][j], dp[i][j + 1]);
            }
        }
    }
    size_t i = 0;
    size_t j = 0;
    while (i < n && j < m) {
        if (oldLines[i].text == newLines[j].text && dp[i][j] == dp[i + 1][j + 1] + 1) {
            ops.push_back({'c', static_cast<int>(i), static_cast<int>(j)});
            ++i;
            ++j;
        } else if (dp[i + 1][j] >= dp[i][j + 1]) {
            ops.push_back({'-', static_cast<int>(i), -1});
            ++i;
        } else {
            ops.push_back({'+', -1, static_cast<int>(j)});
            ++j;
        }
    }
    while (i < n) {
        ops.push_back({'-', static_cast<int>(i), -1});
        ++i;
    }
    while (j < m) {
        ops.push_back({'+', -1, static_cast<int>(j)});
        ++j;
    }
    return ops;
}

}  // namespace

std::string Repo::diffText(const std::string& name, const std::string& oldContent,
                           const std::string& newContent, bool oldExists,
                           bool newExists) const {
    std::vector<DiffLine> oldLines = oldExists ? splitLines(oldContent) : std::vector<DiffLine>();
    std::vector<DiffLine> newLines = newExists ? splitLines(newContent) : std::vector<DiffLine>();
    std::vector<DiffOp> ops = buildOps(oldLines, newLines);

    // 为每个操作标出对应的旧/新行号（1 起）。
    std::vector<int> oldNumbers(ops.size(), 0);
    std::vector<int> newNumbers(ops.size(), 0);
    int oldLine = 1;
    int newLine = 1;
    for (size_t k = 0; k < ops.size(); ++k) {
        if (ops[k].type != '+') {
            oldNumbers[k] = oldLine++;
        }
        if (ops[k].type != '-') {
            newNumbers[k] = newLine++;
        }
    }

    std::vector<size_t> changes;
    for (size_t k = 0; k < ops.size(); ++k) {
        if (ops[k].type != 'c') {
            changes.push_back(k);
        }
    }

    std::ostringstream out;
    out << "diff --gitlite a/" << name << " b/" << name << "\n";
    out << "--- " << (oldExists ? "a/" + name : "/dev/null") << "\n";
    out << "+++ " << (newExists ? "b/" + name : "/dev/null") << "\n";
    if (changes.empty()) {
        return out.str();
    }

    size_t index = 0;
    while (index < changes.size()) {
        size_t first = changes[index];
        size_t last = first;
        size_t inner = index + 1;
        while (inner < changes.size() && changes[inner] - last <= 7) {
            last = changes[inner];
            ++inner;
        }
        size_t begin = first >= 3 ? first - 3 : 0;
        size_t end = std::min(ops.size(), last + 4);

        int oldCount = 0;
        int newCount = 0;
        int oldStart = 0;
        int newStart = 0;
        for (size_t k = begin; k < end; ++k) {
            if (ops[k].type != '+') {
                ++oldCount;
                if (oldStart == 0) {
                    oldStart = oldNumbers[k];
                }
            }
            if (ops[k].type != '-') {
                ++newCount;
                if (newStart == 0) {
                    newStart = newNumbers[k];
                }
            }
        }
        out << "@@ -" << oldStart << "," << oldCount
            << " +" << newStart << "," << newCount << " @@\n";

        for (size_t k = begin; k < end; ++k) {
            const DiffOp& op = ops[k];
            bool oldNoNewline = false;
            bool newNoNewline = false;
            if (op.type != '+' && op.oldIndex >= 0) {
                const DiffLine& line = oldLines[op.oldIndex];
                oldNoNewline = !line.hasNewline && static_cast<size_t>(op.oldIndex) + 1 == oldLines.size();
            }
            if (op.type != '-' && op.newIndex >= 0) {
                const DiffLine& line = newLines[op.newIndex];
                newNoNewline = !line.hasNewline && static_cast<size_t>(op.newIndex) + 1 == newLines.size();
            }
            char prefix = op.type == 'c' ? ' ' : op.type;
            std::string text = op.type == '+' ? newLines[op.newIndex].text
                                              : oldLines[op.oldIndex].text;
            if (op.type == 'c') {
                text = newLines[op.newIndex].text;
            }
            out << prefix << text << "\n";
            if (oldNoNewline || newNoNewline) {
                out << "\\ No newline at end of file\n";
            }
        }
        index = inner;
    }
    return out.str();
}

void Repo::printDiff(const std::map<std::string, std::string>& oldFiles,
                     const std::map<std::string, std::string>& newFiles) const {
    std::set<std::string> names;
    for (const auto& entry : oldFiles) names.insert(entry.first);
    for (const auto& entry : newFiles) names.insert(entry.first);
    for (const auto& name : names) {
        auto oldIt = oldFiles.find(name);
        auto newIt = newFiles.find(name);
        bool oldExists = oldIt != oldFiles.end();
        bool newExists = newIt != newFiles.end();
        if (!oldExists && !newExists) {
            continue;
        }
        if (oldExists && newExists && oldIt->second == newIt->second) {
            continue;
        }
        std::string oldContent = oldExists ? oldIt->second : "";
        std::string newContent = newExists ? newIt->second : "";
        std::cout << diffText(name, oldContent, newContent, oldExists, newExists);
    }
}

void Repo::diff() {
    Commit head = headCommit();
    std::map<std::string, std::string> oldFiles;
    for (const auto& entry : head.files) {
        oldFiles[entry.first] = objects_.readBlob(entry.second);
    }
    std::map<std::string, std::string> newFiles;
    for (const auto& entry : head.files) {
        if (workingFileExists(entry.first)) {
            newFiles[entry.first] = readWorkingFile(entry.first);
        }
    }
    printDiff(oldFiles, newFiles);
}

void Repo::diffWithCommit(const std::string& revision) {
    std::string id = resolveRevision(revision);
    Commit commit = objects_.readCommit(id);
    std::map<std::string, std::string> oldFiles;
    for (const auto& entry : commit.files) {
        oldFiles[entry.first] = objects_.readBlob(entry.second);
    }
    std::map<std::string, std::string> newFiles;
    for (const auto& entry : commit.files) {
        if (workingFileExists(entry.first)) {
            newFiles[entry.first] = readWorkingFile(entry.first);
        }
    }
    printDiff(oldFiles, newFiles);
}

void Repo::diffBetween(const std::string& rev1, const std::string& rev2) {
    std::string id1 = resolveRevision(rev1);
    std::string id2 = resolveRevision(rev2);
    Commit first = objects_.readCommit(id1);
    Commit second = objects_.readCommit(id2);
    std::map<std::string, std::string> oldFiles;
    for (const auto& entry : first.files) {
        oldFiles[entry.first] = objects_.readBlob(entry.second);
    }
    std::map<std::string, std::string> newFiles;
    for (const auto& entry : second.files) {
        newFiles[entry.first] = objects_.readBlob(entry.second);
    }
    printDiff(oldFiles, newFiles);
}

void Repo::show() {
    std::string id = headId();
    Commit commit = objects_.readCommit(id);
    printLogEntry(id);
    std::map<std::string, std::string> oldFiles;
    if (!commit.parents.empty()) {
        Commit parent = objects_.readCommit(commit.parents[0]);
        for (const auto& entry : parent.files) {
            oldFiles[entry.first] = objects_.readBlob(entry.second);
        }
    }
    std::map<std::string, std::string> newFiles;
    for (const auto& entry : commit.files) {
        newFiles[entry.first] = objects_.readBlob(entry.second);
    }
    printDiff(oldFiles, newFiles);
}

void Repo::show(const std::string& revision) {
    std::string id = resolveRevision(revision);
    Commit commit = objects_.readCommit(id);
    printLogEntry(id);
    std::map<std::string, std::string> oldFiles;
    if (!commit.parents.empty()) {
        Commit parent = objects_.readCommit(commit.parents[0]);
        for (const auto& entry : parent.files) {
            oldFiles[entry.first] = objects_.readBlob(entry.second);
        }
    }
    std::map<std::string, std::string> newFiles;
    for (const auto& entry : commit.files) {
        newFiles[entry.first] = objects_.readBlob(entry.second);
    }
    printDiff(oldFiles, newFiles);
}
