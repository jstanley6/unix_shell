#include <sys/wait.h>
#include <errno.h>
#include "process.h"
#include "../history/history.h"


void forkIt(char **argv) {

    int status;
    pid_t pid = fork();

    if (pid == -1) { // fork failure
        exit(-99);
    }
    else if (pid == 0) { // in the child process

        execvp(*argv, argv);
        perror(*argv);
        _exit(127);

    }
    else {
        while (waitpid(pid, &status, 0) < 0 && errno == EINTR) {}
    }
}

