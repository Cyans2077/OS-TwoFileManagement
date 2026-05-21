/**
 * @brief 磁盘类
 * @details 定义了磁盘的类，包括磁盘的初始化、块的分配、释放、读写、获取位图等操作
 * @note 磁盘类的实现中，使用了位图来表示磁盘的块是否被占用
 */

#ifndef DISK_H
#define DISK_H
#include "common.h"

class Disk {
public:
    Disk();
    int allocBlock();
    void freeBlock(int blockNo);
    int readBlock(int blockNo, char* buf);
    int writeBlock(int blockNo, const char* buf);
    int getFreeBlockCount();
    unsigned char* getBitmap();
    char* getBlock(int blockNo);
    void restoreBitmap(unsigned char* savedBitmap);

private:
    char blocks[DISK_BLOCK_COUNT][BLOCK_SIZE];
    unsigned char bitmap[(DISK_BLOCK_COUNT + 7) / 8];

    void bitmapSet(int blockNo);
    void bitmapClear(int blockNo);
    int bitmapTest(int blockNo);
};

#endif
