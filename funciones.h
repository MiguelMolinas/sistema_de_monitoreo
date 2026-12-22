#ifndef FUNCIONES_H
#define FUNCIONES_H

#include <signal.h>

extern volatile sig_atomic_t running;

typedef struct {
    unsigned long long user;
    unsigned long long nice;
    unsigned long long system;
    unsigned long long idle;
    unsigned long long iowait;
    unsigned long long irq;
    unsigned long long softirq;
    unsigned long long steal;
} CpuData;

typedef struct {
    unsigned long total_kb;
    unsigned long free_kb;
    unsigned long avail_kb;
    unsigned long used_kb;
    double pct;
} MemData;

typedef struct {
    int pid;
    char name[64];
    unsigned long mem_kb;
} ProcData;

void handle_sigint(int sig);
int read_cpu(CpuData *c);
double calc_cpu_pct(CpuData *prev, CpuData *curr);
int read_mem(MemData *m);
int read_procs(ProcData *list, int max_count);
void sort_procs(ProcData *list, int n);
void print_bar(double pct, int width);
void print_usage(const char *prog);

#endif
