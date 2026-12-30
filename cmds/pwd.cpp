#include <stdio.h>
#include <unistd.h>

int main()
{
    char cwd[4000];
    if (getcwd(cwd, sizeof(cwd)) == nullptr)
    {
        perror("pwd");
        return 1;
    }

    printf("%s\n", cwd);
    return 0;
}