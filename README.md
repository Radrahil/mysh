# mysh

A minimal Unix shell written in C using POSIX system calls (`fork`, `execvp`, `waitpid`, `chdir`, `open`, `pipe`, `dup2`, `signal`).

## Features
- Execute external commands with arguments (`ls -la`, `uname -m`)
- Built-in `cd` and `exit` commands
- `Ctrl-C` (`SIGINT`) handling — interrupts the running child process without killing `mysh`
- Input and output redirection (`<` and `>`, combinable on the same command)
- Arbitrary multi-stage pipelines (`cmd1 | cmd2 | cmd3`, including per-stage `<` / `>`)

## Build & Run
```bash
make
./mysh
```

## Example Session
```text
mysh> echo hello world | tr a-z A-Z | rev
DLROW OLLEH
mysh> cat mysh.c | grep fork | wc -l
2
mysh> tr a-z A-Z < in.txt > out.txt
mysh> cd /tmp
mysh> pwd
/tmp
mysh> exit
```
