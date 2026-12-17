#include "io.h"
#include "ipc.h"
#include <errno.h>
#include <sys/mman.h>
#include <unistd.h>

/* Reverse the bytes in the half-open interval [begin, end). */
static void reverse(char *data, size_t begin, size_t end)
{
    while (end - begin > 1) {
        --end;
        char tmp = data[begin];
        data[begin++] = data[end];
        data[end] = tmp;
    }
}

static void reverse_utf8(struct line *line)
{
    size_t start = 0;
    while (start < line->len) {
        size_t next = start + 1;
        while (next < line->len &&
               ((unsigned char)line->data[next] & 0xC0) == 0x80)
            ++next;
        reverse(line->data, start, next);
        start = next;
    }
    reverse(line->data, 0, line->len);
}


int consume(struct channel *ch, int output)
{
    struct line line = {0};
    int result = -1;
    for (;;) {
        while (sem_wait(ch->full) < 0) {
            if (errno != EINTR) {
                fail("child: sem_wait failed");
                goto done;
            }
        }
        enum kind kind = ch->mem->kind;
        if (kind == STOP) {
            result = 0;
            break;
        }
        for (size_t i = 0; i < ch->mem->len; ++i) {
            if (line.len == line.capacity && grow(&line) < 0)
                goto done;
            line.data[line.len++] = ch->mem->data[i];
        }
        if (sem_post(ch->empty) < 0) {
            fail("child: sem_post failed");
            break;
        }
        if (kind == LAST) {
            reverse_utf8(&line);
            if (write_line(output, &line) < 0) {
                fail("child: cannot write output");
                break;
            }
            line.len = 0;
        }
    }
done:
    if (line.data && munmap(line.data, line.capacity) < 0)
        result = fail("child: munmap failed");
    return result;
}
