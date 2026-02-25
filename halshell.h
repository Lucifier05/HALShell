#ifndef HALSHELL_H
#define HALSHELL_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <signal.h>
#include <errno.h>
#include <pwd.h>

// ── Constants ─────────────────────────────────────────────────────────────────
#define MAX_INPUT        1024   // max characters in one input line
#define MAX_ARGS         64     // max arguments per command
#define MAX_PIPES        16     // max pipe segments in one command
#define HISTORY_SIZE     20     // number of history entries to keep
#define SHELL_NAME       "HALshell"

// ── Colour codes for the prompt ───────────────────────────────────────────────
#define CLR_RESET  "\033[0m"
#define CLR_GREEN  "\033[1;32m"
#define CLR_CYAN   "\033[1;36m"
#define CLR_YELLOW "\033[1;33m"

// ── A single parsed command (one segment of a pipeline) ──────────────────────
typedef struct {
    char  *args[MAX_ARGS]; // NULL-terminated argument list
    int    argc;           // number of arguments
    char  *input_file;     // filename for '<' redirection (NULL if none)
    char  *output_file;    // filename for '>' redirection (NULL if none)
    int    append;         // 1 if '>>' was used, 0 otherwise
    int    background;     // 1 if '&' was present on the whole command line
} Command;

// ── A full pipeline (one or more commands joined by '|') ─────────────────────
typedef struct {
    Command cmds[MAX_PIPES];
    int     count;         // number of Command segments
    int     background;    // 1 if whole pipeline runs in background
} Pipeline;

// ── History ───────────────────────────────────────────────────────────────────
typedef struct {
    char  entries[HISTORY_SIZE][MAX_INPUT];
    int   count;           // total commands added (may exceed HISTORY_SIZE)
    int   head;            // index of oldest entry (circular buffer)
} History;

// ── Function prototypes ───────────────────────────────────────────────────────

// input.c
void   show_prompt(void);
char  *read_input(void);

// parser.c
int    parse_input(char *input, Pipeline *pl);
void   free_pipeline(Pipeline *pl);

// executor.c
int    execute_pipeline(Pipeline *pl);
int    execute_builtin(Command *cmd);
int    is_builtin(const char *name);

// builtins.c
int    builtin_cd(Command *cmd);
int    builtin_history(Command *cmd, History *hist);
int    builtin_help(void);

// signals.c
void   setup_signals(void);
void   sigchld_handler(int sig);
void   sigint_handler(int sig);

// history.c
void   history_add(History *hist, const char *line);
void   history_print(const History *hist);

// utils.c
void   free_args(char **args);
char  *trim(char *s);

// ── Globals (defined in main.c) ───────────────────────────────────────────────
extern History shell_history;
extern volatile sig_atomic_t child_running; // 1 while a foreground child is alive

#endif // HALSHELL_H
