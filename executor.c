
#include "shell.h"

int execute_command(Command *cmd)
{
    pid_t pid = fork();

    if (pid < 0)
    {
        perror("fork");
        return EXIT_FAILURE;
    }

    /* Child process */
    if (pid == 0)
    {
        if (apply_redirections(cmd) == -1)
        {
            _exit(EXIT_FAILURE);
        }

        execvp(cmd->args[0], cmd->args);

        int error_code = errno;

        if (error_code == ENOENT)
        {
            fprintf(stderr, "shell: %s: command not found\n", cmd->args[0]);
            _exit(127);
        }
        else
        {
            errno = error_code;
            perror(cmd->args[0]);
            _exit(126);
        }
    }

    /* Parent process */
    int status;
    int command_status = EXIT_FAILURE;

    if (waitpid(pid, &status, 0) == -1)
    {
        perror("waitpid");
        return EXIT_FAILURE;
    }

    if (WIFEXITED(status))
    {
        command_status = WEXITSTATUS(status);

    }
    else if (WIFSIGNALED(status))
    {
        command_status = 128 + WTERMSIG(status);
    }

    return command_status;
}

int execute_pipeline(Pipeline *pipeline)
{
    int fork_failed = 0;
    if (pipeline->count < 2 || pipeline->count > MAX_COMMANDS)
    {
        fprintf(stderr, "Invalid pipeline\n");
        return EXIT_FAILURE;
    }
   
    pid_t pids[MAX_COMMANDS] ;
    int created = 0;

    int pipes[MAX_COMMANDS - 1][2];

    for (int i = 0 ; i < pipeline->count - 1 ; i++)
    {
        if (pipe(pipes[i]) == -1)
        {
            perror("pipe");

            for (int j = 0 ; j < i ; j++)
            {
                close(pipes[j][0]);
                close(pipes[j][1]);
            }

            return EXIT_FAILURE;
        }

    }

    for (int i = 0 ; i < pipeline->count ; i++)
    {
        pid_t pid = fork();

        if (pid == -1)
        {
            perror("fork");
            fork_failed = 1;
            break;
        }
        else if (pid == 0)
        {
            if (i > 0)
            {
                if (dup2(pipes[i - 1][0] , STDIN_FILENO) == -1)
                {
                    perror("dup2");
                    _exit(EXIT_FAILURE);
                }
            }
            
            if (i < pipeline-> count - 1)
            {
                if (dup2(pipes[i][1] , STDOUT_FILENO)== -1)
                {
                    perror("dup2");
                    _exit(EXIT_FAILURE);
                }
            }

            for (int j = 0; j < pipeline->count - 1; j++)
            {
                close(pipes[j][0]);
                close(pipes[j][1]);
            }

            if (apply_redirections(&pipeline->commands[i]) == -1)
            {
                _exit(EXIT_FAILURE);
            }

            execvp(
                pipeline->commands[i].args[0],
                pipeline->commands[i].args
            );

            perror(pipeline->commands[i].args[0]);
            _exit(EXIT_FAILURE);
        }
        else
        {
            pids[i] = pid;
            created++;
        }
    }

    for (int i = 0; i < pipeline->count - 1; i++)
    {
        close(pipes[i][0]);
        close(pipes[i][1]);
    }

    if (fork_failed)
    {
        for (int i = 0; i < created; i++)
        {
            if (kill(pids[i], SIGKILL) == -1)
            {
                perror("kill");
            }
        }
    }


    int status;
    int pipeline_status = EXIT_FAILURE;

    for (int i = 0 ; i < created ; i++)
    {
        if (waitpid(pids[i], &status, 0) == -1)
        {
            perror("waitpid");
            continue;
        }

        if (!fork_failed && i == pipeline->count - 1)
        {
            if (WIFEXITED(status))
            {
                pipeline_status = WEXITSTATUS(status);

            }
            else if (WIFSIGNALED(status))
            {
                pipeline_status = 128 + WTERMSIG(status);
            }
        }
    }

    return pipeline_status;

}
