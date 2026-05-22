#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include <wlr/util/log.h>

#include "server.h"

static struct saaremaa_server server;

static void sigint_handler(int sig) {
    (void)sig;
    wl_display_terminate(server.wl_display);
}

int main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;

    wlr_log_init(WLR_DEBUG, NULL);

    signal(SIGINT, sigint_handler);
    signal(SIGTERM, sigint_handler);
    signal(SIGPIPE, SIG_IGN);

    server_init(&server);
    server_run(&server);
    server_finish(&server);

    return 0;
}
