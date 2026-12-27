#include <errno.h>
#include <limits.h>
#include <ctype.h>
#include "./pipes/pipes.h"
#include "./utils/myUtils.h"
#include "./process/process.h"
#include "./tokenize/makeArgs.h"
#include "linkedlist/linkedList.h"
#include "linkedlist/listUtils.h"
#include "alias/alias.h"

static void command(char *input, LinkedList *historyList, LinkedList *aliasList, int record);

static int read_line(FILE *stream, char buffer[MAX]) {
    if (!fgets(buffer, MAX, stream)) return 0;
    if (!strchr(buffer, '\n') && !feof(stream)) {
        int ch = fgetc(stream);
        if (ch != '\n' && ch != EOF) {
            while ((ch = fgetc(stream)) != '\n' && ch != EOF) {}
            fprintf(stderr, "mssh: input exceeds %d characters\n", MAX - 1);
            buffer[0] = '\0';
            return 1;
        }
    }
    strip(buffer);
    return 1;
}

static int positive_count(const char *s, int *value) {
    char *end;
    errno = 0;
    long n = strtol(s, &end, 10);
    if (!*s || *end || errno || n < 1 || n > 100000) return 0;
    *value = (int)n;
    return 1;
}

static void set_path(const char *value) {
    const char *current = getenv("PATH");
    if (!current) current = "/bin:/usr/bin";
    if (strncmp(value, "$PATH", 5) == 0 && (value[5] == ':' || value[5] == '\0')) {
        size_t len = strlen(current) + strlen(value + 5) + 1;
        char *combined = malloc(len);
        if (!combined) { perror("malloc"); return; }
        snprintf(combined, len, "%s%s", current, value + 5);
        if (setenv("PATH", combined, 1)) perror("PATH");
        free(combined);
    } else if (setenv("PATH", value, 1)) perror("PATH");
    PATH_SET = 1;
}

static void msshrc(LinkedList *historyList, LinkedList *aliasList) {
    FILE *fin = fopen(".msshrc", "r");
    if (!fin) return;
    char buffer[MAX];
    while (read_line(fin, buffer)) {
        if (!buffer[0] || buffer[0] == '#') continue;
        if (strncmp(buffer, "HISTCOUNT=", 10) == 0) {
            if (!positive_count(buffer + 10, &HISTCOUNT)) fprintf(stderr, "mssh: invalid HISTCOUNT\n");
        } else if (strncmp(buffer, "HISTFILECOUNT=", 14) == 0) {
            if (!positive_count(buffer + 14, &HISTFILECOUNT)) fprintf(stderr, "mssh: invalid HISTFILECOUNT\n");
        } else {
            command(buffer, historyList, aliasList, 0);
        }
    }
    fclose(fin);
}

static void cd(const char *dir) {
    const char *target = (!dir || strcmp(dir, "~") == 0) ? getenv("HOME") : dir;
    if (!target || chdir(target) != 0) { perror("cd"); return; }
    char current[MAX];
    if (!getcwd(current, sizeof(current))) {
        perror("cd: path too long");
        if (chdir(DIR)) perror("cd: rollback");
        return;
    }
    strcpy(DIR, current);
    printf("%s\n", DIR);
}

static int history_command(const history *entry, char text[MAX]) {
    size_t used = 0;
    text[0] = '\0';
    if (!entry || entry->argc < 1 || entry->argv[0][0] == '!') return 0;
    for (int i=0; i<entry->argc; i++) {
        size_t n = strlen(entry->argv[i]);
        if (used + (i != 0) + n >= MAX) return 0;
        if (i) text[used++] = ' ';
        memcpy(text + used, entry->argv[i], n);
        used += n;
        text[used] = '\0';
    }
    return 1;
}

static void remember(const char *input, LinkedList *historyList) {
    char copy[MAX]; char **args = NULL;
    strcpy(copy, input);
    int n = makeargs(copy, &args);
    if (n <= 0) { clean(n, args); return; }
    while (historyList->size >= HISTFILECOUNT)
        removeFirst(historyList, cleanType);
    addLast(historyList, buildNode_Type(buildType_Args(n, args)));
    writeHistory(historyList);
}

static void command(char *input, LinkedList *historyList, LinkedList *aliasList, int record) {
    char raw[MAX], tokens[MAX], alias_input[MAX], replay[MAX];
    char **argv = NULL, **pre = NULL, **post = NULL;
    char *alias_name = NULL, *alias_cmd = NULL;
    if (strlen(input) >= MAX) { fprintf(stderr, "mssh: input too long\n"); return; }
    strcpy(raw, input);
    if (raw[0] == '!') {
        int n = 0;
        if (strcmp(raw, "!!") == 0) n = historyList->size;
        else if (!positive_count(raw + 1, &n)) n = 0;
        if (!history_command(getItem(historyList, n), replay)) {
            fprintf(stderr, "%s: event not found or cannot be replayed\n", raw);
            return;
        }
        command(replay, historyList, aliasList, record);
        return;
    }
    if (record) remember(raw, historyList);
    strcpy(tokens, raw);
    int argc = makeargs(tokens, &argv);
    if (argc <= 0) { clean(argc, argv); return; }

    if (strcmp(argv[0], "cd") == 0) {
        if (argc > 2) fprintf(stderr, "cd: too many arguments\n");
        else cd(argc == 2 ? argv[1] : NULL);
    } else if (strcmp(raw, "echo \"$PATH\"") == 0) {
        const char *current = getenv("PATH");
        puts(current ? current : "");
    } else if (argc == 1 && strncmp(raw, "PATH=", 5) == 0) {
        set_path(raw + 5);
    } else {
        strcpy(alias_input, raw);
        int action = checkFor_alias(alias_input, &alias_name, &alias_cmd);
        if (action == 1) {
            if (aliasList->size)
                removeItem(aliasList, buildNode_Type(buildType_Alias(strdup(alias_name), NULL)), clean_alias, comparator);
            addLast(aliasList, buildNode_Type(buildType_Alias(alias_name, alias_cmd)));
        } else if (action == 2) {
            removeItem(aliasList, buildNode_Type(buildType_Alias(alias_name, NULL)), clean_alias, comparator);
        } else if (action == 3) {
            printList(aliasList, printType_alias);
        } else if (action == 4) {
            emptyList(aliasList, clean_alias);
        } else if (action != -1) {
            int pipes = containsPipe(raw);
            if (strcmp(raw, "history") == 0) {
                printHistory(historyList, HISTCOUNT, printType);
            } else if (pipes == 1) {
                int pre_count, post_count;
                pre = parsePrePipe(raw, &pre_count);
                post = parsePostPipe(raw, &post_count);
                if (pre_count > 0 && post_count > 0) pipeIt(pre, post);
                else fprintf(stderr, "mssh: pipe requires two commands\n");
                clean(pre_count, pre);
                clean(post_count, post);
            } else if (pipes > 1) {
                fprintf(stderr, "mssh: only one pipe is supported\n");
            } else forkIt(argv);
        }
    }
    clean(argc, argv);
}

int main(void) {
    char userInput[MAX];
    HISTCOUNT = D_HISTCOUNT;
    HISTFILECOUNT = D_HISTFILECOUNT;
    if (!getcwd(DIR, sizeof(DIR)) || !getcwd(STARTPATH, sizeof(STARTPATH))) {
        perror("mssh: working directory"); return 1;
    }
    int len = snprintf(MSSHHISTLOC, sizeof(MSSHHISTLOC), "%s/.msshrc_history", STARTPATH);
    if (len < 0 || (size_t)len >= sizeof(MSSHHISTLOC)) {
        fprintf(stderr, "mssh: history path too long\n"); return 1;
    }
    if (!getenv("PATH")) set_path("/bin:/usr/bin");
    LinkedList *historyList = linkedList(), *aliasList = linkedList();
    FILE *fp = fopen(MSSHHISTLOC, "r");
    if (fp) {
        int count = histcount(fp);
        if (count > 0) buildHistory(historyList, count, fp, readFile_History);
        fclose(fp);
    }
    msshrc(historyList, aliasList);
    while (historyList->size > HISTFILECOUNT) removeFirst(historyList, cleanType);

    for (;;) {
        printf("command?: ");
        fflush(stdout);
        if (!read_line(stdin, userInput) || strcmp(userInput, "exit") == 0) break;
        getAliasCommand(userInput, aliasList);
        command(userInput, historyList, aliasList, 1);
    }
    clearList(aliasList, clean_alias);
    clearList(historyList, cleanType);
    free(historyList);
    free(aliasList);
    return 0;
}
