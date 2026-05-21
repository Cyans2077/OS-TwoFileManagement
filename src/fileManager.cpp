#include "fileManager.h"
#include "disk.h"
#include <cstring>


/**
 * @brief 文件管理类的实现
 * @details 实现了文件的查找、创建、删除、获取类型等操作
 */
extern Disk gDisk;

/**
 * @brief 文件管理类的查找文件函数
 * @details 查找用户文件列表中是否存在指定文件名的文件
 * @param user 用户节点指针
 * @param fileName 文件名
 * @return FileNode* 如果找到，则返回文件节点指针，否则返回nullptr
 */
FileNode* FileManager::find(UserNode* user, const std::string& fileName) {
    FileNode* p = user->fileList;
    while (p) {
        if (p->fileName == fileName) {
            return p;
        }
        p = p->next;
    }
    return nullptr;
}

/**
 * @brief 文件管理类的创建文件函数
 * @details 创建用户文件列表中不存在的文件， 头插
 * @param user 用户节点指针
 * @param fileName 文件名
 * @param prot 保护位
 * @return int 如果创建成功，则返回0，否则返回-1
 */
int FileManager::create(UserNode* user, const std::string& fileName, int prot) {
    if (find(user, fileName)) return -1;
    FileNode* node = new FileNode();
    node->fileName = fileName;
    node->fileType = getType(fileName);
    node->prot = prot;
    node->fileSize = 0;
    node->next = user->fileList;
    user->fileList = node;
    return 0;
}

/**
 * @brief 文件管理类的删除文件函数
 * @details 删除用户文件列表中指定文件名的文件
 * @param user 用户节点指针
 * @param fileName 文件名
 * @return int 如果删除成功，则返回0，否则返回-1
 */
int FileManager::removeFile(UserNode* user, const std::string& fileName) {
    FileNode* prev = nullptr;
    FileNode* p = user->fileList;
    while (p) {
        if (p->fileName == fileName) {
            for (int blk : p->blocks) {
                gDisk.freeBlock(blk);
            }
            if (prev) {
                prev->next = p->next;
            } else {
                user->fileList = p->next;
            }
            delete p;
            return 0;
        }
        prev = p;
        p = p->next;
    }
    return -1;
}

/**
 * @brief 文件管理类的获取文件类型函数
 * @details 根据文件名的后缀名判断文件的类型
 * @param fileName 文件名
 * @return FileType 文件类型
 */
FileType FileManager::getType(const std::string& fileName) {
    auto dotPos = fileName.rfind('.');
    if (dotPos == std::string::npos) return FileType::UNKNOWN;
    std::string ext = fileName.substr(dotPos);
    if (ext == ".c" || ext == ".cpp" || ext == ".py" ||
        ext == ".java" || ext == ".h" || ext == ".hpp" ||
        ext == ".js" || ext == ".ts") {
        return FileType::CODE;
    }
    if (ext == ".txt" || ext == ".md" || ext == ".log" ||
        ext == ".csv" || ext == ".json" || ext == ".xml") {
        return FileType::TEXT;
    }
    if (ext == ".bmp" || ext == ".jpg" || ext == ".jpeg" ||
        ext == ".png" || ext == ".gif") {
        return FileType::IMAGE;
    }
    return FileType::UNKNOWN;
}

/**
 * @brief 文件管理类的文件类型转换为字符串函数
 * @details 将文件类型枚举转换对应的字符串
 * @param type 文件类型
 * @return std::string 文件类型字符串
 */
std::string FileManager::typeToStr(FileType type) {
    switch (type) {
        case FileType::CODE:  return "CODE";
        case FileType::TEXT:  return "TEXT";
        case FileType::IMAGE: return "IMAGE";
        default:              return "UNKNOWN";
    }
}

/**
 * @brief 文件管理类的保护位转换为字符串函数
 * @details 将保护位整数转换对应的字符串
 * @param prot 保护位
 * @return std::string 保护位字符串
 */
std::string FileManager::protToStr(int prot) {
    std::string s;
    s += (prot & 4) ? 'r' : '-';
    s += (prot & 2) ? 'w' : '-';
    s += (prot & 1) ? 'x' : '-';
    return s;
}
