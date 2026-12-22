#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <ctype.h>
#include "funciones.h"

volatile sig_atomic_t running = 1;

void handle_sigint(int sig) {
    (void)sig;
    running = 0;
}

int read_cpu(CpuData *c) {
    FILE *f = fopen("/proc/stat", "r");
    if (!f) return -1;

    int n = fscanf(f, "cpu %llu %llu %llu %llu %llu %llu %llu %llu",
                   &c->user, &c->nice, &c->system, &c->idle,
                   &c->iowait, &c->irq, &c->softirq, &c->steal);
    fclose(f);
    return (n == 8) ? 0 : -1;
}

double calc_cpu_pct(CpuData *prev, CpuData *curr) {
    unsigned long long pidle = prev->idle + prev->iowait;
    unsigned long long cidle = curr->idle + curr->iowait;

    unsigned long long pnon = prev->user + prev->nice + prev->system +
                              prev->irq + prev->softirq + prev->steal;
    unsigned long long cnon = curr->user + curr->nice + curr->system +
                              curr->irq + curr->softirq + curr->steal;

    unsigned long long ptotal = pidle + pnon;
    unsigned long long ctotal = cidle + cnon;

    unsigned long long tdiff = ctotal - ptotal;
    unsigned long long idiff = cidle - pidle;

    if (tdiff == 0) return 0.0;
    return (double)(tdiff - idiff) * 100.0 / (double)tdiff;
}

int read_mem(MemData *m) {
    FILE *f = fopen("/proc/meminfo", "r");
    if (!f) return -1;

    char line[256];
    m->total_kb = 0;
    m->free_kb = 0;
    m->avail_kb = 0;

    while (fgets(line, sizeof(line), f)) {
        sscanf(line, "MemTotal: %lu kB", &m->total_kb);
        sscanf(line, "MemFree: %lu kB", &m->free_kb);
        sscanf(line, "MemAvailable: %lu kB", &m->avail_kb);
    }
    fclose(f);

    if (m->total_kb == 0) return -1;
    m->used_kb = m->total_kb - m->avail_kb;
    m->pct = (double)m->used_kb * 100.0 / (double)m->total_kb;
    return 0;
}

static int is_num(const char *s) {
    if (!s || !*s) return 0;
    while (*s) {
        if (!isdigit((unsigned char)*s)) return 0;
        s++;
    }
    return 1;
}

int read_procs(ProcData *list, int max_count) {
    DIR *d = opendir("/proc");
    if (!d) return 0;

    struct dirent *ent;
    int count = 0;

    while ((ent = readdir(d)) != NULL && count < max_count) {
        if (!is_num(ent->d_name)) continue;

        char path[512];
        snprintf(path, sizeof(path), "/proc/%s/status", ent->d_name);

        FILE *f = fopen(path, "r");
        if (!f) continue;

        ProcData p;
        p.pid = atoi(ent->d_name);
        p.name[0] = '\0';
        p.mem_kb = 0;

        char line[256];
        while (fgets(line, sizeof(line), f)) {
            if (strncmp(line, "Name:", 5) == 0) {
                sscanf(line, "Name: %63s", p.name);
            } else if (strncmp(line, "VmRSS:", 6) == 0) {
                sscanf(line, "VmRSS: %lu kB", &p.mem_kb);
            }
        }
        fclose(f);

        if (p.name[0] != '\0' && p.mem_kb > 0) {
            list[count++] = p;
        }
    }

    closedir(d);
    return count;
}

static int cmp_proc(const void *a, const void *b) {
    const ProcData *pa = (const ProcData *)a;
    const ProcData *pb = (const ProcData *)b;
    if (pb->mem_kb > pa->mem_kb) return 1;
    if (pb->mem_kb < pa->mem_kb) return -1;
    return 0;
}

void sort_procs(ProcData *list, int n) {
    qsort(list, n, sizeof(ProcData), cmp_proc);
}

void print_bar(double pct, int width) {
    int filled = (int)(pct * width / 100.0);
    if (filled < 0) filled = 0;
    if (filled > width) filled = width;

    const char *color = "\033[32m";
    if (pct >= 80.0) color = "\033[31m";
    else if (pct >= 50.0) color = "\033[33m";

    printf("[%s", color);
    for (int i = 0; i < width; i++) {
        putchar(i < filled ? '#' : '-');
    }
    printf("\033[0m]");
}

void print_usage(const char *prog) {
    printf("Uso: %s [-n cantidad] [-i intervalo] [-h]\n", prog);
    printf("  -n  Numero de procesos a mostrar (por defecto: 10)\n");
    printf("  -i  Intervalo de actualizacion en segundos (por defecto: 1)\n");
    printf("  -h  Muestra esta ayuda\n");
}
