/**
 * @brief 磁盘类的实现
 * @details 实现了磁盘的初始化、块的分配、释放、读写、获取位图等操作
 */
#include "disk.h"
#include <cstring>

/**
 * @brief 磁盘类的构造函数
 * @details 初始化磁盘的块和位图
 */
Disk::Disk() {
    std::memset(blocks, 0, sizeof(blocks));
    std::memset(bitmap, 0, sizeof(bitmap));
}

/**
 * @brief 磁盘类的位图设置函数
 * @details 设置磁盘的位图，将指定块号的位设置为1
 * @param blockNo 要设置的块号
 */
void Disk::bitmapSet(int blockNo) {
    bitmap[blockNo / 8] |= (1 << (blockNo % 8));
}

/**
 * @brief 磁盘类的位图清除函数
 * @details 清除磁盘的位图，将指定块号的位设置为0
 * @param blockNo 要清除的块号
 */
void Disk::bitmapClear(int blockNo) {
    bitmap[blockNo / 8] &= ~(1 << (blockNo % 8));
}

/**
 * @brief 磁盘类的位图测试函数
 * @details 测试磁盘的位图，判断指定块号的位是否为1
 * @param blockNo 要测试的块号
 * @return int 如果指定块号的位为1，则返回1，否则返回0
 */
int Disk::bitmapTest(int blockNo) {
    return bitmap[blockNo / 8] & (1 << (blockNo % 8));
}

/**
 * @brief 磁盘类的块分配函数
 * @details 从磁盘的位图中分配一个未被占用的块号
 * @return int 分配的块号，如果未找到未被占用的块，则返回-1
 */
int Disk::allocBlock() {
    for (int i = 0; i < DISK_BLOCK_COUNT; i++) {
        if (!bitmapTest(i)) {
            bitmapSet(i);
            std::memset(blocks[i], 0, BLOCK_SIZE);
            return i;
        }
    }
    return -1;
}

/**
 * @brief 磁盘类的块释放函数
 * @details 释放磁盘的位图，将指定块号的位设置为0
 * @param blockNo 要释放的块号
 */
void Disk::freeBlock(int blockNo) {
    if (blockNo >= 0 && blockNo < DISK_BLOCK_COUNT) {
        bitmapClear(blockNo);
    }
}

/**
 * @brief 磁盘类的块读取函数
 * @details 从磁盘的块中读取数据
 * @param blockNo 要读取的块号
 * @param buf 读取到的数据缓冲区
 * @return int 如果读取成功，则返回0，否则返回-1
 */
int Disk::readBlock(int blockNo, char* buf) {
    if (blockNo < 0 || blockNo >= DISK_BLOCK_COUNT) return -1;
    std::memcpy(buf, blocks[blockNo], BLOCK_SIZE);
    return 0;
}

/**
 * @brief 磁盘类的块写入函数
 * @details 向磁盘的块中写入数据
 * @param blockNo 要写入的块号
 * @param buf 要写入的数据缓冲区
 * @return int 如果写入成功，则返回0，否则返回-1
 */
int Disk::writeBlock(int blockNo, const char* buf) {
    if (blockNo < 0 || blockNo >= DISK_BLOCK_COUNT) return -1;
    std::memcpy(blocks[blockNo], buf, BLOCK_SIZE);
    return 0;
}

/**
 * @brief 磁盘类的块获取空闲块数量函数
 * @details 获取磁盘的位图中未被占用的块数量
 * @return int 空闲的块数量
 */
int Disk::getFreeBlockCount() {
    int count = 0;
    for (int i = 0; i < DISK_BLOCK_COUNT; i++) {
        if (!bitmapTest(i)) count++;
    }
    return count;
}

/**
 * @brief 磁盘类的块获取位图函数
 * @details 获取磁盘的位图指针
 * @return unsigned char* 磁盘的位图指针
 */
unsigned char* Disk::getBitmap() {
    return bitmap;
}

/**
 * @brief 磁盘类的块获取块函数
 * @details 获取磁盘的块指针
 * @param blockNo 要获取的块号
 * @return char* 磁盘的块指针
 */
char* Disk::getBlock(int blockNo) {
    if (blockNo < 0 || blockNo >= DISK_BLOCK_COUNT) return nullptr;
    return blocks[blockNo];
}

/**
 * @brief 磁盘类的块恢复位图函数
 * @details 从保存的位图中恢复磁盘的位图
 * @param savedBitmap 保存的位图指针
 */
void Disk::restoreBitmap(unsigned char* savedBitmap) {
    std::memcpy(bitmap, savedBitmap, sizeof(bitmap));
}
