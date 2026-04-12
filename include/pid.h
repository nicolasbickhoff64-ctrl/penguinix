#ifndef PIDS_H
#define PIDS_H

#include <stdint.h>
#include <sys/types.h>

#define RUNNING 0
#define STOPPED 1
#define ZOMBIE  2
#define KILLED  3
#define READY   4
#define BLOCKED 5

#define AVALIABLE 0
#define USED      1

#define SIGSEGV 11
#define SIGTRAP 5

#define SEGV_MAPERR 1
#include "regs.h"

struct segment_descriptor {
    uint16_t limit_low;     // Limit 15:0
    uint16_t base_low;      // Base 15:0
    uint8_t  base_middle;   // Base 23:16
    uint8_t  access;        // Access byte
    uint8_t  granularity;   // Flags + Limit 19:16
    uint8_t  base_high;     // Base 31:24
} __attribute__((packed));

extern struct segment_descriptor ldt[8];

typedef struct {
    int     si_signo;
    int     si_errno;
    int     si_code;
    int     si_trapno;

    pid_t   si_pid;
    uid_t   si_uid;
    int     si_status;
    void    *si_addr;
} siginfo_t;

typedef struct {
    int pending_signal;
    siginfo_t siginfo;
} signal_t;

typedef struct {
    int pid;
    int ppid;

    int status;
    int exit_code;

    user_generic_regs_t regs;

    int waiting_pid;
    int waiting_pid_done;
    uint32_t cr3;

    signal_t signals;
} process_t;

typedef struct {
    int pid;
    uint32_t entry;
} code_t;

typedef struct {
    int status;
} pids_t;

extern process_t process[16384];
extern process_t *current_process;
extern int processes;

extern pids_t pids[16384];
extern int pids_count;

extern code_t codes[16384];
extern int codes_count;

int init_process(int pid, int ppid);
int alloc_pid();
process_t *get_process(int pid);

#endif
