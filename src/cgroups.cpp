#include "cgroups.hpp"
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

// 使用 cgroup 来限制容器的资源使用
void set_cgroup(pid_t pid) {
    const char* cgroup_path = "/sys/fs/cgroup/lDocker";
    mkdir(cgroup_path, 0755);

    // limit max memory usage to 100MB
    char limit_path[256];
    sprintf(limit_path, "%s/memory.max", cgroup_path);
    FILE* f = fopen(limit_path, "w");
    if (f == nullptr) {
        perror("File open failed.");
        exit(EXIT_FAILURE);
    }

    fprintf(f, "100000000\n");
    fclose(f);

    // write pid into cgroup.procs
    char procs_path[256];
    sprintf(procs_path, "%s/cgroup.procs", cgroup_path);
    f = fopen(procs_path, "w");
    if (f == nullptr) {
        perror("File open failed.");
        exit(EXIT_FAILURE);
    }

    fprintf(f, "%d\n", pid);
    fclose(f);
}
