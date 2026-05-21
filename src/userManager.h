/**
 * @brief 用户管理类
 * @details 定义了用户管理类的接口，包括用户注册、登录、注销、列出所有用户等操作
 */
#ifndef USER_MANAGER_H
#define USER_MANAGER_H
#include "common.h"

class UserManager {
public:
    UserManager();

    // 哈希
    static unsigned int hashFunc(const std::string& name);

    // 查找用户
    UserNode* find(const std::string& userName);

    // 注册用户
    bool registerUser(const std::string& userName, const std::string& password);
    
    // 登录用户
    int login(const std::string& userName, const std::string& password);
    
    // 注销用户
    void logout();
    
    // 列出所有用户
    std::vector<std::string> listUsers();
    
    // 获取当前用户
    UserNode* getCurrent();
    
    // 获取用户表
    UserNode** getTable();

private:
    UserNode* userTable[HASH_SIZE];
    UserNode* currentUser;
};

#endif
