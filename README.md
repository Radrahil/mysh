# mysh

A minimal Unix shell written in C using POSIX system calls (`fork`, `execvp`, `waitpid`, `chdir`, `open`, `pipe`, `dup2`, `signal`).

## Features
- Execute external commands with arguments (`ls -la`, `uname -m`)
- Built-in `cd` (with `HOME` fallback and unset-`HOME` handling) and `exit`
- POSIX pipeline semantics: built-ins only run in the parent shell when standalone (`cd /tmp | pwd` and `exit | echo hi` run isolated in pipeline child stages)
- `Ctrl-C` (`SIGINT`) handling — interrupts foreground children without killing `mysh`
- Input and output redirection (`<` and `>`, combinable on the same command, including standalone `> file` truncation)
- Arbitrary multi-stage pipelines (`cmd1 | cmd2 | cmd3`, including per-stage `<` / `>`) with full syscall error cleanup and syntax validation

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
