#include "net.h"
#include <fcntl.h>
#include <signal.h>
#include <string.h>
#include <sys/sendfile.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <errno.h>

#define WORKERS 3

void handle(int fd, char *request)
{
    const char *list = "lab1.txt\nlab2.txt\nlab3.txt\n";
    if (strcmp(request, "list") == 0) {
        dprintf(fd, "OK %zu\n%s", strlen(list), list);
        return;
    }

    /* 只允许取这三份资料，不把用户输入拼成任意路径。 */
    const char *path;
    if (strcmp(request, "get lab1.txt") == 0) path = "lab1.txt";
    else if (strcmp(request, "get lab2.txt") == 0) path = "lab2.txt";
    else if (strcmp(request, "get lab3.txt") == 0) path = "lab3.txt";
    else {
        dprintf(fd, "ERR 请用 list 查看允许下载的资料\n");
        return;
    }

    int file = open(path, O_RDONLY | O_NOFOLLOW | O_NONBLOCK);
    struct stat info;
    if (file < 0 || fstat(file, &info) < 0 || !S_ISREG(info.st_mode)) {
        if (file >= 0) close(file);
        dprintf(fd, "ERR 资料不可用\n");
        return;
    }
    off_t left = info.st_size;
    dprintf(fd, "OK %lld\n", (long long)left);
    while (left > 0) {
        ssize_t n = sendfile(fd, file, NULL, left > 65536 ? 65536 : (size_t)left);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) break;
        left -= n;
    }
    close(file);
}

/* fork 后子进程共享同一个监听套接字，每次只由一个进程接到连接。 */
static void worker(int listener)
{
    for (;;) {
        int fd = accept(listener, NULL, NULL);
        if (fd < 0) {
            if (errno == EINTR || errno == ECONNABORTED) continue;
            _exit(1);
        }
        printf("子进程 PID=%ld 接手 fd=%d\n", (long)getpid(), fd);
        serve(fd);
        close(fd);
    }
}

int main(void)
{
    setvbuf(stdout, NULL, _IOLBF, 0);
    signal(SIGPIPE, SIG_IGN);
    int listener = listen_local();
    if (listener < 0) return 1;

    /* 父进程统一处理 Ctrl+C、停止请求和子进程退出。 */
    sigset_t events;
    sigemptyset(&events);
    sigaddset(&events, SIGINT);
    sigaddset(&events, SIGTERM);
    sigaddset(&events, SIGCHLD);
    sigprocmask(SIG_BLOCK, &events, NULL);
    pid_t children[WORKERS];
    int started = 0;
    for (int i = 0; i < WORKERS; i++) {
        pid_t pid = fork();
        if (pid < 0) {
            perror("fork");
            break;
        }
        if (pid == 0) {
            signal(SIGINT, SIG_IGN);
            sigprocmask(SIG_UNBLOCK, &events, NULL);
            worker(listener);
        }
        children[started++] = pid;
        printf("启动 PID=%ld\n", (long)pid);
    }
    close(listener);
    int sig = 0;
    if (started == WORKERS) {
        printf("ProcessFiles 127.0.0.1:%d  父进程=%ld\n", PORT, (long)getpid());
        sigwait(&events, &sig);
    }
    for (int i = 0; i < started; i++) kill(children[i], SIGTERM);
    for (int i = 0; i < started; i++) waitpid(children[i], NULL, 0);
    puts("子进程已回收");
    return sig == SIGINT || sig == SIGTERM ? 0 : 1;
}
