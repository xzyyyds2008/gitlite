#ifndef FILE_LIST_H
#define FILE_LIST_H

#include <string>
#include <vector>

// 目录遍历工具：不依赖 dirent 的 d_type（在 /mnt/c 等文件系统上可能不可靠），
// 统一用 stat 判断类型，结果按名字排序。
namespace FileList {
std::vector<std::string> entries(const std::string& dirPath);
std::vector<std::string> files(const std::string& dirPath);
std::vector<std::string> directories(const std::string& dirPath);
}  // namespace FileList

#endif // FILE_LIST_H
