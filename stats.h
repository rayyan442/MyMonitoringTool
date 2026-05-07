#ifndef STATS_H
#define STATS_H

typedef struct {
    unsigned long long idle;
    unsigned long long total;
} cpu_use;

double get_memory_usage(void);
double get_memory_total(void);
void read_cpu_stats(cpu_use *cpu);
double get_cpu_usage(cpu_use *previous, cpu_use *current);
void collect_users(int fd);

#endif
