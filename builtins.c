// builtins.c  –  built-in command implementations
//
// Built-ins must run inside the shell process itself because they need to
// modify shell state (e.g. cd changes the shell's working directory).
// If they were forked, the change would only affect the child and disappear.

#include "halshell.h"

// ── cd ────────────────────────────────────────────────────────────────────────
// Usage:  cd [directory]
//   cd          → go to $HOME
//   cd -        → go to previous directory
//   cd <path>   → go to path
int builtin_cd(Command *cmd)
{
    static char prev_dir[512] = "";   // remember last directory for 'cd -'
    char  cur_dir[512];
    const char *target;

    // Save current directory before changing
    if (getcwd(cur_dir, sizeof(cur_dir)) == NULL)
        cur_dir[0] = '\0';

    if (cmd->argc < 2 || strcmp(cmd->args[1], "~") == 0)
    {
        // No argument or '~': go home
        target = getenv("HOME");
        if (!target) { fprintf(stderr, "cd: HOME not set\n"); return 1; }
    }
    else if (strcmp(cmd->args[1], "-") == 0)
    {
        // 'cd -': return to previous directory
        if (prev_dir[0] == '\0')
        {
            fprintf(stderr, "cd: no previous directory\n");
            return 1;
        }
        target = prev_dir;
        printf("%s\n", target);   // bash convention: print the path on 'cd -'
    }
    else
    {
        target = cmd->args[1];
    }

    if (chdir(target) != 0)
    {
        fprintf(stderr, "cd: %s: %s\n", target, strerror(errno));
        return 1;
    }

    // Update OLDPWD / prev_dir
    strncpy(prev_dir, cur_dir, sizeof(prev_dir) - 1);
    prev_dir[sizeof(prev_dir) - 1] = '\0';

    return 0;
}

// ── history ───────────────────────────────────────────────────────────────────
int builtin_history(Command *cmd, History *hist)
{
    (void)cmd;   // unused for now (could add 'history -c' etc.)
    history_print(hist);
    return 0;
}

// ── help ──────────────────────────────────────────────────────────────────────
int builtin_help(void)
{
    printf(CLR_YELLOW "\n  HALShell — Built-in Commands\n" CLR_RESET);
    printf("  ─────────────────────────────────────────────\n");
    printf("  cd [dir]     Change directory (cd - for prev)\n");
    printf("  history      Show command history\n");
    printf("  help         Show this help message\n");
    printf("  exit         Exit the shell\n");
    printf("  quit         Exit the shell\n");
    printf("  shutdown     Exit the shell\n");
    printf("\n  External commands, pipes, redirection, and background (&) are\n");
    printf("  all supported.  Examples:\n");
    printf("    ls -la | grep .c | wc -l\n");
    printf("    cat file.txt | sort > sorted.txt\n");
    printf("    sleep 5 &\n");
    printf("    grep -r foo . > results.txt 2>&1\n\n");
    return 0;
}
