#define _XOPEN_SOURCE 600
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>
#include "stats.h"
#include "display.h"
#include "parse.h"

static volatile sig_atomic_t got_ctrlc = 0;

static void on_ctrlc(int sig) {
    (void)sig;
    got_ctrlc = 1;
}

static void on_ctrlz(int sig) {
    (void)sig;
}

static void handle_ctrlc(void) {
    if (!got_ctrlc) return;
    got_ctrlc = 0;

    char response[8];
    printf("\nCaught Ctrl-C. Quit? (y/n): ");
    fflush(stdout);
    if (fgets(response, sizeof(response), stdin) != NULL) {
        if (response[0] == 'y' || response[0] == 'Y') {
            exit(EXIT_SUCCESS);
        }
    }
}



 //read_all - reads until EOF from fd into a buffer.
 
  //Returns NULL on any error.
 
static char *read_all(int fd, size_t *out_len) {
    size_t cap = 256, len = 0;
    char *buf = malloc(cap + 1);
    if (buf == NULL) {
        perror("malloc");
        return NULL;
    }
    ssize_t n;
    while ((n = read(fd, buf + len, cap - len)) > 0) {
        len += (size_t)n;
        if (len == cap) {
            cap *= 2;
            char *tmp = realloc(buf, cap + 1);
            if (tmp == NULL) {
                perror("realloc");
                free(buf);
                return NULL;
            }
            buf = tmp;
        }
    }
    if (n == -1) {
        perror("read pipe");
        free(buf);
        return NULL;
    }
    buf[len] = '\0';
    *out_len = len;
    return buf;
}
// Sets up concurrency to obtain statistics before displaying, handles signals
int main(int argc, char **argv) {
    int show_mem        = 0;
    int show_cpu        = 0;
    int show_users_flag = 0;
    int samples         = 20;
    int tdelay          = 500000;

    parse(argc, argv, &show_mem, &show_cpu, &show_users_flag, &samples, &tdelay);

    double *mem_samples = malloc(samples * sizeof(double));
    double *cpu_samples = malloc(samples * sizeof(double));
    if (mem_samples == NULL || cpu_samples == NULL) {
        perror("malloc");
        free(mem_samples);
        free(cpu_samples);
        return EXIT_FAILURE;
    }
    int mem_count = 0;
    int cpu_count = 0;

    struct sigaction act_ctrlc, act_ctrlz;

    memset(&act_ctrlc, 0, sizeof(act_ctrlc));
    act_ctrlc.sa_handler = on_ctrlc;
    sigemptyset(&act_ctrlc.sa_mask);
    act_ctrlc.sa_flags = 0;
    if (sigaction(SIGINT, &act_ctrlc, NULL) == -1) {
        perror("sigaction SIGINT");
        free(mem_samples);
        free(cpu_samples);
        return EXIT_FAILURE;
    }

    memset(&act_ctrlz, 0, sizeof(act_ctrlz));
    act_ctrlz.sa_handler = on_ctrlz;
    sigemptyset(&act_ctrlz.sa_mask);
    act_ctrlz.sa_flags = 0;
    if (sigaction(SIGTSTP, &act_ctrlz, NULL) == -1) {
        perror("sigaction SIGTSTP");
        free(mem_samples);
        free(cpu_samples);
        return EXIT_FAILURE;
    }

    for (int i = 0; i < samples; i++) {
        handle_ctrlc();

        int mem_pipe[2];
        int cpu_pipe[2];
        int users_pipe[2];
        pid_t pid_mem = -1, pid_cpu = -1, pid_users = -1;



        if (show_mem) {
            if (pipe(mem_pipe) == -1) {
                perror("pipe mem");
                free(mem_samples);
                free(cpu_samples);
                return EXIT_FAILURE;
            }
            pid_mem = fork();
            if (pid_mem == -1) {
                perror("fork mem");
                close(mem_pipe[0]);
                close(mem_pipe[1]);
                free(mem_samples);
                free(cpu_samples);
                return EXIT_FAILURE;
            }
            if (pid_mem == 0) {
                close(mem_pipe[0]);
                double used  = get_memory_usage();
                double total = get_memory_total();
                char buf[64];
                int len = snprintf(buf, sizeof(buf), "%.6f\n%.6f\n", used, total);
                if (len < 0) {
                    fprintf(stderr, "snprintf failed for mem data\n");
                    close(mem_pipe[1]);
                    exit(EXIT_FAILURE);
                }
                if (write(mem_pipe[1], buf, (size_t)len) == -1) {
                    perror("write to mem pipe failed");
                }

                close(mem_pipe[1]);
                exit(EXIT_SUCCESS);

            }
            close(mem_pipe[1]);
        }

        if (show_cpu) {
            if (pipe(cpu_pipe) == -1) {
                perror("pipe cpu");
                if (show_mem) { 
                    close(mem_pipe[0]); 
                    waitpid(pid_mem, NULL, 0); 
                }
                free(mem_samples);
                free(cpu_samples);
                return EXIT_FAILURE;
            }
            pid_cpu = fork();
            if (pid_cpu == -1) {
                perror("fork cpu");
                close(cpu_pipe[0]);
                close(cpu_pipe[1]);
                if (show_mem) { 
                    close(mem_pipe[0]); 
                    waitpid(pid_mem, NULL, 0);
                }
                free(mem_samples);
                free(cpu_samples);
                return EXIT_FAILURE;
            }
            if (pid_cpu == 0) {
                close(cpu_pipe[0]);
                cpu_use t1, t2;
                read_cpu_stats(&t1);
                usleep(tdelay);
                read_cpu_stats(&t2);
                double pct = get_cpu_usage(&t1, &t2);
                char buf[32];
                int len = snprintf(buf, sizeof(buf), "%.6f\n", pct);
                if (len < 0) {
                    fprintf(stderr, "snprintf failed for cpu data\n");
                    close(cpu_pipe[1]);
                    exit(EXIT_FAILURE);
                }
                if (write(cpu_pipe[1], buf, (size_t)len) == -1) {
                    perror("write to cpu pipe failed");
                }
                close(cpu_pipe[1]);
                exit(EXIT_SUCCESS);
            }
            close(cpu_pipe[1]);
        }

        if (show_users_flag) {
            if (pipe(users_pipe) == -1) {
                perror("pipe users");
                if (show_mem) { 
                    close(mem_pipe[0]); 
                    waitpid(pid_mem, NULL, 0);
                }
                if (show_cpu) { 
                    close(cpu_pipe[0]);
                    waitpid(pid_cpu, NULL, 0);
                }
                free(mem_samples);
                free(cpu_samples);
                return EXIT_FAILURE;
            }
            pid_users = fork();
            if (pid_users == -1) {
                perror("fork users");
                close(users_pipe[0]);
                close(users_pipe[1]);
                if (show_mem) { 
                    close(mem_pipe[0]);
                    waitpid(pid_mem, NULL, 0);
                }
                if (show_cpu) { 
                    close(cpu_pipe[0]);
                    waitpid(pid_cpu, NULL, 0);
                }
                free(mem_samples);
                free(cpu_samples);
                return EXIT_FAILURE;
            }
            if (pid_users == 0) {
                close(users_pipe[0]);
                collect_users(users_pipe[1]);
                exit(EXIT_SUCCESS);
            }
            close(users_pipe[1]);
        }

        double mem_used  = 0.0;
        double mem_total = 0.0;
        double cpu_pct   = 0.0;
        char  *users_buf = NULL;
        size_t users_len = 0;

        if (show_mem) {
            size_t n;
            char *buf = read_all(mem_pipe[0], &n);
            close(mem_pipe[0]);
            if (buf != NULL) {
                if (sscanf(buf, "%lf\n%lf\n", &mem_used, &mem_total) != 2) {
                    fprintf(stderr, "could not parse mem data from child\n");
                }
                free(buf);
            }
            waitpid(pid_mem, NULL, 0);
        }

        if (show_cpu) {
            size_t n;
            char *buf = read_all(cpu_pipe[0], &n);
            close(cpu_pipe[0]);
            if (buf != NULL) {
                if (sscanf(buf, "%lf\n", &cpu_pct) != 1) {
                    fprintf(stderr, "could not parse cpu data from child\n");
                }
                free(buf);
            }
            waitpid(pid_cpu, NULL, 0);
        }

        if (show_users_flag) {
            users_buf = read_all(users_pipe[0], &users_len);
            close(users_pipe[0]);
            if (users_buf == NULL) {
                fprintf(stderr, "could not read users data from child\n");
            }
            waitpid(pid_users, NULL, 0);
        }

        reset_screen();
        handle_ctrlc();

        printf("Samples: %d | every %d microseconds\n\n", samples, tdelay);

        if (show_mem) {
            mem_samples[mem_count++] = mem_used;
            printf("Memory : %.2f GB / %.2f GB\n\n", mem_used, mem_total);
            print_memory_graph(mem_samples, mem_count, samples, mem_total);
        }

        if (show_cpu) {
            cpu_samples[cpu_count++] = cpu_pct;
            printf("CPU : %.2f%%\n\n", cpu_pct);
            print_cpu_graph(cpu_samples, cpu_count, samples);
        }

        if (show_users_flag) {
            printf("Current Users Connected:\n");
            if (users_buf != NULL) {
                printf("%s", users_buf);
                free(users_buf);
            }
            printf("\n");
        }

        if (!show_cpu && i < samples - 1) {
            usleep(tdelay);
        }
    }

    free(mem_samples);
    free(cpu_samples);
    return EXIT_SUCCESS;
}
