#include "parser.h"
#include<cstring>
#include<string.h>
#include<stdlib.h>
#include<stdbool.h>
#include<stdio.h>
#include<ctype.h>

static void free_tokens(char* tokens[],int count)
{
    for(int i=0;i<count;i++)
    {
        free(tokens[i]);
    }
}

static bool is_operator(char* arg) 
{
    return (strcmp(arg,">")==0) || (strcmp(arg,">>")==0) || 
           (strcmp(arg,"<")==0) || (strcmp(arg,"&")==0) || 
           (strcmp(arg,"|")==0);
}

//break the raw input into tokens and return count of tokens on success else returns -1 on failure
int tokenize(char* line,char* tokens[])
{
    int count = 0;//counts number of tokens
    size_t line_sz = strlen(line);
    char* buf =(char*)malloc(line_sz+1);
    if(buf==nullptr)
    {
        perror("malloc");
        return -1;
    }

    size_t b = 0; //track current indx in buf
    bool in_single = false; //single quotes
    bool in_double = false; //double quotes
    bool has_token = false; //Tracks empty quotes like ""

    for(size_t i=0;i<line_sz;i++)
    {
        char c = line[i];

        if(c=='\'' && !in_double)
        {
            in_single = !in_single; //we are inside single quotes donot copy it to buf
            has_token = true; // Marks that a quoted token exists even if empty ('')
        }

        else if(c=='"' && !in_single)
        {
            in_double = !in_double; // we are inside double quotes donot copy it to buf
            has_token = true; // Marks that a quoted token exists even if empty ('')
        }

        else if(in_single||in_double) buf[b++] = c; //if we are inside single or double quotes every character is treates as normal

        else if(isspace((unsigned char)c))
        {
            if(b>0 || has_token)
            {
                if(count>=MAX_TOKENS-1) goto overflow;
                buf[b]='\0';//end of the previous token
                tokens[count++] = strdup(buf);//add to tokens array
                b=0; //reset b to 0
                has_token = false; // Reset for next token
            }
        }

        else if(c=='|' || c=='<' || c=='>' || c=='&')
        {
            if(b>0 || has_token)
            {
                if(count>=MAX_TOKENS-1) goto overflow;
                buf[b]='\0';//end of the previous token
                tokens[count++] = strdup(buf);//add to tokens array
                b=0;//reset b to 0
                has_token = false; // Reset for next token
            }

            if(count>=MAX_TOKENS-1) goto overflow;

            if(c=='>' && line[i+1]=='>')
            {
                tokens[count++] = strdup(">>");
                i++;
            }
            else
            {
                char op[2]= {c,'\0'};
                tokens[count++] = strdup(op);
            }
        }

        else buf[b++]=c;
    }

    if(in_single||in_double)//means that quotes were not closed
    {
        fprintf(stderr,"syntax error: unclosed quotes\n");
        free(buf);
        free_tokens(tokens,count);
        return -1;
    }

    if (b > 0 || has_token) 
    {
        if (count >= MAX_TOKENS - 1) goto overflow;
        buf[b] = '\0';
        tokens[count++] = strdup(buf);
    }

    free(buf);
    tokens[count] = NULL;
    return count;

    overflow:
        fprintf(stderr,"Error: to manny arguments\n");
        free(buf);
        free_tokens(tokens,count);
        return -1;
}

int parse_commands(char* tokens[],int token_count,command cmds[])
{
    if(token_count==0) return 0;

    int cmd_idx = 0;
    int arg_idx = 0;
    memset(&cmds[0],0,sizeof(command));//removing the garbage in the memory present initally

    for(int i=0;i<token_count;i++)
    {
        if(strcmp(tokens[i],"|")==0) //shows pipeline is there
        {
            if(arg_idx==0) //if there are no args present the that means it syntax error eg: cmds (more args) | cmds (more args) 
            {
                fprintf(stderr,"Syntax error: Unexpected '|\n");
                return -1;
            }

            if(cmd_idx+1>=MAX_CMDS) // if we maxed out the noof cmds return -1 bcz after pipeline there will more cmds 
            {
                fprintf(stderr, "Error: too many piped commands (max %d)\n", MAX_CMDS);
                return -1;
            }
            cmds[cmd_idx].argv[arg_idx] = NULL; //mark the end the cmnd before pipeline
            cmd_idx++; //after every cmnd new cnd begins
            arg_idx = 0; // reset to 0 to take args of new cmnd
            memset(&cmds[cmd_idx],0,sizeof(command));
        }

        else if(strcmp(tokens[i],">")==0 || strcmp(tokens[i],">>")==0)
        {
            if(i+1>=token_count || is_operator(tokens[i+1]))
            {
                fprintf(stderr, "Syntax error: expected filename after '%s'\n", tokens[i]);
                return -1;
            }
            cmds[cmd_idx].append = (strcmp(tokens[i],">>")==0);
            cmds[cmd_idx].output_file = tokens[++i];
        }

        else if(strcmp(tokens[i],"<")==0)
        {
            if(i+1>=token_count || is_operator(tokens[i+1]))
            {
                fprintf(stderr, "Syntax error: expected filename after '%s'\n", tokens[i]);
                return -1;
            }
            cmds[cmd_idx].input_file = tokens[++i];
        }

        else if(strcmp(tokens[i],"&")==0)
        {
            if(i<token_count-1)
            {
                fprintf(stderr, "Syntax error: '&' must appear at the end of the command\n");
                return -1;
            }
            cmds[cmd_idx].background = true;
        }

        else
        {
            if (arg_idx >= MAX_ARGS - 1) {
                fprintf(stderr, "Error: too many arguments (max %d)\n", MAX_ARGS);
                return -1;
            }
            cmds[cmd_idx].argv[arg_idx++] = tokens[i];
        }
    }

    if(arg_idx==0) //after the pipeline if there was no argments and loop ended i.e. end of tokens then it is invalid syntax
    {
        fprintf(stderr, "Syntax error: incomplete command\n");
        return -1;
    }

    cmds[cmd_idx].argv[arg_idx] = NULL; //if there were agrs then we need to add last null agr to mark the end of the cmnd
    return cmd_idx + 1; // bcz idx of 0 based
}
