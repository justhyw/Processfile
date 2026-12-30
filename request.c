#include "net.h"
#include <sys/time.h>

/* 一次连接只处理一行。限制等待时间，避免空连接一直占用工作者。 */
void serve(int fd)
{
    struct timeval timeout = {.tv_sec = 5};
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
    setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));
    char line[SIZE];
    for (int i = 0; i < SIZE; i++) {
        if (read(fd, &line[i], 1) != 1) return;
        if (line[i] == '\n') {
            line[i] = '\0';
            handle(fd, line);
            return;
        }
        if (line[i] == '\0' || line[i] == '\r') break;
    }
    dprintf(fd, "ERR 请求格式错误或过长\n");
}
