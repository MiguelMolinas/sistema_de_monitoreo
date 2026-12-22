#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include "funciones.h"

#define MAX_PROCS 1024

int main(int argc, char *argv[]) {
    int top_n = 10;
    int interval = 1;
    int opt;

    while ((opt = getopt(argc, argv, "n:i:h")) != -1) {
        switch (opt) {
            case 'n':
                top_n = atoi(optarg);
                if (top_n <= 0) top_n = 10;
                break;
            case 'i':
                interval = atoi(optarg);
                if (interval <= 0) interval = 1;
                break;
            case 'h':
                print_usage(argv[0]);
                return 0;
            default:
                print_usage(argv[0]);
                return 1;
        }
    }

    signal(SIGINT, handle_sigint);

    CpuData prev, curr;
    MemData mem;
    ProcData procs[MAX_PROCS];

    if (read_cpu(&prev) != 0) {
        fprintf(stderr, "Error al leer /proc/stat\n");
        return 1;
    }

    printf("\033[?25l");

    while (running) {
        sleep(interval);
        if (!running) break;

        if (read_cpu(&curr) != 0 || read_mem(&mem) != 0) {
            fprintf(stderr, "Error al leer estadisticas\n");
            break;
        }

        double cpu_pct = calc_cpu_pct(&prev, &curr);
        prev = curr;

        int n = read_procs(procs, MAX_PROCS);
        sort_procs(procs, n);

        printf("\033[H\033[J");
        printf("\033[1;36m=== sistema_de_monitoreo ===\033[0m (Ctrl+C para salir)\n\n");

        printf("CPU: ");
        print_bar(cpu_pct, 30);
        printf(" %5.1f%%\n", cpu_pct);

        printf("RAM: ");
        print_bar(mem.pct, 30);
        printf(" %5.1f%% (%.2f / %.2f GiB)\n\n",
               mem.pct,
               mem.used_kb / 1048576.0,
               mem.total_kb / 1048576.0);

        printf("\033[1m%-8s %-24s %10s\033[0m\n", "PID", "PROCESO", "RAM (MB)");
        printf("--------------------------------------------\n");

        int limit = (n < top_n) ? n : top_n;
        for (int i = 0; i < limit; i++) {
            printf("%-8d %-24.24s %10.2f\n",
                   procs[i].pid,
                   procs[i].name,
                   procs[i].mem_kb / 1024.0);
        }

        fflush(stdout);
    }

    printf("\033[?25h\nSaliendo de sistema_de_monitoreo...\n");
    return 0;
}
