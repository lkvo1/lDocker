#include <stdio.h>
#include <stdlib.h>
#include <sched.h>
#include <unistd.h>
#include <sys/wait.h>
#include <vector>
#include <string>

#include "CLI11.hpp"
#include "cgroups.hpp"
#include "filesystem.hpp"
#include "container.hpp"

#define STACK_SIZE (1024 * 1024)

int main(int argc, char* argv[]) {
    CLI::App app{"lkvOS - A simple container runtime using Linux namespaces."};
    app.require_subcommand(1);

    std::vector<std::string> command_args;
    auto run_cmd = app.add_subcommand("run", "Run a command in a new container");
    run_cmd->add_option("command", command_args, "Command to run")->required();
    run_cmd->allow_extras();

    auto init_cmd = app.add_subcommand("init", "Initialize the container process");

    CLI11_PARSE(app, argc, argv);

    if (*init_cmd) {
        const char* base_path = "./lkvOS_data";
        const char* mnt_path = "./rootfs";
        createFS(base_path, mnt_path);
        printf("Container filesystem set up at %s\n", mnt_path);
        return 0;
    }

    // Convert vector<string> to char** for execvp
    std::vector<char*> c_args;
    for (const auto& arg : command_args) {
        c_args.push_back(const_cast<char*>(arg.c_str()));
    }
    c_args.push_back(nullptr);

    // pipe
    int pipe_fd[2];
    if (pipe(pipe_fd) == -1) {
        perror("pipe");
        exit(EXIT_FAILURE);
    }

    char* stack = (char*)malloc(STACK_SIZE);

    if (stack == nullptr) {
        perror("Failed to allocate memory for child stack");
        exit(EXIT_FAILURE);
    }

    ContainerConfig config;
    config.pipe_fd = pipe_fd[0];
    config.cmd = c_args.data();

    int flags = CLONE_NEWUTS | CLONE_NEWPID | CLONE_NEWNS | CLONE_NEWNET | SIGCHLD | CLONE_NEWIPC;
    
    pid_t pid = clone(child_func, stack + STACK_SIZE, flags, &config);

    if(pid == -1) {
        perror("Clone failed.");
        exit(EXIT_FAILURE);
    }

    // Parent process
    close(pipe_fd[0]); // Close read end in parent
    set_cgroup(pid);

    // Signal child to proceed
    if (write(pipe_fd[1], "OK", 2) != 2) {
        perror("Write to pipe failed");
    }
    close(pipe_fd[1]); // Close write end

    waitpid(pid, nullptr, 0);
    return 0;
}



