#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "parse.h"
/* parses CLA */

void parse(int argc, char **argv, int *show_mem, int *show_cpu,
           int *show_users_flag, int *samples, int *tdelay) {
    int i = 1;
    if (i < argc && argv[i][0] != '-') {
        char *end;
        long val = strtol(argv[i], &end, 10);
        if (*end != '\0' || val <= 0) {
            fprintf(stderr, "Invalid samples value: %s\n", argv[i]);
            exit(EXIT_FAILURE);
        }
        *samples = (int)val;
        i++;
    }

    if (i < argc && argv[i][0] != '-') {
        char *end;
        long val = strtol(argv[i], &end, 10);
        if (*end != '\0' || val <= 0) {
            fprintf(stderr, "Invalid tdelay value: %s\n", argv[i]);
            exit(EXIT_FAILURE);
        }
        *tdelay = (int)val;
        i++;
    }

    for (; i < argc; i++) {
        if (strcmp(argv[i], "--memory") == 0) {
            *show_mem = 1;
        } else if (strcmp(argv[i], "--cpu") == 0) {
            *show_cpu = 1;
        } else if (strcmp(argv[i], "--users") == 0) {
            *show_users_flag = 1;
        } else if (strncmp(argv[i], "--samples=", 10) == 0) {
            char *end;
            long val = strtol(argv[i] + 10, &end, 10);
            if (*end != '\0' || val <= 0) {
                fprintf(stderr, "Invalid --samples value: %s\n", argv[i]);
                exit(EXIT_FAILURE);
            }
            *samples = (int)val;
        } else if (strncmp(argv[i], "--tdelay=", 9) == 0) {
            char *end;
            long val = strtol(argv[i] + 9, &end, 10);
            if (*end != '\0' || val <= 0) {
                fprintf(stderr, "Invalid --tdelay value: %s\n", argv[i]);
                exit(EXIT_FAILURE);
            }
            *tdelay = (int)val;
        } else {
            fprintf(stderr, "Invalid option: %s\n", argv[i]);
            exit(EXIT_FAILURE);
        }
    }

    if (!*show_mem && !*show_cpu && !*show_users_flag) {
        *show_mem        = 1;
        *show_cpu        = 1;
        *show_users_flag = 1;
    }
}
