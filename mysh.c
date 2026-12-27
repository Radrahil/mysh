#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#define MAX_LINE 1024
#define MAX_ARGS 64

// Splits `line` in-place on whitespace into NULL-terminated `argv`.
// Returns argc (number of tokens).
static int tokenize(char *line, char **argv, int max_args) {
  int argc = 0;
  char *tok = strtok(line, " \t\r\n");
  while (tok != NULL && argc < max_args - 1) {
    argv[argc++] = tok;
    tok = strtok(NULL, " \t\r\n");
  }
  argv[argc] = NULL;
  return argc;
}

static void exec_with_redirs(char **argv) {
  signal(SIGINT, SIG_DFL);
  const char *infile = NULL;
  const char *outfile = NULL;
  int out = 0;
  for (int i = 0; argv[i] != NULL; i++) {
    if (strcmp(argv[i], "<") == 0) {
      infile = argv[++i]; // skip "<" and grab the filename
      if (infile == NULL) {
        fprintf(stderr, "mysh: missing filename after <\n");
        _exit(1);
      }
    } else if (strcmp(argv[i], ">") == 0) {
      outfile = argv[++i]; // skip ">" and grab the filename
      if (outfile == NULL) {
        fprintf(stderr, "mysh: missing filename after >\n");
        _exit(1);
      }
    } else {
      argv[out++] = argv[i]; // keep normal command args
    }
  }

  argv[out] = NULL;
  if (outfile != NULL) {
    int fd_out = open(outfile, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd_out < 0) {
      perror("open");
      _exit(1);
    }
    dup2(fd_out, STDOUT_FILENO);
    close(fd_out);
  }

  if (infile != NULL) {
    int fd_in = open(infile, O_RDONLY);
    if (fd_in < 0) {
      perror("open");
      _exit(1);
    }
    dup2(fd_in, STDIN_FILENO);
    close(fd_in);
  }

  execvp(argv[0], argv);
  perror(argv[0]);

  _exit(1);
}

static void run_command(char **argv) {
  char **cmds[MAX_ARGS];
  int ncmds = 0;
  cmds[ncmds++] = argv;

  for (int i = 0; argv[i] != NULL; i++) {
    if (strcmp(argv[i], "|") == 0) {
      argv[i] = NULL;
      if (argv[i + 1] == NULL) {
        fprintf(stderr, "mysh: piped to nothing\n");
        return;
      }
      cmds[ncmds++] = &argv[i + 1];
    }
  }

  int prev_read = -1;
  pid_t pids[MAX_ARGS];

  for (int s = 0; s < ncmds; s++) {
    int fds[2];
    if (s < ncmds - 1 && pipe(fds) < 0) {
      perror("pipe");
      return;
    }
    pids[s] = fork();
    if (pids[s] < 0) {
      perror("fork");
    } else if (pids[s] == 0) {
      if (prev_read != -1) {
        dup2(prev_read, STDIN_FILENO);
        close(prev_read);
      }
      if (s < ncmds - 1) {
        dup2(fds[1], STDOUT_FILENO);
        close(fds[0]);
        close(fds[1]);
      }
      exec_with_redirs(cmds[s]);
    } else {
      if (prev_read != -1)
        close(prev_read);
      if (s < ncmds - 1) {
        close(fds[1]);
        prev_read = fds[0];
      }
    }
  }

  for (int s = 0; s < ncmds; s++) {
    if (pids[s] > 0)
      waitpid(pids[s], NULL, 0);
  }
}

int main(void) {
  signal(SIGINT, SIG_IGN);

  char line[MAX_LINE];
  char *argv[MAX_ARGS];

  while (1) {
    printf("mysh> ");
    fflush(stdout);

    if (fgets(line, sizeof(line), stdin) == NULL) {
      printf("\n");
      break; // EOF (Ctrl-D)
    }

    int argc = tokenize(line, argv, MAX_ARGS);
    if (argc == 0) {
      continue; // empty line
    }

    // Special commands are needed for exit and cd as execution in the child
    // fork would not impact parent

    if (strcmp(argv[0], "exit") == 0)
      break;

    if (strcmp(argv[0], "cd") == 0) {
      const char *dir = (argv[1] != NULL) ? argv[1] : getenv("HOME");
      if (chdir(dir) < 0)
        perror("cd");
      continue;
    }

    run_command(argv);
  }

  return 0;
}
