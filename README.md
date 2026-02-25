# HALShell — Unix Shell Implementation

A fully functional Unix shell written in C, built from scratch to demonstrate core operating systems concepts including process management, inter-process communication, and signal handling.

## Features

- **Multi-stage pipelines** — `cmd1 | cmd2 | cmd3` with N-1 anonymous pipes wired across forked processes
- **I/O redirection** — `>`, `>>`, and `<` with proper file descriptor management via `dup2`
- **Background execution** — run any command or pipeline with `&`; SIGCHLD handler automatically reaps finished background processes to prevent zombies
- **Signal handling** — `Ctrl+C` kills the foreground child without terminating the shell; `Ctrl+Z` is ignored in the shell itself
- **Built-in commands** — `cd` (with `cd -` for previous directory), `history`, `help`, `exit`
- **Command history** — circular buffer storing the last 20 commands with line numbers
- **Coloured prompt** — displays `user@host:cwd HALshell>`

## How to Build and Run

```bash
make
./halshell
```

## Usage Examples

```bash
# Basic command
HALshell> ls -la

# Multi-stage pipeline
HALshell> cat file.txt | grep foo | wc -l

# I/O redirection
HALshell> ls > output.txt
HALshell> sort < input.txt >> sorted.txt

# Background process
HALshell> sleep 10 &

# Built-ins
HALshell> cd ~/Documents
HALshell> cd -           # return to previous directory
HALshell> history
HALshell> help
```

## Project Structure

```
├── main.c        # REPL loop — prompt, read, parse, execute
├── parser.c      # Tokeniser: splits input into Pipeline/Command structs
├── executor.c    # Runs pipelines: forks, wires pipes, applies redirections
├── builtins.c    # cd, history, help implementations
├── signals.c     # SIGINT and SIGCHLD handlers
├── history.c     # Circular buffer history
├── input.c       # Prompt display and line reading
├── halshell.h    # Shared types, constants, and prototypes
└── Makefile
```

## Key Design Decisions

**Why built-ins can't use `execvp`:** Commands like `cd` must run inside the shell process itself. If forked, `chdir()` would only affect the child's address space and the shell's working directory would remain unchanged.

**Zombie prevention:** Background children are reaped in a `SIGCHLD` handler using `waitpid(-1, &status, WNOHANG)` in a loop, since multiple children may finish between signal deliveries.

**Pipeline file descriptor management:** Each child closes all pipe ends it doesn't use after `dup2`-ing the ones it does. This ensures `EOF` propagates correctly through the pipeline when upstream processes finish.

## Tech Stack

- C (C99)
- POSIX APIs: `fork`, `execvp`, `pipe`, `dup2`, `waitpid`, `sigaction`, `chdir`
- Linux

## Resume Bullets (XYZ Format)

```
HALShell — Unix Shell Implementation
C, POSIX APIs, Linux Systems Programming

• Designed and built a fully functional Unix shell from scratch supporting
  multi-stage pipelines, I/O redirection, background jobs, and 4 built-in commands

• Prevented zombie processes across all background jobs by installing a
  SIGCHLD handler that reaps finished children using WNOHANG waitpid loops

• Enabled Ctrl+C to kill foreground children without terminating the shell
  by intercepting SIGINT with sigaction and tracking foreground child state

• Implemented multi-command pipelines by creating N-1 anonymous pipes and
  carefully closing all unused file descriptor ends across N forked processes

• Built cd with previous-directory support (cd -) using chdir() as a shell
  built-in, since exec-based commands cannot modify the parent shell's state
```
