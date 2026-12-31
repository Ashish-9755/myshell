//#include "parser/parse.h"
#include<unistd.h>
#include <stdio.h>
#include<stdlib.h>
#include <string>
#include<sys/wait.h>
#include<fcntl.h>
#include "pipeline.h"


void execute_pipeline(command cmds[],char* home,int cmd_count)
{
    int prev_fd = -1; // initially there is no open file
    int pipefd[2]; // stores readfd and writefd for pipe
    pid_t pids[MAX_CMDS]; // this stores process id of all commands

    for(int i=0;i<cmd_count;i++)
    {
        bool has_next = (i<cmd_count-1); // check if there is any further command

        if(has_next && pipe(pipefd)<0) //create pipe (pipe automatically assigns lowest available fd 3 and 4 to readfd and write fd resp)
        {
            perror("pipe");
            if(prev_fd!=-1) close(prev_fd); // if fails to create fd return and close the read file if there is some
            return;
        }

        pids[i] = fork(); // create child
        if(pids[i]==-1) 
        {
            perror("fork");
            return;
        }
        // we are inside child process

        if(pids[i]==0)
        {
            if(prev_fd!=-1) // if this is not first command 
            {
                dup2(prev_fd,STDIN_FILENO);
                close(prev_fd);
            }

            if(has_next)
            {
                close(pipefd[0]);
                dup2(pipefd[1],STDOUT_FILENO);
                close(pipefd[1]);
            }

            char custom_bin[PATH_MAX];

            snprintf(custom_bin, sizeof(custom_bin), "%s/bin/my_%s", home, cmds[i].argv[0]);

            if (access(custom_bin, X_OK) == 0)
            {
                execv(custom_bin, cmds[i].argv);
            }

            if(execvp(cmds[i].argv[0],cmds[i].argv)==-1) //commands which are not in my implementation like grep etc
            {
                fprintf(stderr, "%s: command not found\n", cmds[i].argv[0]);
                return;
            }
        }

        //we are inside the parent process

        if(prev_fd!=-1)
        {
            close(prev_fd);
        }

        if(has_next)
        {
            close(pipefd[1]);
            prev_fd = pipefd[0];
        }

    }

    for (int i = 0; i < cmd_count; i++)
    {
        waitpid(pids[i], nullptr, 0);
    }
}