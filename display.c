#include <stdio.h>
#include "display.h"

#define MEM_GRAPH_HEIGHT 11
#define CPU_GRAPH_HEIGHT 11

void reset_screen(void) {
    printf("\033[2J");
    printf("\033[H");
}
/* prints graph for memory values, has samples number of plots, 0 values overriden by x axis*/

void print_memory_graph(double mem_samples[], int count, int samples, double total_mem) {
    int mem_rows[samples];
    double row_size = total_mem / (MEM_GRAPH_HEIGHT - 1);

    for (int i = 0; i < samples; i++) {
        if (i < count) {
            if (mem_samples[i] == 0.0) {
                mem_rows[i] = 0;
            } else {
                mem_rows[i] = (int)(mem_samples[i] / row_size) + 1;
                if (mem_rows[i] >= MEM_GRAPH_HEIGHT)
                    mem_rows[i] = MEM_GRAPH_HEIGHT - 1;
            }
        } else {
            mem_rows[i] = -1;
        }
    }

    for (int row = MEM_GRAPH_HEIGHT - 1; row >= 1; row--) {
        if (row == MEM_GRAPH_HEIGHT - 1)
            printf("%.1fGB| ", total_mem);
        else
            printf("      | ");

        for (int col = 0; col < samples; col++) {
            if (mem_rows[col] == row)
                printf("*");
            else
                printf(" ");
        }
        printf("\n");
    }

    printf("      -");
    for (int i = 0; i <= samples; i++)
        printf("-");
    printf("\n\n");
}
/* prints graph for cpu values, has samples-1 number of plots, since each cpu usage plot requires two samples. 0 values overriden by x axis*/

void print_cpu_graph(double cpu_samples[], int count, int samples) {
    int cpu_rows[samples];

    for (int i = 0; i < samples; i++) {
        if (i < count) {
            if (cpu_samples[i] == 0.0) {
                cpu_rows[i] = 0;
            } else {
                cpu_rows[i] = (int)(cpu_samples[i] / 10.0) + 1;
                if (cpu_rows[i] >= CPU_GRAPH_HEIGHT)
                    cpu_rows[i] = CPU_GRAPH_HEIGHT - 1;
            }
        } else {
            cpu_rows[i] = -1;
        }
    }

    for (int row = CPU_GRAPH_HEIGHT - 1; row >= 1; row--) {
        if (row == CPU_GRAPH_HEIGHT - 1)
            printf("100%% | ");
        else
            printf("     | ");

        for (int col = 0; col < samples; col++) {
            if (cpu_rows[col] == row)
                printf(":");
            else
                printf(" ");
        }
        printf("\n");
    }

    printf("     -");
    for (int i = 0; i < samples; i++)
        printf("-");
    printf("\n\n");
}
