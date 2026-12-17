#ifndef IPC_H
#define IPC_H

#include <semaphore.h>
#include <sys/types.h>

enum kind { MORE, LAST, STOP };

struct block {
    enum kind kind;
    size_t len;
    char data[4096];
};

struct channel {
    struct block *mem;
    sem_t *empty, *full;
};

int create_channel(struct channel *ch, unsigned index);
int release(struct channel *ch);
int consume(struct channel *ch, int output);

#endif
