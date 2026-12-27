#include <errno.h>
#include <fcntl.h>
#include "pipes.h"
#include "../tokenize/makeArgs.h"
#include "../history/history.h"

int containsPipe(char *s) {
    if (s == NULL)
        exit(-99);

    unsigned long s_length;
    unsigned int n_pipes;
    n_pipes = 0;
    s_length = strlen(s); // get s length

    while (s_length-- > 0) // super lambda pew pew
        if (s[s_length] == '|')
            n_pipes++;
    return n_pipes;
}

char **parsePrePipe(char *s, int *preCount) {

    if (s == NULL || preCount == NULL)
        exit(-99);

    unsigned long numof_chars;
    unsigned long s_length;
    unsigned long i;
    char *prepipe_string;
    char **prePipe;

    s_length = strlen(s);

    // count characters up to '|' //
    for (numof_chars = 0; numof_chars < s_length && s[numof_chars] != '|'; numof_chars++);

    prepipe_string = calloc(numof_chars + 1, sizeof(char));

    // copy the prepipe chars to the prepipe string//
    for (i = 0; i < numof_chars; prepipe_string[i] = s[i], i++);

    *preCount = makeargs(prepipe_string, &prePipe);
    free(prepipe_string);

    return prePipe;
}

char **parsePostPipe(char *s, int *postCount) {

    unsigned long i;
    unsigned long s_length;
    char *postPipe_string;
    char **postPipe;

    s_length = strlen(s);

    for (i = 0; i < s_length && s[i] != '|'; i++);
    postPipe_string = s + i + 1;
    *postCount = makeargs(postPipe_string, &postPipe);

    return postPipe;
}

static void wait_child(pid_t child) {
    while (waitpid(child, NULL, 0) < 0 && errno == EINTR) {}
}

static void launch(char **args) {
    execvp(args[0], args);
    perror(args[0]);
    _exit(127);
}

static void run_pipeline(char **pre, char **post, const char *file) {
    if (!pre || !post || !pre[0] || !post[0]) {
        fprintf(stderr, "mssh: pipe requires two commands\n"); return;
    }
    int fd[2];
    if (pipe(fd) < 0) { perror("pipe"); return; }
    pid_t left = fork();
    if (left < 0) { perror("fork"); close(fd[0]); close(fd[1]); return; }
    if (left == 0) {
        close(fd[0]);
        if (dup2(fd[1], STDOUT_FILENO) < 0) { perror("dup2"); _exit(126); }
        close(fd[1]);
        launch(pre);
    }
    pid_t right = fork();
    if (right == 0) {
        close(fd[1]);
        if (dup2(fd[0], STDIN_FILENO) < 0) { perror("dup2"); _exit(126); }
        close(fd[0]);
        if (file) {
            int out = open(file, O_WRONLY | O_CREAT | O_TRUNC, 0600);
            if (out < 0) { perror(file); _exit(126); }
            if (dup2(out, STDOUT_FILENO) < 0) { perror("dup2"); _exit(126); }
            close(out);
        }
        launch(post);
    }
    close(fd[0]);
    close(fd[1]);
    if (right < 0) perror("fork");
    wait_child(left);
    if (right > 0) wait_child(right);
}

void pipeIt(char **prePipe, char **postPipe) {
    run_pipeline(prePipe, postPipe, NULL);
}

void pipeItToFile(char **prePipe, char **postPipe, char *fname) {
    run_pipeline(prePipe, postPipe, fname);
}
