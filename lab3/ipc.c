#include "ipc.h"
#include "io.h"
#include <fcntl.h>
#include <sys/mman.h>
#include <unistd.h>

static void make_name(char *name, unsigned index)
{
    unsigned pid = getpid();
    name[6] = '0' + index;
    for (int i = 17; i >= 8; --i) {
        name[i] = '0' + pid % 10;
        pid /= 10;
    }
}

static sem_t *new_sem(char *name, unsigned value)
{
    sem_t *sem = sem_open(name, O_CREAT | O_EXCL, 0600, value);
    if (sem != SEM_FAILED && sem_unlink(name) < 0) {
        sem_close(sem);
        return SEM_FAILED;
    }
    return sem;
}

int create_channel(struct channel *ch, unsigned index)
{
    char name[] = "/lab3_0_0000000000_m";
    make_name(name, index);
    int fd = shm_open(name, O_RDWR | O_CREAT | O_EXCL, 0600);
    if (fd < 0)
        return fail("shm_open failed");
    /* fork inherits the mapping and both open semaphores. */
    if (shm_unlink(name) < 0 || ftruncate(fd, sizeof(struct block)) < 0) {
        close(fd);
        return fail("cannot prepare shared memory");
    }
    ch->mem = mmap(NULL, sizeof(struct block), PROT_READ | PROT_WRITE,
                   MAP_SHARED, fd, 0);
    if (close(fd) < 0 || ch->mem == MAP_FAILED)
        return fail("cannot map or close shared memory");
    name[sizeof(name) - 2] = 'e';
    ch->empty = new_sem(name, 1);
    name[sizeof(name) - 2] = 'f';
    ch->full = new_sem(name, 0);
    if (ch->empty == SEM_FAILED || ch->full == SEM_FAILED)
        return fail("cannot create or unlink semaphore");
    return 0;
}

int release(struct channel *ch)
{
    int error = 0;
    if (ch->mem && ch->mem != MAP_FAILED)
        error |= munmap(ch->mem, sizeof(struct block));
    if (ch->empty && ch->empty != SEM_FAILED)
        error |= sem_close(ch->empty);
    if (ch->full && ch->full != SEM_FAILED)
        error |= sem_close(ch->full);
    return error ? fail("cannot release channel") : 0;
}
