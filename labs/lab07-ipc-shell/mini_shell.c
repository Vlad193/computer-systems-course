#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#define LINE_SIZE 1024
#define MAX_ARGS 64

typedef struct {
    char *argv[MAX_ARGS + 1];
    int argc;
    char *output;
} Command;

static int parse_command(char **tokens, int count, Command *command)
{
    command->argc = 0;
    command->output = NULL;

    for (int i = 0; i < count; i++) {
        if (strcmp(tokens[i], ">") == 0) {
            if (i + 1 >= count || strcmp(tokens[i + 1], ">") == 0) {
                fprintf(stderr, "myshell: missing file name after >\n");
                return -1;
            }

            command->output = tokens[++i];
        } else {
            command->argv[command->argc++] = tokens[i];
        }
    }

    command->argv[command->argc] = NULL;

    if (command->argc == 0) {
        fprintf(stderr, "myshell: missing command\n");
        return -1;
    }

    return 0;
}

static void run_child(Command *command)
{
    signal(SIGINT, SIG_DFL);

    if (command->output != NULL) {
        int fd = open(command->output, O_WRONLY | O_CREAT | O_TRUNC, 0644);

        if (fd == -1) {
            perror("open");
            _exit(EXIT_FAILURE);
        }

        if (dup2(fd, STDOUT_FILENO) == -1) {
            perror("dup2");
            _exit(EXIT_FAILURE);
        }

        close(fd);
    }

    execvp(command->argv[0], command->argv);

    perror("execvp");
    _exit(127);
}

static void wait_for(pid_t pid)
{
    int status;

    if (waitpid(pid, &status, 0) == -1) {
        perror("waitpid");
        return;
    }

    if (WIFSIGNALED(status) && WTERMSIG(status) == SIGINT) {
        printf("\n");
    }
}

static void run_single(Command *command)
{
    pid_t pid = fork();

    if (pid == -1) {
        perror("fork");
    } else if (pid == 0) {
        run_child(command);
    } else {
        wait_for(pid);
    }
}

static void run_pipeline(Command *left, Command *right)
{
    int pipefd[2];

    if (pipe(pipefd) == -1) {
        perror("pipe");
        return;
    }

    pid_t child1 = fork();

    if (child1 == -1) {
        perror("fork");
        close(pipefd[0]);
        close(pipefd[1]);
        return;
    }

    if (child1 == 0) {
        if (dup2(pipefd[1], STDOUT_FILENO) == -1) {
            perror("dup2");
            _exit(EXIT_FAILURE);
        }

        close(pipefd[0]);
        close(pipefd[1]);
        run_child(left);
    }

    pid_t child2 = fork();

    if (child2 == -1) {
        perror("fork");
    } else if (child2 == 0) {
        if (dup2(pipefd[0], STDIN_FILENO) == -1) {
            perror("dup2");
            _exit(EXIT_FAILURE);
        }

        close(pipefd[0]);
        close(pipefd[1]);
        run_child(right);
    }

    close(pipefd[0]);
    close(pipefd[1]);

    wait_for(child1);

    if (child2 != -1) {
        wait_for(child2);
    }
}

int main(void)
{
    char line[LINE_SIZE];

    if (signal(SIGINT, SIG_IGN) == SIG_ERR) {
        perror("signal");
        return EXIT_FAILURE;
    }

    while (1) {
        printf("myshell> ");
        fflush(stdout);

        if (fgets(line, sizeof(line), stdin) == NULL) {
            printf("\n");
            break;
        }

        char *tokens[MAX_ARGS];
        int count = 0;
        char *token = strtok(line, " \t\n");

        while (token != NULL && count < MAX_ARGS) {
            tokens[count++] = token;
            token = strtok(NULL, " \t\n");
        }

        if (token != NULL) {
            fprintf(stderr, "myshell: too many arguments\n");
            continue;
        }

        if (count == 0) {
            continue;
        }

        if (strcmp(tokens[0], "exit") == 0) {
            break;
        }

        if (strcmp(tokens[0], "cd") == 0) {
            const char *path = count > 1 ? tokens[1] : getenv("HOME");

            if (path == NULL) {
                fprintf(stderr, "cd: HOME is not set\n");
            } else if (chdir(path) == -1) {
                perror("cd");
            }

            continue;
        }

        int pipe_at = -1;
        int pipes = 0;

        for (int i = 0; i < count; i++) {
            if (strcmp(tokens[i], "|") == 0) {
                pipe_at = i;
                pipes++;
            }
        }

        Command left;
        Command right;

        if (pipes > 1) {
            fprintf(stderr, "myshell: only one pipe is supported\n");
        } else if (pipes == 0) {
            if (parse_command(tokens, count, &left) == 0) {
                run_single(&left);
            }
        } else if (parse_command(tokens, pipe_at, &left) == 0 &&
                   parse_command(tokens + pipe_at + 1,
                                 count - pipe_at - 1,
                                 &right) == 0) {
            run_pipeline(&left, &right);
        }
    }

    return EXIT_SUCCESS;
}
