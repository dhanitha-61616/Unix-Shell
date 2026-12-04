
#include "shell.h"

int main(void)
{
    char input[MAX_INPUT];
    int last_exit_status = 0;

    while (1)
    {
        /* Display username and current directory */
        char *username = getenv("USER");
        char cwd[1024];

        if (getcwd(cwd, sizeof(cwd)) == NULL)
        {
            perror("getcwd");
            strcpy(cwd, "?");
        }

        printf(BLUE "%s" RESET ":" BLUE "%s" RESET "$ ",
               username ? username : "user",
               cwd);

        fflush(stdout);

        /* Read input */
        if (!read_input(input, sizeof(input)))
        {
            printf("\n");
            break;
        }

        /* Parse pipeline */
        Pipeline pipeline;

        int result = parse_pipeline(input, &pipeline);

        if (result == -1)
        {
            continue;
        }

        if (result == 0)
        {
            continue;
        }

        int expansion_failed = 0;

        for (int i = 0; i < pipeline.count; i++)
        {
            if (expand_status(&pipeline.commands[i], last_exit_status) == -1)
            {
                expansion_failed = 1;
                break;
            }
        }

        if (expansion_failed)
        {
            for (int i = 0; i < pipeline.count; i++)
            {
                free_expanded_args(&pipeline.commands[i]);
            }

            continue;
        }
        /* Single command */
        if (pipeline.count == 1)
        {
            Command *cmd = &pipeline.commands[0];
            int buildin_status;

            if (handle_builtin(cmd , &buildin_status))
            {
                last_exit_status = buildin_status;
                free_expanded_args(cmd);
                continue;
            }

            last_exit_status = execute_command(cmd);
        }

        else 
        {
            last_exit_status = execute_pipeline(&pipeline);
        }

        for (int i = 0 ; i < pipeline.count ; i++)
        {
            free_expanded_args(&pipeline.commands[i]);
        }

    }

    return 0;
}

int expand_status(Command *cmd , int last_exit_status)
{
    for (int i = 0 ; i < cmd->arg_count ; i++)
    {
        if (strcmp(cmd->args[i] , "$?") == 0)
        {
           int length = snprintf(NULL, 0, "%d", last_exit_status);

            if (length < 0)
            {
                perror("snprintf");
                free_expanded_args(cmd);
                return -1;
            }

            int size = length + 1;

            char *buffer = malloc(size);

            if (buffer == NULL)
            {
                perror("malloc");
                free_expanded_args(cmd);
                return -1;
            }

            snprintf(buffer, size, "%d", last_exit_status);

            cmd->args[i] = buffer;
            cmd->args_allocated[i] = true;
        }
    }

    return 0;
}

void free_expanded_args(Command *cmd)
{
    for (int i = 0 ; i < cmd->arg_count ; i++)
    {
        if (cmd->args_allocated[i])
        {
            free(cmd->args[i]);
            cmd->args_allocated[i] = false;
        }
    }
}