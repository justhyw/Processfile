#!/bin/sh
set -eu
make
tmp=$(mktemp -d)
pid=''
cleanup() {
    if [ -n "$pid" ]; then
        kill -TERM "$pid" 2>/dev/null || true
        wait "$pid" || true
    fi
    cd /
    rm -rf "$tmp"
}
trap cleanup EXIT
cp server client lab?.txt "$tmp/"
cd "$tmp"
./server >server.log 2>&1 &
pid=$!
i=0
until grep -q 'ProcessFiles 127' server.log; do
    i=$((i+1))
    if [ "$i" -ge 50 ]; then cat server.log; exit 1; fi
    sleep 0.1
done

echo '目录列表'
./client list >names
cat names
printf 'lab1.txt\nlab2.txt\nlab3.txt\n' >expected
cmp names expected
./client 'get lab2.txt' >copy
cat copy
cmp lab2.txt copy
if ./client 'get ../server.c' 2>error; then exit 1; fi
grep -q 'ERR' error
# 只在临时目录里测试空文件、跨块传输和不可用资料。
: >lab1.txt
dd if=/dev/zero of=lab2.txt bs=1024 count=130 2>/dev/null
mv lab3.txt absent
./client 'get lab1.txt' >empty &
a=$!
./client 'get lab2.txt' >large &
b=$!
wait "$a"
wait "$b"
cmp lab1.txt empty
cmp lab2.txt large
if ./client 'get lab3.txt' 2>error; then exit 1; fi
test "$(grep -c '^启动 PID=' server.log)" -eq 3

kill -TERM "$pid"
wait "$pid"
pid=''
cat server.log
grep -q '已回收' server.log
echo 'PASS ProcessFiles  目录、下载、并发、空文件、大文件、非法路径和进程回收'
