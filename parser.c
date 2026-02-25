// parser.c  –  tokenise and parse a command line into a Pipeline struct.
//
// Supports:
//   • Multi-segment pipelines:  cmd1 | cmd2 | cmd3
//   • Input redirection:        cmd < infile
//   • Output redirection:       cmd > outfile   or   cmd >> outfile
//   • Background execution:     cmd &
//   • Any combination of above: cat file.txt | grep foo > out.txt &

#include "halshell.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

// ── helpers ───────────────────────────────────────────────────────────────────

// Trim leading/trailing whitespace in-place; returns pointer to first non-space.
char *trim(char *s)
{
    while (*s == ' ' || *s == '\t') s++;
    char *end = s + strlen(s) - 1;
    while (end > s && (*end == ' ' || *end == '\t' || *end == '\n')) *end-- = '\0';
    return s;
}

// Duplicate a string safely (exits on OOM).
static char *xstrdup(const char *s)
{
    char *p = strdup(s);
    if (!p) { perror("strdup"); exit(1); }
    return p;
}

// ── parse one command segment (no pipes) ─────────────────────────────────────
// Returns 0 on success, -1 on error.
static int parse_command(char *segment, Command *cmd)
{
    memset(cmd, 0, sizeof(*cmd));

    char *token;
    char *rest = segment;

    while ((token = strtok_r(rest, " \t", &rest)) != NULL)
    {
        // Input redirection
        if (strcmp(token, "<") == 0)
        {
            token = strtok_r(rest, " \t", &rest);
            if (!token) { fprintf(stderr, SHELL_NAME ": expected filename after '<'\n"); return -1; }
            cmd->input_file = xstrdup(token);
        }
        // Output redirection (append)
        else if (strcmp(token, ">>") == 0)
        {
            token = strtok_r(rest, " \t", &rest);
            if (!token) { fprintf(stderr, SHELL_NAME ": expected filename after '>>'\n"); return -1; }
            cmd->output_file = xstrdup(token);
            cmd->append = 1;
        }
        // Output redirection (truncate)
        else if (strcmp(token, ">") == 0)
        {
            token = strtok_r(rest, " \t", &rest);
            if (!token) { fprintf(stderr, SHELL_NAME ": expected filename after '>'\n"); return -1; }
            cmd->output_file = xstrdup(token);
            cmd->append = 0;
        }
        // Background flag
        else if (strcmp(token, "&") == 0)
        {
            cmd->background = 1;
        }
        // Regular argument
        else
        {
            if (cmd->argc >= MAX_ARGS - 1)
            {
                fprintf(stderr, SHELL_NAME ": too many arguments\n");
                return -1;
            }
            cmd->args[cmd->argc++] = xstrdup(token);
        }
    }

    cmd->args[cmd->argc] = NULL; // execvp requires NULL terminator

    if (cmd->argc == 0)
    {
        fprintf(stderr, SHELL_NAME ": empty command segment\n");
        return -1;
    }

    return 0;
}

// ── public: parse full input line into a Pipeline ────────────────────────────
// Returns number of command segments on success, -1 on error.
int parse_input(char *input, Pipeline *pl)
{
    memset(pl, 0, sizeof(*pl));

    // Check for background '&' at the very end of the whole line
    // (strip it so individual segments don't see it)
    char line[MAX_INPUT];
    strncpy(line, input, MAX_INPUT - 1);
    line[MAX_INPUT - 1] = '\0';

    char *end = line + strlen(line) - 1;
    while (end > line && (*end == ' ' || *end == '\t')) end--;
    if (*end == '&')
    {
        *end = '\0';
        pl->background = 1;
    }

    // Split on '|'
    char *segment;
    char *rest = line;
    int   count = 0;

    while ((segment = strtok_r(rest, "|", &rest)) != NULL)
    {
        segment = trim(segment);
        if (count >= MAX_PIPES)
        {
            fprintf(stderr, SHELL_NAME ": too many pipes\n");
            return -1;
        }
        if (parse_command(segment, &pl->cmds[count]) < 0)
            return -1;

        // Propagate background flag to each segment
        pl->cmds[count].background = pl->background;
        count++;
    }

    pl->count = count;
    return count;
}

// ── free all heap memory inside a Pipeline ───────────────────────────────────
void free_pipeline(Pipeline *pl)
{
    for (int i = 0; i < pl->count; i++)
    {
        Command *cmd = &pl->cmds[i];
        for (int j = 0; j < cmd->argc; j++)
            free(cmd->args[j]);
        if (cmd->input_file)  free(cmd->input_file);
        if (cmd->output_file) free(cmd->output_file);
    }
}
