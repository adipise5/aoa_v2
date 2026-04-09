/*
 * host_entry.c - simple POSIX entry that calls the project's app_main()
 * Keeps the process alive while background "tasks" (pthread-based) run.
 */
#include <stdio.h>
#include <unistd.h>

/* declare app_main from main/main.c */
void app_main(void);

int main(int argc, char **argv)
{
    printf("[HOST] Starting AoA host simulation.\n");
    app_main();

    /* Keep process alive while tasks run. Press Ctrl-C to exit. */
    for (;;) {
        sleep(1);
    }
    return 0;
}
