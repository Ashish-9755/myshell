#ifndef PARSER_H
#define PARSER_H
#define MAX_TOKENS 256
#define MAX_ARGS 64
#define MAX_CMDS 16

typedef struct{
    char* argv[MAX_ARGS];
    char* input_file;
    char* output_file;
    bool append;
    bool background;
} command;

int tokenize(char* line, char* tokens[]);
int parse_commands(char* tokens[],int token_count,command cmds[]);


#endif