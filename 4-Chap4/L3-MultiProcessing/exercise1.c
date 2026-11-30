#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <signal.h>
#include <sys/wait.h>

void signal_handler(int signum) {
    int pid = wait(NULL);
    printf("Child PID %d terminated.\n", pid);
}

int main() {
    signal(SIGCHLD, signal_handler);

    int sleep_times[3] = {2, 4, 6};

    for (int i = 0; i < 3; i++) {
        if (fork() == 0) {
            printf("Child process: PID: %d\n", getpid());
            sleep(sleep_times[i]);
            exit(0);
        }
    }

    printf("Parent process: PID: %d\n", getpid());

    return 0;
}