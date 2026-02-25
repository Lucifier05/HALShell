// executor.c  –  run a Pipeline (single command or multi-stage pipe).
//
// Key behaviours:
//   • Single command:   fork → optional I/O redirection → execvp
//   • Pipeline:         create N-1 pipes, fork N children, wire them up
//   • Background (&):   parent doesn't wait; SIGCHLD handler reaps later
//   • Foreground:       parent waits and reports exit status

#include "halshell.h"

// ── forward declarations ──────────────────────────────────────────────────────
static void exec_single(Command *cmd);

// ── helpers ───────────────────────────────────────────────────────────────────

// Apply I/O redirections for a single Command inside the child process.
// Calls exit(1) on any error so the child never continues with bad FDs.
static void apply_redirections(Command *cmd)
{
    if (cmd->input_file)
    {
        int fd = open(cmd->input_file, O_RDONLY);
        if (fd < 0)
        {
            perror(cmd->input_file);
            exit(1);
        }
        if (dup2(fd, STDIN_FILENO) < 0) { perror("dup2 stdin"); exit(1); }
        close(fd);
    }

    if (cmd->output_file)
    {
        int flags = O_WRONLY | O_CREAT | (cmd->append ? O_APPEND : O_TRUNC);
        int fd = open(cmd->output_file, flags, 0644);
        if (fd < 0)
        {
            perror(cmd->output_file);
            exit(1);
        }
        if (dup2(fd, STDOUT_FILENO) < 0) { perror("dup2 stdout"); exit(1); }
        close(fd);
    }
}

// ── built-in check ─────────────────────────────────────────────────────────── 
int is_builtin(const char *name)
{
    return (strcmp(name, "cd")      == 0 ||
            strcmp(name, "help")    == 0 ||
            strcmp(name, "history") == 0 ||
            strcmp(name, "exit")    == 0 ||
            strcmp(name, "quit")    == 0 ||
            strcmp(name, "shutdown")== 0);
}

int execute_builtin(Command *cmd)
{
    if (strcmp(cmd->args[0], "cd")   == 0) return builtin_cd(cmd);
    if (strcmp(cmd->args[0], "help") == 0) return builtin_help();
    return 0;
}

// ── execute a pipeline ────────────────────────────────────────────────────────
int execute_pipeline(Pipeline *pl)
{
    int n = pl->count;

    // ── single command (no pipes) ─────────────────────────────────────────────
    if (n == 1)
    {
        Command *cmd = &pl->cmds[0];

        // Built-ins run directly in the shell process (no fork needed)
        if (is_builtin(cmd->args[0]))
            return execute_builtin(cmd);

        // External command
        child_running = 1;
        pid_t pid = fork();
        if (pid < 0)  { perror("fork"); return -1; }

        if (pid == 0)
        {
            // Child: restore default SIGINT so Ctrl-C kills it normally
            signal(SIGINT, SIG_DFL);
            apply_redirections(cmd);
            execvp(cmd->args[0], cmd->args);
            // execvp only returns on failure
            fprintf(stderr, SHELL_NAME ": %s: command not found\n", cmd->args[0]);
            exit(127);
        }

        // Parent
        if (pl->background)
        {
            printf("[bg] PID %d\n", pid);
        }
        else
        {
            int status;
            waitpid(pid, &status, 0);
            child_running = 0;
            if (WIFEXITED(status) && WEXITSTATUS(status) != 0)
                printf(SHELL_NAME ": process exited with status %d\n",
                       WEXITSTATUS(status));
        }
        return 0;
    }

    // ── multi-command pipeline:  cmd0 | cmd1 | ... | cmd(n-1) ────────────────
    //
    // We create (n-1) pipes and fork n children.
    // Each child inherits the read end of the previous pipe as stdin
    // and the write end of its own pipe as stdout.

    // Allocate pipe file-descriptor pairs
    int pipes[MAX_PIPES - 1][2];
    for (int i = 0; i < n - 1; i++)
    {
        if (pipe(pipes[i]) < 0) { perror("pipe"); return -1; }
    }

    pid_t pids[MAX_PIPES];

    for (int i = 0; i < n; i++)
    {
        Command *cmd = &pl->cmds[i];

        pids[i] = fork();
        if (pids[i] < 0) { perror("fork"); return -1; }

        if (pids[i] == 0)
        {
            // ── child i ──────────────────────────────────────────────────────
            signal(SIGINT, SIG_DFL);

            // Wire stdin to read end of previous pipe (not for first command)
            if (i > 0)
            {
                if (dup2(pipes[i - 1][0], STDIN_FILENO) < 0)
                    { perror("dup2 pipe stdin"); exit(1); }
            }

            // Wire stdout to write end of our pipe (not for last command)
            if (i < n - 1)
            {
                if (dup2(pipes[i][1], STDOUT_FILENO) < 0)
                    { perror("dup2 pipe stdout"); exit(1); }
            }

            // Close ALL pipe ends in the child — we've dup2'd what we need
            for (int j = 0; j < n - 1; j++)
            {
                close(pipes[j][0]);
                close(pipes[j][1]);
            }

            // Apply any explicit file redirections (overrides pipe wiring)
            apply_redirections(cmd);

            execvp(cmd->args[0], cmd->args);
            fprintf(stderr, SHELL_NAME ": %s: command not found\n", cmd->args[0]);
            exit(127);
        }
    }

    // ── parent: close all pipe ends and wait ─────────────────────────────────
    for (int i = 0; i < n - 1; i++)
    {
        close(pipes[i][0]);
        close(pipes[i][1]);
    }

    if (!pl->background)
    {
        for (int i = 0; i < n; i++)
            waitpid(pids[i], NULL, 0);
    }
    else
    {
        printf("[bg pipeline] %d processes\n", n);
    }

    return 0;
}
