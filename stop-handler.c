#ifndef _DEFAULT_SOURCE
#define _DEFAULT_SOURCE
#endif

#include <signal.h>
#include <stddef.h>
#include <unistd.h>

#include "headers/stop-handler.h"

#define STOP_SIGNALS_COUNT (4)

static const int stop_signals[STOP_SIGNALS_COUNT] = {SIGINT, SIGTERM, SIGHUP, SIGQUIT};
static volatile pid_t running_group = 0;
static const char * volatile given_file = NULL;
static const char * volatile given_directory = NULL;

static void stop(int signal_number)
{
    if (running_group > 0) {
        kill(-running_group, SIGKILL);
    }
    if (given_file != NULL) {
        unlink(given_file);
    }
    if (given_directory != NULL) {
        rmdir(given_directory);
    }
    signal(signal_number, SIG_DFL);
    raise(signal_number);
}

void stop_handler_install(void)
{
    unsigned int i;

    for (i = 0; i < STOP_SIGNALS_COUNT; ++i) {
        /* the signals are ignored e.g. under nohup */
        if (signal(stop_signals[i], stop) == SIG_IGN) {
            signal(stop_signals[i], SIG_IGN);
        }
    }
}

void stop_handler_set_group(pid_t group)
{
    running_group = group;
}

void stop_handler_set_given_file(const char * filename)
{
    given_file = filename;
}

void stop_handler_set_given_directory(const char * directory)
{
    given_directory = directory;
}
