#include <fcntl.h>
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

static void run_pipe(char **left, char **right) {
  int fds[2]; // Makes int array for two file descriptors
  if (pipe(fds) < 0) {
    perror("pipe");
    return;
  }
  pid_t p1 = fork();
  if (p1 == 0) {
    dup2(fds[1],
         STDOUT_FILENO); // Redirects STDOUT_FILENO to the pipe's write end
    close(fds[0]);       // Closing the fds that are unneeded post fork
    close(fds[1]);
    execvp(left[0], left);
    _exit(1);
  }
  pid_t p2 = fork();
  if (p2 == 0) {
    dup2(fds[0], STDIN_FILENO); // Redirects STDIN_FILENO to read from fds[0]
    close(fds[0]);
    close(fds[1]);
    execvp(right[0], right);
    _exit(1);
  }
  close(fds[0]);
  close(fds[1]);
  waitpid(p1, NULL, 0);
  waitpid(p2, NULL, 0);
}
static void run_command(char **argv) {
  const char *outfile =
      NULL; // Const char * means the chars, not the pointer, are immutable
  for (int i = 0; argv[i] != NULL; i++) {
    if (strcmp(argv[i], ">") == 0) { // 0 means match
      outfile = argv[i + 1];
      if (outfile == NULL) {
        fprintf(stderr, "mysh: missing filename after >\n");
        return;
      }
      argv[i] = NULL;
      break;
    }

    if (strcmp(argv[i], "|") == 0) {
      if (argv[i + 1] == NULL) {
        fprintf(stderr, "mysh: piped to nothing\n");
        return;
      }
      argv[i] = NULL;
      run_pipe(argv, &argv[i + 1]);
      return;
    }
  }
  pid_t pid = fork();
  if (pid < 0) {
    perror("fork");
  } else if (pid == 0) {
    if (outfile != NULL) {
      int fd = open(outfile, O_WRONLY | O_CREAT | O_TRUNC, 0644);
      if (fd < 0) {
        perror("open");
        _exit(1);
      }
      dup2(fd, STDOUT_FILENO);
      close(fd);
    }
    execvp(argv[0], argv);
    perror(argv[0]);
    _exit(1); // return would leave a duplicate child running in main's loop,
              // only returning the run_command function, not closing the child
    // argv[0] is the command, and argv is the list of arguments (including the
    // command itself)
  } else {
    waitpid(pid, NULL, 0); // NULL means we send exit status code to the abyss
  }
}

int main(void) {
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
