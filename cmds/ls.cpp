#include <stdio.h>
#include <dirent.h>
#include <sys/stat.h>
#include <cstring>
#include <pwd.h>
#include <grp.h>
#include <unistd.h>
#include <ctime>

struct input_info
{
    bool show_hidden;
    bool show_long;
    char *folders[100];
};

void print_long(struct stat info, char *filename)
{
    printf(S_ISDIR(info.st_mode) ? "d" : "-");
    printf((info.st_mode & S_IRUSR) ? "r" : "-");
    printf((info.st_mode & S_IWUSR) ? "w" : "-");
    printf((info.st_mode & S_IXUSR) ? "x" : "-");
    printf((info.st_mode & S_IRGRP) ? "r" : "-");
    printf((info.st_mode & S_IWGRP) ? "w" : "-");
    printf((info.st_mode & S_IXGRP) ? "x" : "-");
    printf((info.st_mode & S_IROTH) ? "r" : "-");
    printf((info.st_mode & S_IWOTH) ? "w" : "-");
    printf((info.st_mode & S_IXOTH) ? "x" : "-");

    printf(" %lld", (long long)info.st_nlink);

    struct passwd *user = getpwuid(info.st_uid);
    printf(" %s", user ? user->pw_name : "unknown");

    struct group *grp = getgrgid(info.st_gid);
    printf(" %s", grp ? grp->gr_name : "unknown");

    printf(" %lld", (long long)info.st_size);

    struct tm *time = localtime(&info.st_mtime);
    char time_buffer[100];
    strftime(time_buffer, sizeof(time_buffer), "%b %d %H:%M", time);
    printf(" %s", time_buffer);

    printf(" %s\n", filename);
}

void long_entry(DIR *dir, char *path, bool a)
{
    struct dirent *read = readdir(dir);

    while (read != NULL)
    {
        if (!a && read->d_name[0] == '.')
        {
            read = readdir(dir);
            continue;
        }
        char full_path[2000];
        snprintf(full_path, sizeof(full_path), "%s/%s", path, read->d_name);

        struct stat info;
        if (stat(full_path, &info) == -1)
        {
            perror("stat");
            read = readdir(dir);
            continue;
        }
        print_long(info, read->d_name);
        read = readdir(dir);
    }
}

void print_entry(DIR *dir, bool a)
{
    struct dirent *read = readdir(dir);
    while (read != NULL)
    {
        if (!a && read->d_name[0] == '.')
        {
            read = readdir(dir);
            continue;
        }

        printf("%s\n", read->d_name);
        read = readdir(dir);
    }
}

void list_directories(struct input_info in, int total_folders)
{
    if (total_folders == 0)
    {
        DIR *open = opendir(".");
        if (open == NULL)
        {
            perror("opendir");
            return;
        }
        if (!in.show_long)
            print_entry(open, in.show_hidden);
        else
        {
            char path[2000];
            if (getcwd(path, sizeof(path)) == NULL)
            {
                perror("cwd");
                closedir(open);
                return;
            }
            long_entry(open, path, in.show_hidden);
        }

        closedir(open);
        return;
    }

    for (int i = 0; i < total_folders; i++)
    {
        DIR *open = opendir(in.folders[i]);
        if (open == NULL)
        {
            perror("opendir");
            continue;
        }
        if (!in.show_long)
            print_entry(open, in.show_hidden);
        else
            long_entry(open, in.folders[i], in.show_hidden);

        closedir(open);
    }
}

int main(int argc, char *argv[])
{
    struct input_info in = {false, false, {}};
    int no_of_folders = 0;

    // Start at i = 1 because argv[0] is the command name ("ls" or "./my_ls")
    for (int i = 1; i < argc; i++)
    {
        if (argv[i][0] == '-')
        {
            for (int j = 1; argv[i][j] != '\0'; j++)
            {
                if (argv[i][j] == 'a')
                    in.show_hidden = true;
                else if (argv[i][j] == 'l')
                    in.show_long = true;
                else
                {
                    fprintf(stderr, "ls: invalid option -- '%c'\n", argv[i][j]);
                    return 1;
                }
            }
        }
        else
        {
            if (no_of_folders < 100)
            {
                in.folders[no_of_folders] = argv[i];
                no_of_folders++;
            }
        }
    }

    list_directories(in, no_of_folders);
    return 0;
}
