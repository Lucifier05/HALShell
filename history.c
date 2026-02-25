// history.c  –  circular-buffer command history

#include "halshell.h"

// Add a command line to the history buffer.
// Uses a circular buffer so old entries are overwritten after HISTORY_SIZE entries.
void history_add(History *hist, const char *line)
{
    int slot = hist->count % HISTORY_SIZE;
    strncpy(hist->entries[slot], line, MAX_INPUT - 1);
    hist->entries[slot][MAX_INPUT - 1] = '\0';
    hist->count++;
}

// Print all stored history entries with line numbers (like bash 'history').
void history_print(const History *hist)
{
    if (hist->count == 0)
    {
        printf("  (no history yet)\n");
        return;
    }

    // How many entries are actually stored?
    int stored = hist->count < HISTORY_SIZE ? hist->count : HISTORY_SIZE;

    // The oldest entry sits at (count % HISTORY_SIZE) when the buffer is full,
    // or at index 0 when it isn't full yet.
    int start_index = hist->count <= HISTORY_SIZE ? 0 : hist->count % HISTORY_SIZE;
    int first_num   = hist->count - stored + 1;   // command number of oldest entry

    for (int i = 0; i < stored; i++)
    {
        int slot = (start_index + i) % HISTORY_SIZE;
        printf("  %3d  %s\n", first_num + i, hist->entries[slot]);
    }
}
