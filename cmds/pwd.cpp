#include <stdio.h>
#include <unistd.h>

int main(int argc,char* argv[])
{
    if(argc>1)
    {
        fprintf(stderr,"%s: invalid option\n", argv[0]);
        return -1;
    }
    char cwd[4000];
    if (getcwd(cwd, sizeof(cwd)) == nullptr)
    {
        perror("pwd");
        return 1;
    }

    printf("%s\n", cwd);
    return 0;
}