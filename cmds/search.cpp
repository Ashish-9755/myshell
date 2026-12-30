// search.cpp -> Compile with: g++ -std=c++17 -Wall search.cpp -o my_search
#include <stdio.h>
#include <dirent.h>
#include <sys/stat.h>
#include <string.h>
#include <unistd.h>

bool search(const char *target, const char *cwd)
{
    DIR *dir = opendir(cwd);
    if (dir == nullptr)
    {
        return false; // Skip directories without read permission cleanly
    }

    struct dirent *redir;
    while ((redir = readdir(dir)) != nullptr)
    {
        // FIX: Removed extra readdir(dir) before continue
        if (strcmp(redir->d_name, ".") == 0 || strcmp(redir->d_name, "..") == 0)
        {
            continue;
        }

        char full_path[2000];
        snprintf(full_path, sizeof(full_path), "%s/%s", cwd, redir->d_name);

        struct stat info;
        // lstat prevents infinite recursion on cyclic symlinks
        if (lstat(full_path, &info) == -1)
        {
            continue;
        }

        if (strcmp(redir->d_name, target) == 0)
        {
            closedir(dir);
            return true;
        }

        if (S_ISDIR(info.st_mode))
        {
            if (search(target, full_path))
            {
                closedir(dir);
                return true;
            }
        }
    }

    closedir(dir);
    return false;
}

int main(int argc, char *argv[])
{
    if (argc != 2)
    {
        fprintf(stderr, "Usage: search <filename_or_folder>\n");
        return 1;
    }

    char cwd[2000];
    if (getcwd(cwd, sizeof(cwd)) == nullptr)
    {
        perror("getcwd");
        return 1;
    }

    if (search(argv[1], cwd))
    {
        printf("True\n");
    }
    else
    {
        printf("False\n");
    }

    return 0;
}
