#include <stdio.h>
#include <stdlib.h>
#include <sys/sysinfo.h>
#include <utmp.h>
#include <unistd.h>
#include <string.h>
#include "stats.h"

/* obtains memory usage using sysinfo*/

double get_memory_usage(void) {
    struct sysinfo info;
    if (sysinfo(&info) != 0) {
        perror("sysinfo");
        return -1.0;
    }
    double free_memory  = (double)info.freeram  * info.mem_unit / (1024.0*1024.0*1024.0);
    double total_memory = (double)info.totalram * info.mem_unit / (1024.0*1024.0*1024.0);
    return total_memory - free_memory;
}
/*obtains total memory using sysinfo*/

double get_memory_total(void) {
    struct sysinfo info;
    if (sysinfo(&info) != 0) {
        perror("sysinfo");
        return -1.0;
    }
    return (double)info.totalram * info.mem_unit / (1024.0*1024.0*1024.0);
}
/* reads cpu stats from /proc/stat file, considers idle as idle and the rest as nonidle*/

void read_cpu_stats(cpu_use *cpu) {
    FILE *fp = fopen("/proc/stat", "r");
    if (fp == NULL) {
        perror("fopen /proc/stat");
        cpu->idle  = 0;
        cpu->total = 0;
        return;
    }
    unsigned long long user, nice, system, idle, iowait, irq, softirq;
    if (fscanf(fp, "%*s %llu %llu %llu %llu %llu %llu %llu",
               &user, &nice, &system, &idle, &iowait, &irq, &softirq) != 7) {
        fprintf(stderr, "Error: failed to parse /proc/stat\n");
        fclose(fp);
        cpu->idle  = 0;
        cpu->total = 0;
        return;
    }
    fclose(fp);
    cpu->idle  = idle;
    cpu->total = user + nice + system + idle + iowait + irq + softirq;
}
/* takes two pointers to cpu_use objects and returns cpu usage by computing differences*/

double get_cpu_usage(cpu_use *previous, cpu_use *current) {
    unsigned long long total = current->total - previous->total;
    unsigned long long idle  = current->idle  - previous->idle;
    if (total == 0) return 0.0;
    return (double)(total - idle) / total * 100.0;
}
/*collects users and terminals the users are connected to through utmp and writes them to a pipe*/
void collect_users(int fd) {
    struct utmp *data;
    setutent();
    while ((data = getutent()) != NULL) {
        if (data->ut_type == USER_PROCESS) {
            char buf[256];
            int len = snprintf(buf, sizeof(buf), "User: %s  Terminal: %s\n",
                               data->ut_user, data->ut_line);
            if (len > 0) {
                if (write(fd, buf, len) == -1) {
                    perror("write users pipe");
                }
            }
        }
    }
    endutent();
    close(fd);
}
