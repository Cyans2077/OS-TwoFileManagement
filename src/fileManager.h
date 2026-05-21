/**
 * @brief 文件管理类
 * @details 定义了文件管理的类，包括文件的查找、创建、删除、获取类型等操作
 */
#ifndef FILE_MANAGER_H
#define FILE_MANAGER_H
#include "common.h"

class FileManager {
public:
    static FileNode* find(UserNode* user, const std::string& fileName);
    static int create(UserNode* user, const std::string& fileName, int prot);
    static int removeFile(UserNode* user, const std::string& fileName);
    static FileType getType(const std::string& fileName);
    static std::string typeToStr(FileType type);
    static std::string protToStr(int prot);
};

#endif
