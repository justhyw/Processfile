#include "net.h"
#include <netinet/in.h>

/* 只在本机演示。客户端与服务器使用同一地址。 */
static struct sockaddr_in local_address(void)
{
    struct sockaddr_in addr = {
        .sin_family = AF_INET,
        .sin_port = htons(PORT),
        .sin_addr.s_addr = htonl(INADDR_LOOPBACK)
    };
    return addr;
}

int listen_local(void)
{
    struct sockaddr_in addr = local_address();
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) return -1;
    int yes = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));
    if (bind(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0 ||
        listen(fd, 10) < 0) {
        perror("bind/listen");
        close(fd);
        return -1;
    }
    return fd;
}

int connect_local(void)
{
    struct sockaddr_in addr = local_address();
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) return -1;
    if (connect(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("connect");
        close(fd);
        return -1;
    }
    return fd;
}
