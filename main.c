
#include "shell.h"

int main(void)
{
    char input[MAX_INPUT];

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

        /* Single command */
        if (pipeline.count == 1)
        {
            Command *cmd = &pipeline.commands[0];

            if (handle_builtin(cmd))
            {
                continue;
            }

            execute_command(cmd);
        }

        /* One pipe: two commands */
        else if (pipeline.count == 2)
        {
            execute_pipeline(&pipeline);
        }

        /* More than one pipe: not supported yet */
        else
        {
            fprintf(stderr,
                    "Currently only one pipe is supported\n");
        }
    }

    return 0;
}
