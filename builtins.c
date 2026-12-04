#include "shell.h"

int handle_builtin(Command *cmd , int *status)
{
    /* exit */
    if (strcmp(cmd->args[0], "exit") == 0)
    {
        exit(0);
    }

    /* cd */
    if (strcmp(cmd->args[0], "cd") == 0)
    {
        char *directory;

        if (cmd->arg_count == 1)
        {
            directory = getenv("HOME");
        }
        else
        {
            directory = cmd->args[1];
        }

        if (directory == NULL)
        {
            fprintf(stderr, "cd: HOME not set\n");
            *status = EXIT_FAILURE;
            return 1;
        }

        if (chdir(directory) == -1)
        {
            perror("cd");
            *status = EXIT_FAILURE;
        }
        else{
            *status = EXIT_SUCCESS;
        }

        return 1;
        
    }

    /* Not a built-in command */
    return 0;
}