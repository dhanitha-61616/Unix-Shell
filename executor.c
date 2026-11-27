
#include "shell.h"

void execute_command(Command *cmd)
{
    pid_t pid = fork();

    if (pid < 0)
    {
        perror("fork");
        return;
    }

    /* Child process */
    if (pid == 0)
    {
        if (apply_redirections(cmd) == -1)
        {
            _exit(EXIT_FAILURE);
        }

        execvp(cmd->args[0], cmd->args);

        /* Reached only if execvp fails */
        perror(cmd->args[0]);
        _exit(EXIT_FAILURE);
    }

    /* Parent process */
    int status;

    if (waitpid(pid, &status, 0) == -1)
    {
        perror("waitpid");
    }
}

void execute_pipeline(Pipeline *pipeline)
{
    if (pipeline->count != 2)
    {
        fprintf(stderr, "Only two-command pipelines are supported currently\n");
        return;
    }

    int fd[2];

    if (pipe(fd) == -1)
    {
        perror("pipe");
        return;
    }

    /* Create first child */
    pid_t pid = fork();

    if (pid == -1)
    {
        perror("fork");

        close(fd[0]);
        close(fd[1]);

        return;
    }

    /* First child: producer */
    if (pid == 0)
    {
        if (dup2(fd[1], STDOUT_FILENO) == -1)
        {
            perror("dup2");
            _exit(EXIT_FAILURE);
        }

        close(fd[0]);
        close(fd[1]);

        if (apply_redirections(&pipeline->commands[0]) == -1)
        {
            _exit(EXIT_FAILURE);
        }

        execvp(
            pipeline->commands[0].args[0],
            pipeline->commands[0].args
        );

        perror(pipeline->commands[0].args[0]);
        _exit(EXIT_FAILURE);
    }

    /* Create second child */
    pid_t pid2 = fork();

    if (pid2 == -1)
    {
        perror("fork");

        close(fd[0]);
        close(fd[1]);

        int status;

        if (waitpid(pid, &status, 0) == -1)
        {
            perror("waitpid");
        }

        return;
    }

    /* Second child: consumer */
    if (pid2 == 0)
    {
        if (dup2(fd[0], STDIN_FILENO) == -1)
        {
            perror("dup2");
            _exit(EXIT_FAILURE);
        }

        close(fd[0]);
        close(fd[1]);

        if (apply_redirections(&pipeline->commands[1]) == -1)
        {
            _exit(EXIT_FAILURE);
        }

        execvp(
            pipeline->commands[1].args[0],
            pipeline->commands[1].args
        );

        perror(pipeline->commands[1].args[0]);
        _exit(EXIT_FAILURE);
    }

    /* Parent process */
    close(fd[0]);
    close(fd[1]);

    int status;

    if (waitpid(pid, &status, 0) == -1)
    {
        perror("waitpid");
    }

    if (waitpid(pid2, &status, 0) == -1)
    {
        perror("waitpid");
    }
}
