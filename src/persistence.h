/**
 * @brief 持久化类
 * @details 定义了持久化类的接口，包括用户数据的保存和加载
 */
#ifndef PERSISTENCE_H
#define PERSISTENCE_H
#include "common.h"

class Disk;
class UserManager;

int persistSave(UserManager& um, Disk& disk);
int persistLoad(UserManager& um, Disk& disk);

#endif
