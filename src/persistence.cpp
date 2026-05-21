#include "persistence.h"
#include "userManager.h"
#include "disk.h"
#include <fstream>
#include <cstring>

static void writeString(std::ofstream& ofs, const std::string& s) {
    int len = static_cast<int>(s.size());
    ofs.write(reinterpret_cast<const char*>(&len), sizeof(int));
    ofs.write(s.c_str(), len);
}

static std::string readString(std::ifstream& ifs) {
    int len = 0;
    ifs.read(reinterpret_cast<char*>(&len), sizeof(int));
    if (len <= 0 || len > 4096) return "";
    std::string s(len, '\0');
    ifs.read(&s[0], len);
    return s;
}

/**
 * @brief 保存用户数据
 * @details 将用户数据保存到文件中，包括用户表、文件表、位图等
 * @param um 用户管理类引用
 * @param disk 磁盘类引用
 * @return 保存结果
 */
int persistSave(UserManager& um, Disk& disk) {
    std::ofstream ofs(DATA_FILE, std::ios::binary); // 二进制写入
    if (!ofs) return -1;

    UserNode** table = um.getTable(); 
    int totalUsers = 0;
    for (int i = 0; i < HASH_SIZE; i++) {
        UserNode* u = table[i];
        while (u) {
            totalUsers++;
            u = u->next;
        }
    }
    ofs.write(reinterpret_cast<const char*>(&totalUsers), sizeof(int));

    for (int i = 0; i < HASH_SIZE; i++) {
        UserNode* u = table[i];
        while (u) {
            writeString(ofs, u->userName);
            writeString(ofs, u->password);

            int fileCount = 0;
            FileNode* f = u->fileList;
            while (f) { fileCount++; f = f->next; }
            ofs.write(reinterpret_cast<const char*>(&fileCount), sizeof(int));

            f = u->fileList;
            while (f) {
                writeString(ofs, f->fileName);
                int ft = static_cast<int>(f->fileType);
                ofs.write(reinterpret_cast<const char*>(&ft), sizeof(int));
                int bc = static_cast<int>(f->blocks.size());
                ofs.write(reinterpret_cast<const char*>(&bc), sizeof(int));
                for (int blk : f->blocks) {
                    ofs.write(reinterpret_cast<const char*>(&blk), sizeof(int));
                }
                ofs.write(reinterpret_cast<const char*>(&f->prot), sizeof(int));
                ofs.write(reinterpret_cast<const char*>(&f->fileSize), sizeof(int));
                f = f->next;
            }
            u = u->next;
        }
    }

    unsigned char* bmp = disk.getBitmap();
    ofs.write(reinterpret_cast<const char*>(bmp), (DISK_BLOCK_COUNT + 7) / 8);

    for (int i = 0; i < DISK_BLOCK_COUNT; i++) {
        if (bmp[i / 8] & (1 << (i % 8))) {
            char* block = disk.getBlock(i);
            ofs.write(block, BLOCK_SIZE);
        }
    }

    return 0;
}

int persistLoad(UserManager& um, Disk& disk) {
    std::ifstream ifs(DATA_FILE, std::ios::binary);
    if (!ifs) return 0;

    int totalUsers;
    if (!ifs.read(reinterpret_cast<char*>(&totalUsers), sizeof(int))) {
        return -1;
    }

    for (int u = 0; u < totalUsers; u++) {
        std::string userName = readString(ifs);
        std::string password = readString(ifs);

        um.registerUser(userName, password);
        UserNode* curUser = um.find(userName);

        int fileCount;
        ifs.read(reinterpret_cast<char*>(&fileCount), sizeof(int));

        for (int f = 0; f < fileCount; f++) {
            std::string fileName = readString(ifs);
            int fileType, blockCount;
            ifs.read(reinterpret_cast<char*>(&fileType), sizeof(int));
            ifs.read(reinterpret_cast<char*>(&blockCount), sizeof(int));

            FileNode* node = new FileNode();
            node->fileName = fileName;
            node->fileType = static_cast<FileType>(fileType);
            for (int b = 0; b < blockCount; b++) {
                int blk;
                ifs.read(reinterpret_cast<char*>(&blk), sizeof(int));
                node->blocks.push_back(blk);
            }
            ifs.read(reinterpret_cast<char*>(&node->prot), sizeof(int));
            ifs.read(reinterpret_cast<char*>(&node->fileSize), sizeof(int));
            node->next = curUser->fileList;
            curUser->fileList = node;
        }
    }

    unsigned char savedBitmap[(DISK_BLOCK_COUNT + 7) / 8];
    ifs.read(reinterpret_cast<char*>(savedBitmap), sizeof(savedBitmap));
    disk.restoreBitmap(savedBitmap);

    for (int i = 0; i < DISK_BLOCK_COUNT; i++) {
        if (savedBitmap[i / 8] & (1 << (i % 8))) {
            char buf[BLOCK_SIZE];
            ifs.read(buf, BLOCK_SIZE);
            disk.writeBlock(i, buf);
        }
    }

    return 0;
}
