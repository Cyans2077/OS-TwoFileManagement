#include "common.h"
#include "disk.h"
#include "userManager.h"
#include "fileManager.h"
#include "persistence.h"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>
#include <cstdlib>
#include <cstring>
#include <cctype>
#include <fstream>
#include <termios.h>
#include <unistd.h>
#include <sys/wait.h>

Disk gDisk;
UserManager gUm;

static const char* CLR = "\033[36m";
static const char* RST = "\033[0m";

static std::string toLower(const std::string& s) {
    std::string r;
    for (char c : s) r += std::tolower(static_cast<unsigned char>(c));
    return r;
}

/**
 * @brief 对输入字符串进行分词
 * @details 将输入字符串按空格分隔，将每个分隔后的字符串添加到向量中
 * @param input 输入字符串
 * @return std::vector<std::string> 分词后的字符串向量
 */
static std::vector<std::string> tokenize(const std::string& input) {
    std::vector<std::string> tokens;
    std::istringstream iss(input);
    std::string token;
    while (iss >> token) {
        tokens.push_back(token);
    }
    return tokens;
}

/**
 * @brief 读取用户输入的密码
 * @details 从标准输入读取用户输入的密码，不显示在屏幕上
 * @return std::string 用户输入的密码
 */
static std::string readPassword() {
    struct termios oldt, newt;   // 保存旧的终端属性
    tcgetattr(STDIN_FILENO, &oldt); // 获取当前终端属性
    newt = oldt;
    newt.c_lflag &= ~ECHO;
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);
    std::string password;
    std::getline(std::cin, password);
    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    std::cout << std::endl;
    return password;
}

static bool hasGedit() {
    return system("command -v gedit > /dev/null 2>&1") == 0;
}

/**
 * @brief 导出文件到临时文件
 * @details 将文件内容导出到临时文件中，文件名格式为 osfs_文件名_XXXXXX
 * @param f 文件节点指针
 * @param tmpPath 临时文件路径
 * @return 导出结果
 */
static int exportFileToTemp(FileNode* f, std::string& tmpPath) {
    tmpPath = "/tmp/osfs_" + f->fileName + "_XXXXXX";
    char* cpath = strdup(tmpPath.c_str()); // 复制临时文件路径到新分配的内存中
    int fd = mkstemp(cpath); // 创建临时文件
    tmpPath = cpath; // 更新临时文件路径
    free(cpath); // 释放新分配的内存
    if (fd == -1) return -1;
    if (f->fileSize > 0) { // 如果文件大小大于0
        for (int blk : f->blocks) { // 遍历文件的所有块
            char buf[BLOCK_SIZE]; // 读取块内容
            gDisk.readBlock(blk, buf); // 读取块内容
            write(fd, buf, BLOCK_SIZE); // 写入块内容到临时文件
        } 
        ftruncate(fd, f->fileSize); // 截断临时文件到文件大小
    }
    close(fd);
    return 0;
}

/**
 * @brief 导入临时文件到文件
 * @details 将临时文件内容导入到文件中
 * @param f 文件节点指针
 * @param tmpPath 临时文件路径
 * @return 导入结果
 */
static int importTempToFile(FileNode* f, const std::string& tmpPath) {
    std::ifstream ifs(tmpPath, std::ios::binary | std::ios::ate); // 二进制读取，定位到文件末尾
    if (!ifs) return -1;
    int size = static_cast<int>(ifs.tellg()); // 获取文件大小
    ifs.seekg(0); // 定位到文件开头
    std::string content(size, '\0'); // 读取文件内容
    ifs.read(&content[0], size); // 读取文件内容
    ifs.close(); // 关闭文件流

    for (int blk : f->blocks) {
        gDisk.freeBlock(blk);
    }
    f->blocks.clear(); // 清空文件的所有块
    f->fileSize = 0;

    size_t offset = 0;
    while (offset < content.size()) {
        int blk = gDisk.allocBlock();
        if (blk == -1) break;
        f->blocks.push_back(blk);
        char buf[BLOCK_SIZE];
        std::memset(buf, 0, BLOCK_SIZE);
        size_t toCopy = content.size() - offset;
        if (toCopy > BLOCK_SIZE) toCopy = BLOCK_SIZE;
        std::memcpy(buf, content.c_str() + offset, toCopy);
        gDisk.writeBlock(blk, buf);
        offset += toCopy;
    } 
    f->fileSize = static_cast<int>(content.size());
    return 0;
}

static void printHelp() {
    UserNode* cur = gUm.getCurrent();
    if (cur == nullptr) {
        std::cout << "register <user>         Register a new user" << std::endl;
        std::cout << "login    <user>         Login to user directory" << std::endl;
        std::cout << "users                   List all registered users" << std::endl;
        std::cout << "help                    Show this help" << std::endl;
        std::cout << "exit                    Save and exit" << std::endl;
    } else {
        std::cout << "exit                    Return to login screen" << std::endl;
        std::cout << "users                   List all registered users" << std::endl;
        std::cout << "dir                     List files in current directory" << std::endl;
        std::cout << "create  <name> [prot]   Create a file (prot: 0-7, default 6)" << std::endl;
        std::cout << "delete  <name>          Delete a file" << std::endl;
        std::cout << "open    <name>          Open file read-only via gedit" << std::endl;
        std::cout << "write   <name>          Open file for editing via gedit" << std::endl;
        std::cout << "read    <name>          Display file content in terminal" << std::endl;
        std::cout << "help                    Show this help" << std::endl;
    }
}

static void cmdLogin(const std::vector<std::string>& tokens) {
    if (tokens.size() < 2) {
        std::cout << "Usage: login <username>" << std::endl;
        return;
    }
    if (!gUm.find(tokens[1])) {
        std::cout << "User not found: " << tokens[1] << std::endl;
        return;
    }
    std::cout << "Password: " << std::flush;
    std::string pass = readPassword();
    int ret = gUm.login(tokens[1], pass);
    if (ret == -2) {
        std::cout << "Incorrect password." << std::endl;
    } else {
        std::cout << "Welcome, " << tokens[1] << std::endl;
    }
}

static void cmdRegister(const std::vector<std::string>& tokens) {
    if (tokens.size() < 2) {
        std::cout << "Usage: register <username>" << std::endl;
        return;
    }
    if (gUm.find(tokens[1])) {
        std::cout << "User already exists: " << tokens[1] << std::endl;
        return;
    }
    std::cout << "Password: " << std::flush;
    std::string pass = readPassword();
    std::cout << "Confirm:   " << std::flush;
    std::string confirm = readPassword();
    if (pass != confirm) {
        std::cout << "Passwords do not match." << std::endl;
        return;
    }
    gUm.registerUser(tokens[1], pass);
    std::cout << "User registered: " << tokens[1] << std::endl;
}

static void cmdUsers() {
    auto users = gUm.listUsers();
    if (users.empty()) {
        std::cout << "No users registered." << std::endl;
    } else {
        for (const auto& u : users) {
            std::cout << u << std::endl;
        }
    }
}

static void cmdDir() {
    UserNode* u = gUm.getCurrent();
    FileNode* f = u->fileList;
    if (!f) {
        std::cout << "(empty)" << std::endl;
        return;
    }
    std::cout << std::left << std::setw(24) << "FileName"
              << std::setw(16) << "PhysicalAddr"
              << std::setw(8)  << "Prot"
              << std::setw(10) << "Length"
              << std::setw(8)  << "Type" << std::endl;
    while (f) {
        std::string addrStr;
        for (size_t i = 0; i < f->blocks.size(); i++) {
            if (i > 0) addrStr += ",";
            addrStr += std::to_string(f->blocks[i]);
        }
        if (f->blocks.empty()) {
            addrStr = "(none)";
        }
        std::cout << std::left << std::setw(24) << f->fileName
                  << std::setw(16) << addrStr
                  << std::setw(8)  << FileManager::protToStr(f->prot)
                  << std::setw(10) << f->fileSize
                  << std::setw(8)  << FileManager::typeToStr(f->fileType)
                  << std::endl;
        f = f->next;
    }
}

static void cmdCreate(const std::vector<std::string>& tokens) {
    if (tokens.size() < 2) {
        std::cout << "Usage: create <filename> [prot=6]" << std::endl;
        return;
    }
    int prot = 6;
    if (tokens.size() >= 3) {
        prot = std::atoi(tokens[2].c_str());
        if (prot < 0 || prot > 7) prot = 6;
    }
    int ret = FileManager::create(gUm.getCurrent(), tokens[1], prot);
    if (ret == -1) {
        std::cout << "File already exists: " << tokens[1] << std::endl;
    } else {
        std::cout << "Created: " << tokens[1]
                  << " (" << FileManager::typeToStr(FileManager::getType(tokens[1]))
                  << ", " << FileManager::protToStr(prot) << ")" << std::endl;
    }
}

static void cmdDelete(const std::vector<std::string>& tokens) {
    if (tokens.size() < 2) {
        std::cout << "Usage: delete <filename>" << std::endl;
        return;
    }
    int ret = FileManager::removeFile(gUm.getCurrent(), tokens[1]);
    if (ret == -1) {
        std::cout << "File not found: " << tokens[1] << std::endl;
    } else {
        std::cout << "Deleted: " << tokens[1] << std::endl;
    }
}

static void displayInTerminal(FileNode* f) {
    if (f->fileSize == 0) {
        std::cout << "(empty)" << std::endl;
        return;
    }
    for (int blk : f->blocks) {
        char buf[BLOCK_SIZE + 1];
        gDisk.readBlock(blk, buf);
        buf[BLOCK_SIZE] = '\0';
        std::cout << buf;
    }
    std::cout << std::endl;
}

static void cmdOpen(const std::vector<std::string>& tokens) {
    if (tokens.size() < 2) {
        std::cout << "Usage: open <filename>" << std::endl;
        return;
    }
    FileNode* f = FileManager::find(gUm.getCurrent(), tokens[1]);
    if (!f) {
        std::cout << "File not found: " << tokens[1] << std::endl;
        return;
    }
    if (f->prot < 4) {
        std::cout << "Permission denied." << std::endl;
        return;
    }

    if (!hasGedit()) {
        std::cout << f->fileName << " (" << FileManager::typeToStr(f->fileType)
                  << ", " << f->fileSize << " bytes)" << std::endl;
        displayInTerminal(f);
        return;
    }

    std::string tmpPath;
    if (exportFileToTemp(f, tmpPath) == -1) {
        std::cout << "Failed to create temp file." << std::endl;
        return;
    }

    pid_t pid = fork();
    if (pid == 0) {
        execlp("gedit", "gedit", tmpPath.c_str(), nullptr);
        _exit(1);
    } else if (pid > 0) {
        int status;
        waitpid(pid, &status, 0);
    }
    unlink(tmpPath.c_str());
    std::cout << "Closed: " << f->fileName << std::endl;
}

static void cmdWrite(const std::vector<std::string>& tokens) {
    if (tokens.size() < 2) {
        std::cout << "Usage: write <filename>" << std::endl;
        return;
    }
    FileNode* f = FileManager::find(gUm.getCurrent(), tokens[1]);
    if (!f) {
        std::cout << "File not found: " << tokens[1] << std::endl;
        return;
    }
    if (f->prot < 2) {
        std::cout << "Permission denied." << std::endl;
        return;
    }

    if (!hasGedit()) {
        std::cout << "(no gedit, fallback: type content line by line, empty line to finish)"
                  << std::endl;
        std::string line, content;
        while (true) {
            std::cout << "> " << std::flush;
            if (!std::getline(std::cin, line) || line.empty()) break;
            content += line + "\n";
        }
        if (!content.empty()) content.pop_back();
        for (int blk : f->blocks) gDisk.freeBlock(blk);
        f->blocks.clear();
        f->fileSize = 0;
        if (!content.empty()) {
            size_t offset = 0;
            while (offset < content.size()) {
                int blk = gDisk.allocBlock();
                if (blk == -1) break;
                f->blocks.push_back(blk);
                char buf[BLOCK_SIZE];
                std::memset(buf, 0, BLOCK_SIZE);
                size_t toCopy = content.size() - offset;
                if (toCopy > BLOCK_SIZE) toCopy = BLOCK_SIZE;
                std::memcpy(buf, content.c_str() + offset, toCopy);
                gDisk.writeBlock(blk, buf);
                offset += toCopy;
            }
            f->fileSize = static_cast<int>(content.size());
        }
        std::cout << "Written " << f->fileSize << " bytes." << std::endl;
        return;
    }

    std::string tmpPath;
    if (exportFileToTemp(f, tmpPath) == -1) {
        tmpPath = "/tmp/osfs_" + f->fileName + "_XXXXXX";
        char* cpath = strdup(tmpPath.c_str());
        int fd = mkstemp(cpath);
        tmpPath = cpath;
        free(cpath);
        if (fd == -1) {
            std::cout << "Failed to create temp file." << std::endl;
            return;
        }
        close(fd);
    }

    pid_t pid = fork();
    if (pid == 0) {
        execlp("gedit", "gedit", tmpPath.c_str(), nullptr);
        _exit(1);
    } else if (pid > 0) {
        int status;
        waitpid(pid, &status, 0);
    }

    importTempToFile(f, tmpPath);
    unlink(tmpPath.c_str());
    std::cout << "Written " << f->fileSize << " bytes." << std::endl;
}

static void cmdRead(const std::vector<std::string>& tokens) {
    if (tokens.size() < 2) {
        std::cout << "Usage: read <filename>" << std::endl;
        return;
    }
    FileNode* f = FileManager::find(gUm.getCurrent(), tokens[1]);
    if (!f) {
        std::cout << "File not found: " << tokens[1] << std::endl;
        return;
    }
    if (f->prot < 4) {
        std::cout << "Permission denied." << std::endl;
        return;
    }
    displayInTerminal(f);
}

int main() {
    persistLoad(gUm, gDisk);

    std::string input;
    while (true) {
        UserNode* cur = gUm.getCurrent();
        if (cur) {
            std::cout << CLR << cur->userName << "@os-shell:~$ " << RST << std::flush;
        } else {
            std::cout << CLR << "os-shell> " << RST << std::flush;
        }

        if (!std::getline(std::cin, input)) {
            break;
        }
        if (input.empty()) continue;

        std::vector<std::string> tokens = tokenize(input);
        if (tokens.empty()) continue;

        std::string cmd = toLower(tokens[0]);

        if (cmd == "help") {
            printHelp();
            continue;
        }

        if (cmd == "exit") {
            if (cur != nullptr) {
                gUm.logout();
                std::cout << "Logged out." << std::endl;
                continue;
            }
            persistSave(gUm, gDisk);
            std::cout << "Data saved. Bye." << std::endl;
            break;
        }

        if (cur == nullptr) {
            if (cmd == "login") {
                cmdLogin(tokens);
            } else if (cmd == "register") {
                cmdRegister(tokens);
            } else if (cmd == "users") {
                cmdUsers();
            } else {
                std::cout << "Login first. Type 'help' for commands." << std::endl;
            }
        } else {
            if (cmd == "logout") {
                gUm.logout();
                std::cout << "Logged out." << std::endl;
            } else if (cmd == "dir" || cmd == "ls") {
                cmdDir();
            } else if (cmd == "users") {
                cmdUsers();
            } else if (cmd == "create") {
                cmdCreate(tokens);
            } else if (cmd == "delete" || cmd == "rm") {
                cmdDelete(tokens);
            } else if (cmd == "open") {
                cmdOpen(tokens);
            } else if (cmd == "write") {
                cmdWrite(tokens);
            } else if (cmd == "read" || cmd == "cat") {
                cmdRead(tokens);
            } else {
                std::cout << "Unknown command: " << tokens[0] << std::endl;
            }
        }
    }

    return 0;
}
