#include "filesystem.hpp"
#include <stdio.h>
#include <stdlib.h>
#include <sys/mount.h>
#include <sys/stat.h>
#include <unistd.h>

bool fileExists(const char* path) {
    struct stat buffer;
    return (stat(path, &buffer) == 0);
}

void createReadOnlyLayer(const char* base_path) {
    char lower_path[512];
    snprintf(lower_path, sizeof(lower_path), "%s/lower", base_path);
    mkdir(lower_path, 0755);

    char bin_path[1024];
    snprintf(bin_path, sizeof(bin_path), "%s/bin", lower_path);
    
    // Create bin directory
    char cmd[4096];
    snprintf(cmd, sizeof(cmd), "mkdir -p %s", bin_path);
    system(cmd);

    // Check if busybox exists
    char busybox_path[2048];
    snprintf(busybox_path, sizeof(busybox_path), "%s/busybox", bin_path);
    
    if (!fileExists(busybox_path)) {
        // Copy busybox from host
        snprintf(cmd, sizeof(cmd), "cp /usr/bin/busybox %s", busybox_path);
        if (system(cmd) != 0) {
            perror("Failed to copy busybox");
            exit(1);
        }

        // 创建 busybox 的符号链接, 为防止报错忽略 busybox 本身
        snprintf(cmd, sizeof(cmd), "cd %s; for cmd in $(./busybox --list); do [ \"$cmd\" = \"busybox\" ] || ln -s -f busybox $cmd; done", bin_path);
        if (system(cmd) != 0) {
            perror("Failed to install busybox symlinks");
            exit(1);
        }
    }

    // 创建一些必需的文件目录
    snprintf(cmd, sizeof(cmd), "mkdir -p %s/proc", lower_path);
    system(cmd);
    snprintf(cmd, sizeof(cmd), "mkdir -p %s/sys", lower_path);
    system(cmd);
    snprintf(cmd, sizeof(cmd), "mkdir -p %s/etc", lower_path);
    system(cmd);
    snprintf(cmd, sizeof(cmd), "mkdir -p %s/dev", lower_path);
    system(cmd);
    snprintf(cmd, sizeof(cmd), "mkdir -p %s/tmp", lower_path);
    system(cmd);
}

void createWriteableLayer(const char* base_path) {
    char cmd[4096];
    snprintf(cmd, sizeof(cmd), "mkdir -p %s/upper", base_path);
    system(cmd);
    snprintf(cmd, sizeof(cmd), "mkdir -p %s/work", base_path);
    system(cmd);
}

// 使用 overlay 创建联合文件系统
void setupMNT(const char* base_path, const char* mnt_path) {
    char cmd[4096];
    snprintf(cmd, sizeof(cmd), "mkdir -p %s", mnt_path);
    system(cmd);

    char options[4096];
    snprintf(options, sizeof(options), "lowerdir=%s/lower,upperdir=%s/upper,workdir=%s/work", base_path, base_path, base_path);
    
    if (mount("overlay", mnt_path, "overlay", 0, options) != 0) {
        perror("Mount overlay failed");
    }
}

// 创建文件系统
void createFS(const char* base_path, const char* mnt_path) {
    mkdir(base_path, 0755);
    createReadOnlyLayer(base_path);
    createWriteableLayer(base_path);
    setupMNT(base_path, mnt_path);
}
