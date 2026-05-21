/**
 * @brief 用户管理类实现
 * @details 实现了用户管理类的接口，包括用户注册、登录、注销、列出所有用户等操作
 */

#include "userManager.h"
#include <cstring>

/**
 * @brief 用户管理类构造函数
 * @details 初始化用户表和当前用户为nullptr
 */
UserManager::UserManager() {
    std::memset(userTable, 0, sizeof(userTable));
    currentUser = nullptr;
}

/**
 * @brief 哈希函数
 * @details 对用户名进行哈希处理，返回哈希值
 * @param name 用户名
 * @return 哈希值
 */
unsigned int UserManager::hashFunc(const std::string& name) {
    unsigned int hash = 0;
    for (char c : name) {
        hash = hash * 131 + static_cast<unsigned char>(c);
    }
    return hash % HASH_SIZE;
}

/**
 * @brief 查找用户
 * @details 根据用户名查找用户节点
 * @param userName 用户名
 * @return 用户节点指针，若未找到则返回nullptr
 */
UserNode* UserManager::find(const std::string& userName) {
    unsigned int idx = hashFunc(userName);
    UserNode* p = userTable[idx];
    while (p) {
        if (p->userName == userName) {
            return p;
        }
        p = p->next;
    }
    return nullptr;
}

/**
 * @brief 注册用户
 * @details 根据用户名和密码注册用户，若用户名已存在则返回false
 * @param userName 用户名
 * @param password 密码
 * @return 是否注册成功
 */
bool UserManager::registerUser(const std::string& userName, const std::string& password) {
    if (find(userName)) return false;
    UserNode* node = new UserNode();
    node->userName = userName;
    node->password = password;
    node->fileList = nullptr;
    unsigned int idx = hashFunc(userName);
    node->next = userTable[idx];
    userTable[idx] = node;
    return true;
}

/**
 * @brief 登录用户
 * @details 根据用户名和密码登录用户，若用户名不存在或密码错误则返回-1，若登录成功则返回0
 * @param userName 用户名
 * @param password 密码
 * @return 登录结果
 */
int UserManager::login(const std::string& userName, const std::string& password) {
    UserNode* u = find(userName);
    if (!u) return -1;
    if (u->password != password) return -2;
    currentUser = u;
    return 0;
}

/**
 * @brief 列出所有用户
 * @details 遍历用户表，将所有用户的用户名添加到向量中
 * @return 所有用户的用户名向量
 */
std::vector<std::string> UserManager::listUsers() {
    std::vector<std::string> result;
    for (int i = 0; i < HASH_SIZE; i++) {
        UserNode* p = userTable[i];
        while (p) {
            result.push_back(p->userName);
            p = p->next;
        }
    }
    return result;
}

/**
 * @brief 注销用户
 * @details 将当前用户设置为nullptr
 */
void UserManager::logout() {
    currentUser = nullptr;
}

/**
 * @brief 获取当前用户
 * @details 返回当前登录的用户节点指针，若未登录则返回nullptr
 * @return 当前登录的用户节点指针，若未登录则返回nullptr
 */
UserNode* UserManager::getCurrent() {
    return currentUser;
}

UserNode** UserManager::getTable() {
    return userTable;
}
