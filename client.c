#include "net.h"
#include <string.h>
#include <signal.h>

int main(int argc, char **argv)
{
    if (argc != 2 || strlen(argv[1]) >= SIZE || strpbrk(argv[1], "\r\n")) {
        fprintf(stderr, "用法：./client list 或 ./client \"get lab1.txt\"，请求限一行、最多511字节\n");
        return 1;
    }
    signal(SIGPIPE, SIG_IGN);
    int fd = connect_local();
    if (fd < 0) return 1;
    if (dprintf(fd, "%s\n", argv[1]) < 0) return 1;

    /* 第一行是 OK 字节数 或 ERR 原因。正文可以有换行。 */
    FILE *in = fdopen(fd, "r");
    char header[SIZE], buf[4096];
    if (!in || !fgets(header, sizeof(header), in)) {
        fprintf(stderr, "未收到回复\n");
        return 1;
    }
    long long left;
    if (sscanf(header, "OK %lld", &left) != 1 || left < 0) {
        fputs(header, stderr);
        return 1;
    }
    while (left > 0) {
        size_t want = left > 4096 ? sizeof(buf) : (size_t)left;
        size_t n = fread(buf, 1, want, in);
        if (n == 0 || fwrite(buf, 1, n, stdout) != n) {
            fprintf(stderr, "传输中断\n");
            return 1;
        }
        left -= n;
    }
    fclose(in);
    return fflush(stdout) != 0;
}
