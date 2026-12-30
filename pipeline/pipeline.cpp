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

        if(has_next && pipe(pipefd)<0) //create pipe with current read and write fd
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

            if(execvp(cmds[i].argv[0],cmds[i].argv)==-1)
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