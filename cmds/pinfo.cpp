// pinfo.cpp -> Compile with: g++ -std=c++17 -Wall pinfo.cpp -o my_pinfo
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>

void pinfo(pid_t pid)
{
    printf("pid -- %d\n", pid);

    char path[300];
    snprintf(path, sizeof(path), "/proc/%d/status", pid);

    int fd = open(path, O_RDONLY);
    if (fd == -1)
    {
        perror("open");
        return;
    }

    char buffer[4096];
    // Leave 1 byte for the null terminator '\0'
    ssize_t readbytes = read(fd, buffer, sizeof(buffer) - 1);
    close(fd); // Always close the file descriptor right after reading

    if (readbytes == -1)
    {
        perror("read");
        return;
    }

    buffer[readbytes] = '\0';

    char *line = strtok(buffer, "\n");
    while (line != NULL)
    {
        if (strncmp(line, "State:", 6) == 0)
        {
            printf("%s\n", line);
        }
        else if (strncmp(line, "VmSize:", 7) == 0)
        {
            printf("%s\n", line);
        }

        line = strtok(NULL, "\n");
    }

    char exe_path[PATH_MAX];
    snprintf(exe_path, sizeof(exe_path), "/proc/%d/exe", pid);

    char actual_path[PATH_MAX];
    ssize_t len = readlink(exe_path, actual_path, sizeof(actual_path) - 1);
    if (len == -1)
    {
        perror("readlink");
        return;
    }

    actual_path[len] = '\0';
    printf("Executable Path -- %s\n", actual_path);
}

int main(int argc, char *argv[])
{
    if (argc > 2)
    {
        fprintf(stderr, "Usage: pinfo [pid]\n");
        return 1;
    }

    pid_t target_pid;
    if (argc == 1)
    {
        // Since my_pinfo runs in a child process, getppid() gives the parent shell's PID
        target_pid = getppid();
    }
    else
    {
        target_pid = (pid_t)atoi(argv[1]);
        if (target_pid <= 0)
        {
            fprintf(stderr, "pinfo: invalid pid '%s'\n", argv[1]);
            return 1;
        }
    }

    pinfo(target_pid);
    return 0;
}
