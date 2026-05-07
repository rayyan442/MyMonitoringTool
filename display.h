#ifndef DISPLAY_H
#define DISPLAY_H

void reset_screen(void);
void print_memory_graph(double mem_samples[], int count, int samples, double total_mem);
void print_cpu_graph(double cpu_samples[], int count, int samples);

#endif
