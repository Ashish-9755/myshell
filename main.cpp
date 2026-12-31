#include <stdio.h>
#include<stdlib.h>
#include <unistd.h>
#include <string>
#include<climits>
#include<termios.h>
#include<sys/stat.h>
#include<fcntl.h>
#include<pwd.h>
#include "builtins/builtins.h"
#include "parser/parser.h"
#include "pipeline/pipeline.h"

#define MAX_HISTORY 100

struct termios old_t;

void disable_raw_mode()
{
    tcsetattr(STDIN_FILENO,TCSANOW,&old_t);
}

void enable_raw_mode()
{
    tcgetattr(STDIN_FILENO,&old_t);

    struct termios raw_t = old_t;

    raw_t.c_lflag &= ~(ICANON|ECHO);
    tcsetattr(STDIN_FILENO,TCSANOW,&raw_t);

}


static char* get_user_input()
{
    size_t cap = 64;
    size_t len = 0;

    char* buf = (char*)malloc(cap);
    if(buf==nullptr)
    {
        perror("malloc");
        return nullptr;
    }

    char c;
    while(read(STDIN_FILENO,&c,1)==1)
    {
        if(c=='\n'||c=='\r')
        {
            write(STDOUT_FILENO,"\n",1);
            break;
        }
        //ctrl D
        else if(c==4){}
        //ctrl C
        else if(c==3){}

        else if(c==27)
        {
            char seq[2];
            if(read(STDIN_FILENO,&seq[0],1)!=1) continue;
            if(read(STDIN_FILENO,&seq[1],1)!=1) continue;

            if(seq[0]=='[')
            {
                switch (seq[1])
                {
                case 'A':
                    //arrow up
                    break;
                case 'B':
                    //arrow down
                    break;
                case 'C':
                    //arrow right
                    break;
                case 'D':
                    //arrow left
                    break;
                }
            }
        }
        //backspace
        else if(c==127||c==8)
        {
            if(len>0)
            {
                len--;
                buf[len]='\0';
                write(STDOUT_FILENO,"\b \b",3);
            }
        }

        //readable character
        else if(c>=32 && c<=126)
        {
            if(len+1>=cap)
            {
                cap *=2;
                char* new_buf = (char*)realloc(buf,cap);
                if(new_buf==nullptr)
                {
                    perror("malloc");
                    return nullptr;
                }
                buf = new_buf;
            }
            buf[len++] = c;
            write(STDOUT_FILENO,&c,1);
        }
    }

    buf[len] = '\0';
    return buf;

}

void print_prompt (char* home)
{
    //get username
    uid_t uid = getuid();

    struct passwd* user = getpwuid(uid);
    if(user==nullptr)
    {
        perror("username");
        return;
    }

    //get hostname
    char host_name[_POSIX_HOST_NAME_MAX+1];
    if(gethostname(host_name,_POSIX_HOST_NAME_MAX)==-1)
    {
        perror("hostname");
        return;
    }

    //get current working directory
    char* cwd = getcwd(nullptr,0);
    if(cwd==nullptr)
    {
         perror("cwd");
        return;
    }

    //print the prompt
    printf("%s @ %s : ",user->pw_name,host_name);

    if(strcmp(cwd,home)==0)
    {
        printf("~ >");
    }

    else if(strlen(cwd)>strlen(home) && strncmp(cwd,home,strlen(home))==0 && cwd[strlen(home)]=='/')
    {
        printf("~%s >",cwd + strlen(home));
    }
    
    else
    {
        printf("%s >",cwd);
    }

    fflush(stdout);

    return;
    
}

static int load_history(const char *history_path,char* history[])
{
    int fd = open(history_path,O_RDONLY|O_CREAT|O_APPEND,0644);
    if(fd==-1)
    {
        perror("open");
        return -1;
    }

    FILE* fp = fdopen(fd,"r");
    if(fp==nullptr)
    {
        perror("open");
        return -1;
    }

    int total = 0;
    ssize_t len = 0;
    char* line=nullptr;
    size_t cap=0;

    while((len=getline(&line,&cap,fp))!=-1)
    {
        while(len>0 && (line[len-1]=='\n' || line[len-1]=='\r'))
        {
            line[len-1] = '\0';
            len--;
        }

        if(len==0) continue;

        int slot = total%MAX_HISTORY;

        if(history[slot]!=nullptr)
        free(history[slot]);

        history[slot] = strdup(line);
        total++;
    }

    free(line);
    fclose(fp);
    return total;
}

int add_history(char* history_path,char* history[],char* line,int& total)
{
    if (line == nullptr) return total;

    int fd = open(history_path,O_WRONLY|O_CREAT|O_APPEND,0644);
    if(fd==-1)
    {
        perror("open");
        return -1;//failure
    }

    ssize_t len = strlen(line);

    while(len>0 && (line[len-1]=='\n' || line[len-1]=='\r'))
    {
        line[len-1] = '\0';
        len--;
    }

    if(len==0) return total;

    write(fd,line,strlen(line));
    write(fd,"\n",1);
    close(fd);

    int slot = total%MAX_HISTORY;

    if(history[slot]!=nullptr)
    free(history[slot]);

    history[slot] = strdup(line);
    total++;
    return 0;

}


int main()
{
    char *home = getcwd(nullptr,0);
    if(home==nullptr)
    {
        perror("home");
        return -1;
    }
    char prev[PATH_MAX] = "";

    char* history[MAX_HISTORY]={nullptr};

    //load history
    char* history_path = (char*)"history.txt";
    int total = load_history(history_path,history);

    while (true)
    { // get the prompt
        print_prompt(home);

        // get users input
        enable_raw_mode();
        char* line = get_user_input();
        disable_raw_mode();
        char* tokens[MAX_TOKENS];
        int token_count = tokenize(line,tokens);
        if(token_count<=0) continue;

        command cmds[MAX_CMDS];
        int cmd_count = parse_commands(tokens,token_count,cmds);
        if(cmd_count<=0) continue;

        if(cmd_count == 1 && (strcmp(cmds[0].argv[0], "e") == 0 || strcmp(cmds[0].argv[0], "exit") == 0 || strcmp(cmds[0].argv[0], "q") == 0)) break;

        add_history(history_path,history,line,total);

        //if command is cd
        if (cmd_count == 1 && strcmp(cmds[0].argv[0], "cd") == 0)
        {   
            if (cmds[0].argv[2] != nullptr) // cd cannot have more than 1 argument
            {
                fprintf(stderr, "cd: too many arguments\n");
            }
            else
            {
                change_dir(cmds[0].argv[1], home, prev); // argv[1] is nullptr if user just typed "cd"
            }
            continue; // Skip execute_pipeline!
        }

        if(cmd_count>0) execute_pipeline(cmds,home,cmd_count);
	
    }

    printf("exit from shell");

    return 0;
}
