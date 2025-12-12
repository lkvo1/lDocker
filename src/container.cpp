#include "container.hpp"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/mount.h>
#include <sys/syscall.h>
#include <sys/stat.h>

// 在此定义容器子进程的功能
int child_func(void* arg) {
    ContainerConfig* config = (ContainerConfig*)arg;

    // 阻塞式读取管道, 防止进程冲突
    char buf[2];
    if (read(config->pipe_fd, buf, 2) != 2) {
        perror("Read from pipe failed");
        return 1;
    }
    close(config->pipe_fd);

    const char* rootfs_path = "./rootfs";
    const char* old_root_path = "./rootfs/old_root";

    // 创建 put_old 来使用 pivot_root
    mkdir(old_root_path, 0755);

    // 私有挂载传播防止污染宿主机
    if (mount(NULL, "/", NULL, MS_PRIVATE | MS_REC, NULL) != 0) {
        perror("mount / private failed");
        return 1;
    }

    // 切换工作目录到新的根文件系统
    if (chdir(rootfs_path) != 0) {
        perror("chdir failed");
        return 1;
    }

    // 这里直接用 . 因为已经 chdir 过去了
    if (syscall(SYS_pivot_root, ".", "./old_root") != 0) {
        perror("pivot_root failed");
        return 1;
    }

    chdir("/");

    // 卸载旧的根文件系统
    umount2("/old_root", MNT_DETACH);
    rmdir("/old_root");

    // 设置环境变量
    setenv("PATH", "/bin", 1);

    // Mount /proc
    if(mount("proc", "/proc", "proc", 0, nullptr) == -1) {
        perror("Mounting /proc failed.");
        exit(EXIT_FAILURE);
    }

    if(execvp(config->cmd[0], config->cmd) != 0) {
        perror("execvp");
        return 1;
    }

    return 0;
}
