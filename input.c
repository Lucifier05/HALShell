// input.c  –  prompt display and line reading

#include "halshell.h"

// Print a colourful prompt: user@host:cwd HALshell>
void show_prompt(void)
{
    char cwd[512];
    char hostname[128];
    struct passwd *pw = getpwuid(getuid());

    const char *user = pw ? pw->pw_name : "user";
    if (gethostname(hostname, sizeof(hostname)) != 0)
        strncpy(hostname, "localhost", sizeof(hostname));

    if (getcwd(cwd, sizeof(cwd)) == NULL)
        strncpy(cwd, "?", sizeof(cwd));

    // Shorten home directory to '~'
    const char *home = getenv("HOME");
    char display_cwd[512];
    if (home && strncmp(cwd, home, strlen(home)) == 0)
        snprintf(display_cwd, sizeof(display_cwd), "~%s", cwd + strlen(home));
    else
        strncpy(display_cwd, cwd, sizeof(display_cwd));

    printf(CLR_GREEN "%s@%s" CLR_RESET ":" CLR_CYAN "%s" CLR_RESET
           " " CLR_YELLOW SHELL_NAME ">" CLR_RESET " ",
           user, hostname, display_cwd);
    fflush(stdout);
}

// Read a full line from stdin; returns heap-allocated string or NULL on EOF.
char *read_input(void)
{
    char  *buf  = NULL;
    size_t size = 0;
    ssize_t len = getline(&buf, &size, stdin);

    if (len == -1)          // EOF or error
    {
        free(buf);
        return NULL;
    }

    // Strip trailing newline
    if (len > 0 && buf[len - 1] == '\n')
        buf[len - 1] = '\0';

    return buf;
}
