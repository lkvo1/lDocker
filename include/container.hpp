#pragma once
#include <vector>
#include <string>

struct ContainerConfig {
    int pipe_fd; // Read end of the pipe
    char** cmd;  // Command to execute
};

int child_func(void* arg);
