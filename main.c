//  main.c  –  HALShell entry point
//
//  Ties together: signal setup, the REPL loop, history, and built-in dispatch.

#include "halshell.h"

// ── Globals ───────────────────────────────────────────────────────────────────
History                shell_history  = {{{0}}, 0, 0};
volatile sig_atomic_t  child_running  = 0;

// ── Main REPL loop ────────────────────────────────────────────────────────────
int main(void)
{
    setup_signals();   // install SIGINT / SIGCHLD handlers

    printf(CLR_GREEN "\n  Welcome to HALShell!\n" CLR_RESET);
    printf("  Type 'help' for a list of built-in commands.\n\n");

    while (1)
    {
        show_prompt();

        char *input = read_input();
        if (!input)               // EOF (Ctrl-D)
        {
            printf("\n" SHELL_NAME ": goodbye.\n");
            break;
        }

        char *trimmed = trim(input);
        if (strlen(trimmed) == 0) // blank line
        {
            free(input);
            continue;
        }

        // Save to history before parsing (so even failed commands are recorded)
        history_add(&shell_history, trimmed);

        // ── Parse ─────────────────────────────────────────────────────────────
        Pipeline pl;
        memset(&pl, 0, sizeof(pl));

        if (parse_input(trimmed, &pl) < 0)
        {
            fprintf(stderr, SHELL_NAME ": parse error\n");
            free(input);
            continue;
        }

        // ── Built-ins that need shell state (history, exit) ───────────────────
        Command *first = &pl.cmds[0];

        if (strcmp(first->args[0], "exit")     == 0 ||
            strcmp(first->args[0], "shutdown") == 0 ||
            strcmp(first->args[0], "quit")     == 0)
        {
            printf(SHELL_NAME ": terminating ...\n");
            free_pipeline(&pl);
            free(input);
            break;
        }

        if (strcmp(first->args[0], "history") == 0)
        {
            builtin_history(first, &shell_history);
            free_pipeline(&pl);
            free(input);
            continue;
        }

        // ── All other commands (built-ins + external) go through executor ─────
        execute_pipeline(&pl);

        free_pipeline(&pl);
        free(input);
    }

    return 0;
}
