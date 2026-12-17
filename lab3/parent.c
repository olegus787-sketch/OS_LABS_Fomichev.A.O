#include "io.h"
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/random.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#include "ipc.h"
#include <time.h>
#include <sys/mman.h>

static int open_outputs(int files[2], struct line *line)
{
    struct stat info[2];
    for (int i = 0; i < 2; ++i) {
        if (read_line(line, 1) != 1 || line->len == 0)
            return fail("expected two nonempty output paths");
        files[i] = open(line->data, O_WRONLY | O_CREAT | O_CLOEXEC, 0666);
        if (files[i] < 0 || fstat(files[i], &info[i]) < 0)
            return fail("cannot open or inspect output file");
    }
    if (info[0].st_dev == info[1].st_dev && info[0].st_ino == info[1].st_ino)
        return fail("output files must be different");
    for (int i = 0; i < 2; ++i)
        if (S_ISREG(info[i].st_mode) && ftruncate(files[i], 0) < 0)
            return fail("cannot clear output file");
    return 0;
}

static int choose_child(void)
{
    unsigned char byte;
    for (;;) {
        ssize_t n = getrandom(&byte, 1, 0);
        if (n < 0 && errno == EINTR)
            continue;
        if (n != 1)
            return fail("cannot get a random byte");
        if (byte < 255)
            return byte < 204 ? 0 : 1;
    }
}

static int wait_empty(sem_t *empty, pid_t pid)
{
    for (;;) {
        struct timespec until;
        if (clock_gettime(CLOCK_REALTIME, &until) < 0)
            return fail("clock_gettime failed");
        ++until.tv_sec;
        if (sem_timedwait(empty, &until) == 0)
            return 0;
        if (errno == EINTR)
            continue;
        if (errno != ETIMEDOUT)
            return fail("sem_timedwait failed");
        siginfo_t info = {0};
        if (waitid(P_PID, pid, &info, WEXITED | WNOHANG | WNOWAIT) < 0) {
            if (errno == EINTR)
                continue;
            return fail("waitid failed");
        }
        if (info.si_pid)
            return fail("child exited during transfer");
    }
}

static int send_line(struct channel *ch, pid_t pid, const struct line *line)
{
    size_t pos = 0;
    struct block *b = ch->mem;
    do {
        if (wait_empty(ch->empty, pid) < 0)
            return -1;
        b->len = 0;
        b->kind = STOP;
        if (line) {
            while (pos < line->len && b->len < sizeof(b->data))
                b->data[b->len++] = line->data[pos++];
            b->kind = pos == line->len ? LAST : MORE;
        }
        if (sem_post(ch->full) < 0)
            return fail("parent: sem_post failed");
    } while (line && pos < line->len);
    return 0;
}
static int wait_child(pid_t pid)
{
    int status;
    while (waitpid(pid, &status, 0) < 0)
        if (errno != EINTR)
            return fail("cannot wait for child");
    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0)
        return fail("child finished with an error");
    return 0;
}

int main(void)
{
    struct line line = {0};
    struct channel ch[2] = {0};
    int files[2] = {-1, -1};
    pid_t pid[2] = {0};
    int error = open_outputs(files, &line);
    for (int i = 0; i < 2 && !error; ++i) {
        error = create_channel(&ch[i], i);
        if (error)
            break;
        pid[i] = fork();
        if (pid[i] < 0)
            error = fail("fork failed");
        if (pid[i] == 0) {
            int bad = release(&ch[1-i]);
            if (close(files[1-i]) < 0)
                bad = fail("child: close failed");
            bad |= consume(&ch[i], files[i]);
            if (close(files[i]) < 0)
                bad = fail("cannot close output");
            bad |= release(&ch[i]);
            _exit(bad != 0);
        }
    }
    for (int i = 0; i < 2; ++i)
        if (files[i] >= 0 && close(files[i]) < 0)
            error = fail("cannot close file");

    while (!error) {
        int state = read_line(&line, 1);
        if (state <= 0) {
            error = state;
            break;
        }
        int i = choose_child();
        error = i < 0 || send_line(&ch[i], pid[i], &line) < 0;
    }
    for (int i = 0; i < 2; ++i) {
        if (pid[i] > 0) {
            if (send_line(&ch[i], pid[i], NULL) < 0) {
                error = 1;
                if (kill(pid[i], SIGKILL) < 0 && errno != ESRCH)
                    fail("cannot stop child");
            }
            error |= wait_child(pid[i]);
        }
        error |= release(&ch[i]);
    }
    if (line.data && munmap(line.data, line.capacity) < 0)
        error = fail("parent: munmap failed");
    return error != 0;
}
