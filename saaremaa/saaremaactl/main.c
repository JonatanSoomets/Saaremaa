#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>

#define IPC_SOCKET_PATH "/tmp/saaremaa.sock"

static int ipc_send(const char *cmd) {
    int fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd < 0) {
        perror("socket");
        return 1;
    }

    struct sockaddr_un addr = {0};
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, IPC_SOCKET_PATH, sizeof(addr.sun_path) - 1);

    if (connect(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("connect");
        close(fd);
        return 1;
    }

    send(fd, cmd, strlen(cmd), 0);
    shutdown(fd, SHUT_WR);

    char buf[4096];
    ssize_t n = recv(fd, buf, sizeof(buf) - 1, 0);
    if (n > 0) {
        buf[n] = '\0';
        printf("%s\n", buf);
    }

    close(fd);
    return 0;
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: saaremaactl <command> [args...]\n");
        fprintf(stderr, "Commands:\n");
        fprintf(stderr, "  list-windows         List all windows as JSON\n");
        fprintf(stderr, "  focus <id>           Focus window by id\n");
        fprintf(stderr, "  workspace <n>        Switch to workspace n\n");
        return 1;
    }

    if (strcmp(argv[1], "list-windows") == 0) {
        return ipc_send("list-windows");
    } else if (strcmp(argv[1], "focus") == 0) {
        if (argc < 3) {
            fprintf(stderr, "Usage: saaremaactl focus <id>\n");
            return 1;
        }
        char cmd[256];
        snprintf(cmd, sizeof(cmd), "focus %s", argv[2]);
        return ipc_send(cmd);
    } else if (strcmp(argv[1], "workspace") == 0) {
        if (argc < 3) {
            fprintf(stderr, "Usage: saaremaactl workspace <n>\n");
            return 1;
        }
        char cmd[256];
        snprintf(cmd, sizeof(cmd), "workspace %s", argv[2]);
        return ipc_send(cmd);
    } else {
        fprintf(stderr, "Unknown command: %s\n", argv[1]);
        return 1;
    }
}
