#ifndef IGNORE_RULES_H
#define IGNORE_RULES_H

#include <string>
#include <utility>
#include <vector>

// .gitliteignore 解析器。
// 语法：空行跳过；# 开头为注释；! 开头为反选；/ 开头只影响根目录匹配；
// * 匹配任意长度序列，? 匹配单个字符，\ 转义下一个字符；
// 多条规则匹配同一文件时，以最后一条匹配的规则为准。
class IgnoreRules {
public:
    // 从工作目录根部的 .gitliteignore 读取当前规则（文件不存在时规则为空）。
    void load(const std::string& path = ".gitliteignore");

    // 文件名是否被忽略（只看规则，不看文件是否被跟踪）。
    bool ignored(const std::string& name) const;

    bool empty() const { return rules_.empty(); }

private:
    std::vector<std::pair<bool, std::string>> rules_;  // (是否反选, 模式)

    static bool globMatch(const std::string& pattern, const std::string& name);
};

#endif // IGNORE_RULES_H
