#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

static pid_t start(char *args[], int pipefd[2], int end, int target)
{
    pid_t pid = fork();

    if (pid == -1) {
        perror("fork");
        return -1;
    }

    if (pid == 0) {
        if (dup2(pipefd[end], target) == -1) {
            perror("dup2");
            _exit(EXIT_FAILURE);
        }

        close(pipefd[0]);
        close(pipefd[1]);

        execvp(args[0], args);

        perror("execvp");
        _exit(EXIT_FAILURE);
    }

    return pid;
}

int main(void)
{
    int pipefd[2];

    if (pipe(pipefd) == -1) {
        perror("pipe");
        return EXIT_FAILURE;
    }

    char *left[] = {"ls", "-l", NULL};
    char *right[] = {"wc", "-l", NULL};

    pid_t child1 = start(left, pipefd, 1, STDOUT_FILENO);
    pid_t child2 = start(right, pipefd, 0, STDIN_FILENO);

    close(pipefd[0]);
    close(pipefd[1]);

    if (child1 != -1) {
        waitpid(child1, NULL, 0);
    }

    if (child2 != -1) {
        waitpid(child2, NULL, 0);
    }

    return (child1 == -1 || child2 == -1) ? EXIT_FAILURE : EXIT_SUCCESS;
}
