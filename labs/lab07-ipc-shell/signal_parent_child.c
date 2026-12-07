#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

static void handle_sigterm(int signal_number)
{
    (void)signal_number;

    const char message[] = "Child: SIGTERM received, exiting\n";

    write(STDOUT_FILENO, message, sizeof(message) - 1);

    _exit(EXIT_SUCCESS);
}

static int experiment(int use_handler)
{
    printf("--- %s ---\n", use_handler ? "custom handler" : "default behavior");
    fflush(stdout);

    pid_t pid = fork();

    if (pid == -1) {
        perror("fork");
        return -1;
    }

    if (pid == 0) {
        if (use_handler) {
            struct sigaction action = {0};

            action.sa_handler = handle_sigterm;
            sigemptyset(&action.sa_mask);

            if (sigaction(SIGTERM, &action, NULL) == -1) {
                perror("sigaction");
                _exit(EXIT_FAILURE);
            }
        }

        while (1) {
            pause();
        }
    }

    sleep(2);

    if (kill(pid, SIGTERM) == -1) {
        perror("kill");
        return -1;
    }

    int status;

    if (waitpid(pid, &status, 0) == -1) {
        perror("waitpid");
        return -1;
    }

    if (WIFEXITED(status)) {
        printf("Parent: child exited with status %d\n", WEXITSTATUS(status));
    } else if (WIFSIGNALED(status)) {
        printf("Parent: child terminated by signal %d\n", WTERMSIG(status));
    }

    return 0;
}

int main(void)
{
    if (experiment(0) == -1 || experiment(1) == -1) {
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
