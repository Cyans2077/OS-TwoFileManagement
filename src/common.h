/**
 * @brief 公共头文件
 * @details 定义了公共的常量、枚举、结构体等
 */

#ifndef COMMON_H
#define COMMON_H

#include <string>
#include <vector>

constexpr int DISK_BLOCK_COUNT   = 1024;
constexpr int BLOCK_SIZE         = 512;
constexpr int HASH_SIZE          = 101;
constexpr const char* DATA_FILE  = "fs.dat";

/**
 * @brief 文件类型枚举
 * @details 定义了文件的类型，包括代码、文本、图片、未知
 */
enum class FileType { CODE, TEXT, IMAGE, UNKNOWN };

/**
 * @brief 文件节点结构体
 * @details 定义了文件节点的结构，包括文件名、文件类型、占用的块号、保护位、文件大小、下一个节点指针
 */
struct FileNode {
    std::string fileName;
    FileType fileType;
    std::vector<int> blocks;
    int prot;
    int fileSize;
    FileNode* next;

    /**
     * @brief 构造函数
     * @details 初始化文件节点的默认值
     */
    FileNode() : fileType(FileType::UNKNOWN), prot(0), fileSize(0), next(nullptr) {}
};

/**
 * @brief 用户节点结构体
 * @details 定义了用户节点的结构，包括用户名、密码、文件列表指针、下一个节点指针
 */
struct UserNode {
    std::string userName;
    std::string password;
    FileNode* fileList;
    UserNode* next;

    /**
     * @brief 构造函数
     * @details 初始化用户节点的默认值
     */ 
    UserNode() : fileList(nullptr), next(nullptr) {}
};

#endif
