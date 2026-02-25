// signals.c  –  signal handling
//
// SIGINT  (Ctrl-C):
//   • If a foreground child is running → do nothing in the parent; the
//     signal is delivered to the child's process group and kills it.
//   • If no child is running → just reprint the prompt on a new line.
//
// SIGCHLD:
//   • Reap any finished background children with WNOHANG so they don't
//     become zombies.  We loop because multiple children may finish between
//     two deliveries of the signal.

#include "halshell.h"

// Called when a child process changes state (exit, stop, etc.)
void sigchld_handler(int sig)
{
    (void)sig;
    int   status;
    pid_t pid;

    // WNOHANG: don't block; reap only children that have already exited
    while ((pid = waitpid(-1, &status, WNOHANG)) > 0)
    {
        if (WIFEXITED(status))
            printf("\n[bg] PID %d exited with status %d\n",
                   pid, WEXITSTATUS(status));
        else if (WIFSIGNALED(status))
            printf("\n[bg] PID %d killed by signal %d\n",
                   pid, WTERMSIG(status));
    }
}

// Called when user presses Ctrl-C
void sigint_handler(int sig)
{
    (void)sig;
    if (!child_running)
    {
        // No foreground child: just move to a new line and redisplay prompt
        printf("\n");
        show_prompt();
        fflush(stdout);
    }
    // If a foreground child IS running, the signal was already forwarded to
    // its process group by the kernel — we don't need to do anything here.
}

// Install all handlers at shell startup
void setup_signals(void)
{
    struct sigaction sa_chld, sa_int;

    // ── SIGCHLD ───────────────────────────────────────────────────────────────
    memset(&sa_chld, 0, sizeof(sa_chld));
    sa_chld.sa_handler = sigchld_handler;
    sigemptyset(&sa_chld.sa_mask);
    sa_chld.sa_flags = SA_RESTART;   // restart interrupted syscalls automatically
    sigaction(SIGCHLD, &sa_chld, NULL);

    // ── SIGINT ────────────────────────────────────────────────────────────────
    memset(&sa_int, 0, sizeof(sa_int));
    sa_int.sa_handler = sigint_handler;
    sigemptyset(&sa_int.sa_mask);
    sa_int.sa_flags = SA_RESTART;
    sigaction(SIGINT, &sa_int, NULL);

    // ── SIGTSTP (Ctrl-Z): ignore in shell itself ──────────────────────────────
    signal(SIGTSTP, SIG_IGN);
}
