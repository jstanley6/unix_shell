# Unix Shell (mssh)

A small educational Unix-style command shell written in C. The project demonstrates process creation, command parsing, pipelines, aliases, linked-list data structures, and persistent command history.

## Original project and attribution

This repository is a fork of **Josh's [kelvinzero/unix_shell](https://github.com/kelvinzero/unix_shell)** project. Credit for the original implementation belongs to Josh and the original contributors, as reflected in the upstream repository and preserved history. This fork is maintained by Jason Stanley; its later restoration focuses on source-only builds, bug fixes, regression tests, and documentation. It is not presented as Jason's original shell implementation.

The upstream repository and its contributors remain credited. No license or redistribution rights are asserted on their behalf.

## Build and run

Requirements: Linux or a comparable POSIX environment, a C compiler, Make, and Python 3 for tests. On Windows, use WSL.

```sh
make
./mssh
```

Examples:

```text
echo hello
printf abc | wc -c
cd ..
history
!!
alias hi='echo hello'
hi
unalias hi
exit
```

The build compiles the checked-in C source directly. Old object files in repository history are not required. CMake is also configured for a source-only build, although the CMake path has not been executed in the current test environment.

## Verify

```sh
make test
```

The Python smoke suite runs commands in temporary working directories and verifies 17 scenarios, including EOF, blank and long input, external commands, history retention and replay, aliases, changing directories, large concurrent pipelines, malformed pipes, configuration parsing, and PATH changes.

The GCC build with `-Wall -Wextra` is clean. The 17 tests also pass with AddressSanitizer and UndefinedBehaviorSanitizer enabled. LeakSanitizer could not run under the verification environment's tracing restrictions, so leak testing is not claimed.

## Configuration

Optional `.msshrc` in the startup directory:

```text
HISTCOUNT=100
HISTFILECOUNT=1000
PATH=$PATH:/usr/local/bin
alias hi='echo hello'
```

History is persisted in `.msshrc_history` in the startup directory. Avoid entering secrets; the history is plain text. Use an isolated working directory for experimentation.

## Scope and limitations

This is a coursework-era educational shell, not a replacement for Bash or a production shell. Input is bounded to 99 characters; one pipeline is supported. Full shell quoting, expansion, redirection, job control, signal handling, and POSIX conformance are outside the tested scope. Existing source credits are preserved. Before redistributing, confirm applicable coursework/team ownership and licensing.

The restoration focuses on reproducible builds, basic command correctness, and automated regression coverage.
