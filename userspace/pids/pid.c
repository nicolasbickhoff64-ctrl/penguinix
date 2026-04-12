#include "pid.h"
#include <stdint.h>
#include <sys/types.h>
#include <stddef.h>

process_t process[16384] = {0};
process_t *current_process = 0;
int processes = 0;

struct segment_descriptor ldt[8] = {0};

pids_t pids[16384] = {0};
int pids_count = 0;

int init_process(int pid, int ppid) {
    if (processes >= 16384) { return -1; }
    current_process = &process[processes++];
    current_process->pid = pid;
    current_process->status = READY;
    return 0;
}

int alloc_pid() {
    if (pids_count >= 16384) { return -1; }
    pids_t *pid = &pids[pids_count++];
    pid->status = USED;
    return pids_count;
}

process_t *get_process(int pid) {
    for (int i = 0; i < processes; i++) {
        if (process[i].pid == pid) { return &process[i]; }
    }
    return NULL;
}
