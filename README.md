# mysh

A minimal Unix shell written in C using POSIX system calls (`fork`, `execvp`, `waitpid`, `chdir`, `open`, `pipe`, `dup2`).

## Features
- Execute external commands with arguments (`ls -la`, `uname -m`)
- Built-in `cd` and `exit` commands
- Output redirection (`cmd > file`)
- Single-stage pipelines (`cmd1 | cmd2`)

## Build & Run
```bash
make
./mysh
```

## Example Session
```text
mysh> echo hello world | tr a-z A-Z
HELLO WORLD
mysh> echo saved > out.txt
mysh> cat out.txt
saved
mysh> cd /tmp
mysh> pwd
/tmp
mysh> exit
```
