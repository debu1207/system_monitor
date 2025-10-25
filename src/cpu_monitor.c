/*
 * CPU Monitor - Implementation
 * CPU statistics monitoring functions
 */

#include "cpu_monitor.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <dirent.h>
#include <ctype.h>
#include <time.h>

#define PROC_STAT "/proc/stat"
#define PROC_CPUINFO "/proc/cpuinfo"
#define PROC_PATH "/proc"
#define MAX_LINE_LEN 1024
#define MAX_CPUS 256
#define MAX_COMM_LEN 256

typedef struct {
    char cpu_name[16];
    unsigned long long user;
    unsigned long long nice;
    unsigned long long system;
    unsigned long long idle;
    unsigned long long iowait;
    unsigned long long irq;
    unsigned long long softirq;
    unsigned long long steal;
    unsigned long long guest;
    unsigned long long guest_nice;
} cpu_stat_t;

typedef struct {
    pid_t pid;
    char comm[MAX_COMM_LEN];
    char state;
    unsigned long long utime;
    unsigned long long stime;
    unsigned long long cutime;
    unsigned long long cstime;
    long priority;
    long nice;
    long num_threads;
    unsigned long long starttime;
    unsigned long vsize;
    long rss;
    unsigned int processor;
} process_stat_t;

typedef struct {
    double user_pct;
    double system_pct;
    double idle_pct;
    double iowait_pct;
    double total_pct;
} cpu_usage_t;

static long g_clock_ticks;
static int g_num_cpus = 0;

static int is_process_directory(const char *name);
static unsigned long long get_system_uptime(void);
static void print_cpu_header(void);
static void print_cpu_stats(const cpu_stat_t *stats);
static void calculate_cpu_usage(const cpu_stat_t *prev, const cpu_stat_t *curr, cpu_usage_t *usage);
static void print_cpu_usage(const char *cpu_name, const cpu_usage_t *usage);
static void print_process_header(void);

void cpu_monitor_init(void) {
    g_clock_ticks = sysconf(_SC_CLK_TCK);
    if (g_clock_ticks <= 0) {
        g_clock_ticks = 100;
    }
}

static int is_process_directory(const char *name) {
    while (*name) {
        if (!isdigit(*name)) return 0;
        name++;
    }
    return 1;
}

static unsigned long long get_system_uptime(void) {
    FILE *fp;
    double uptime;
    
    fp = fopen("/proc/uptime", "r");
    if (fp == NULL) return 0;
    
    if (fscanf(fp, "%lf", &uptime) == 1) {
        fclose(fp);
        return (unsigned long long)(uptime * g_clock_ticks);
    }
    
    fclose(fp);
    return 0;
}

int cpu_get_info(void) {
    FILE *fp;
    char line[MAX_LINE_LEN];
    char model[256] = "Unknown";
    int processors = 0;
    double mhz = 0.0;
    int cores = 0;
    
    fp = fopen(PROC_CPUINFO, "r");
    if (fp == NULL) {
        perror("Error opening /proc/cpuinfo");
        return -1;
    }
    
    printf("\n=== CPU Information ===\n");
    
    while (fgets(line, sizeof(line), fp) != NULL) {
        if (strncmp(line, "model name", 10) == 0) {
            char *colon = strchr(line, ':');
            if (colon && processors == 0) {
                sscanf(colon + 1, " %[^\n]", model);
            }
        } else if (strncmp(line, "processor", 9) == 0) {
            processors++;
        } else if (strncmp(line, "cpu MHz", 7) == 0 && mhz == 0.0) {
            char *colon = strchr(line, ':');
            if (colon) {
                sscanf(colon + 1, "%lf", &mhz);
            }
        } else if (strncmp(line, "cpu cores", 9) == 0 && cores == 0) {
            char *colon = strchr(line, ':');
            if (colon) {
                sscanf(colon + 1, "%d", &cores);
            }
        }
    }
    
    fclose(fp);
    
    printf("Model:           %s\n", model);
    printf("Processors:      %d\n", processors);
    printf("CPU MHz:         %.2f\n", mhz);
    if (cores > 0) {
        printf("Cores per CPU:   %d\n", cores);
    }
    printf("Clock ticks/sec: %ld\n", g_clock_ticks);
    
    g_num_cpus = processors;
    return processors;
}

static void print_cpu_header(void) {
    printf("\n%-8s %12s %12s %12s %12s %12s %12s\n",
           "CPU", "User", "Nice", "System", "Idle", "IOWait", "IRQ");
    printf("%-8s %12s %12s %12s %12s %12s %12s\n",
           "--------", "------------", "------------", "------------",
           "------------", "------------", "------------");
}

static void print_cpu_stats(const cpu_stat_t *stats) {
    printf("%-8s %12llu %12llu %12llu %12llu %12llu %12llu\n",
           stats->cpu_name,
           stats->user,
           stats->nice,
           stats->system,
           stats->idle,
           stats->iowait,
           stats->irq + stats->softirq);
}

int cpu_read_system_stats(void) {
    FILE *fp;
    char line[MAX_LINE_LEN];
    cpu_stat_t stats;
    
    fp = fopen(PROC_STAT, "r");
    if (fp == NULL) {
        perror("Error opening /proc/stat");
        return -1;
    }
    
    printf("\n=== System CPU Statistics (/proc/stat) ===\n");
    print_cpu_header();
    
    while (fgets(line, sizeof(line), fp) != NULL) {
        if (strncmp(line, "cpu", 3) == 0) {
            memset(&stats, 0, sizeof(cpu_stat_t));
            
            sscanf(line, "%s %llu %llu %llu %llu %llu %llu %llu %llu %llu %llu",
                   stats.cpu_name,
                   &stats.user, &stats.nice, &stats.system, &stats.idle,
                   &stats.iowait, &stats.irq, &stats.softirq, &stats.steal,
                   &stats.guest, &stats.guest_nice);
            
            print_cpu_stats(&stats);
            
            if (stats.cpu_name[3] != '\0' && !isdigit(stats.cpu_name[3])) {
                break;
            }
        } else {
            break;
        }
    }
    
    fclose(fp);
    return 0;
}

int cpu_read_per_cpu_stats(void) {
    FILE *fp;
    char line[MAX_LINE_LEN];
    cpu_stat_t stats;
    int cpu_count = 0;
    
    fp = fopen(PROC_STAT, "r");
    if (fp == NULL) {
        perror("Error opening /proc/stat");
        return -1;
    }
    
    printf("\n=== Per-CPU Statistics ===\n");
    print_cpu_header();
    
    while (fgets(line, sizeof(line), fp) != NULL) {
        if (strncmp(line, "cpu", 3) == 0 && isdigit(line[3])) {
            memset(&stats, 0, sizeof(cpu_stat_t));
            
            sscanf(line, "%s %llu %llu %llu %llu %llu %llu %llu %llu %llu %llu",
                   stats.cpu_name,
                   &stats.user, &stats.nice, &stats.system, &stats.idle,
                   &stats.iowait, &stats.irq, &stats.softirq, &stats.steal,
                   &stats.guest, &stats.guest_nice);
            
            print_cpu_stats(&stats);
            cpu_count++;
        }
    }
    
    fclose(fp);
    return cpu_count;
}

static void print_process_header(void) {
    printf("\n%-8s %-5s %-20s %8s %8s %8s %8s %6s\n",
           "PID", "State", "Command", "User%", "System%", "Total%", "Threads", "CPU");
    printf("%-8s %-5s %-20s %8s %8s %8s %8s %6s\n",
           "--------", "-----", "--------------------", "--------", "--------", 
           "--------", "--------", "------");
}

int cpu_read_process_stats(pid_t pid) {
    char stat_path[256];
    FILE *fp;
    process_stat_t pstats;
    char line[MAX_LINE_LEN];
    unsigned long long uptime;
    
    snprintf(stat_path, sizeof(stat_path), "/proc/%d/stat", pid);
    
    fp = fopen(stat_path, "r");
    if (fp == NULL) {
        fprintf(stderr, "Error: Cannot read stats for process %d\n", pid);
        return -1;
    }
    
    if (fgets(line, sizeof(line), fp) == NULL) {
        fclose(fp);
        return -1;
    }
    fclose(fp);
    
    memset(&pstats, 0, sizeof(process_stat_t));
    pstats.pid = pid;
    
    char *start = strchr(line, '(');
    char *end = strrchr(line, ')');
    
    if (start && end && end > start) {
        size_t len = end - start - 1;
        if (len >= MAX_COMM_LEN) len = MAX_COMM_LEN - 1;
        strncpy(pstats.comm, start + 1, len);
        pstats.comm[len] = '\0';
        
        sscanf(end + 2, "%c %*d %*d %*d %*d %*d %*u %*u %*u %*u %*u %llu %llu %llu %llu %ld %ld %ld %*d %llu %lu %ld",
               &pstats.state,
               &pstats.utime, &pstats.stime, &pstats.cutime, &pstats.cstime,
               &pstats.priority, &pstats.nice, &pstats.num_threads,
               &pstats.starttime, &pstats.vsize, &pstats.rss);
    } else {
        return -1;
    }
    
    uptime = get_system_uptime();
    unsigned long long total_time = pstats.utime + pstats.stime;
    unsigned long long process_uptime = uptime - pstats.starttime;
    
    double user_pct = 0.0, system_pct = 0.0, total_pct = 0.0;
    
    if (process_uptime > 0) {
        total_pct = (100.0 * total_time) / process_uptime;
        user_pct = (100.0 * pstats.utime) / process_uptime;
        system_pct = (100.0 * pstats.stime) / process_uptime;
    }
    
    printf("\n=== Process Statistics for PID %d ===\n", pid);
    print_process_header();
    printf("%-8d %-5c %-20s %7.2f%% %7.2f%% %7.2f%% %8ld %6u\n",
           pstats.pid, pstats.state, pstats.comm,
           user_pct, system_pct, total_pct,
           pstats.num_threads, pstats.processor);
    
    return 0;
}

int cpu_read_all_processes_stats(void) {
    DIR *proc_dir;
    struct dirent *entry;
    pid_t pid;
    int count = 0;
    
    proc_dir = opendir(PROC_PATH);
    if (proc_dir == NULL) {
        perror("Error opening /proc");
        return -1;
    }
    
    printf("\n=== Process CPU Statistics ===\n");
    print_process_header();
    
    while ((entry = readdir(proc_dir)) != NULL) {
        if (is_process_directory(entry->d_name)) {
            pid = atoi(entry->d_name);
            
            char stat_path[256];
            FILE *fp;
            process_stat_t pstats;
            char line[MAX_LINE_LEN];
            
            snprintf(stat_path, sizeof(stat_path), "/proc/%d/stat", pid);
            fp = fopen(stat_path, "r");
            if (fp == NULL) continue;
            
            if (fgets(line, sizeof(line), fp) == NULL) {
                fclose(fp);
                continue;
            }
            fclose(fp);
            
            memset(&pstats, 0, sizeof(process_stat_t));
            pstats.pid = pid;
            
            char *start = strchr(line, '(');
            char *end = strrchr(line, ')');
            
            if (start && end && end > start) {
                size_t len = end - start - 1;
                if (len >= MAX_COMM_LEN) len = MAX_COMM_LEN - 1;
                strncpy(pstats.comm, start + 1, len);
                pstats.comm[len] = '\0';
                
                sscanf(end + 2, "%c %*d %*d %*d %*d %*d %*u %*u %*u %*u %*u %llu %llu %llu %llu %ld %ld %ld %*d %llu %lu %ld",
                       &pstats.state,
                       &pstats.utime, &pstats.stime, &pstats.cutime, &pstats.cstime,
                       &pstats.priority, &pstats.nice, &pstats.num_threads,
                       &pstats.starttime, &pstats.vsize, &pstats.rss);
                
                unsigned long long uptime = get_system_uptime();
                unsigned long long total_time = pstats.utime + pstats.stime;
                unsigned long long process_uptime = uptime - pstats.starttime;
                
                double user_pct = 0.0, system_pct = 0.0, total_pct = 0.0;
                
                if (process_uptime > 0) {
                    total_pct = (100.0 * total_time) / process_uptime;
                    user_pct = (100.0 * pstats.utime) / process_uptime;
                    system_pct = (100.0 * pstats.stime) / process_uptime;
                }
                
                printf("%-8d %-5c %-20s %7.2f%% %7.2f%% %7.2f%% %8ld %6u\n",
                       pstats.pid, pstats.state, pstats.comm,
                       user_pct, system_pct, total_pct,
                       pstats.num_threads, pstats.processor);
                
                count++;
            }
        }
    }
    
    closedir(proc_dir);
    printf("\nTotal processes: %d\n", count);
    return count;
}

static void calculate_cpu_usage(const cpu_stat_t *prev, const cpu_stat_t *curr, cpu_usage_t *usage) {
    unsigned long long prev_idle = prev->idle + prev->iowait;
    unsigned long long curr_idle = curr->idle + curr->iowait;
    
    unsigned long long prev_non_idle = prev->user + prev->nice + prev->system + 
                                       prev->irq + prev->softirq + prev->steal;
    unsigned long long curr_non_idle = curr->user + curr->nice + curr->system + 
                                       curr->irq + curr->softirq + curr->steal;
    
    unsigned long long prev_total = prev_idle + prev_non_idle;
    unsigned long long curr_total = curr_idle + curr_non_idle;
    
    unsigned long long total_diff = curr_total - prev_total;
    unsigned long long idle_diff = curr_idle - prev_idle;
    
    if (total_diff == 0) {
        usage->user_pct = 0.0;
        usage->system_pct = 0.0;
        usage->idle_pct = 100.0;
        usage->iowait_pct = 0.0;
        usage->total_pct = 0.0;
        return;
    }
    
    usage->user_pct = (100.0 * (curr->user - prev->user)) / total_diff;
    usage->system_pct = (100.0 * (curr->system - prev->system)) / total_diff;
    usage->idle_pct = (100.0 * idle_diff) / total_diff;
    usage->iowait_pct = (100.0 * (curr->iowait - prev->iowait)) / total_diff;
    usage->total_pct = 100.0 - usage->idle_pct;
}

static void print_cpu_usage(const char *cpu_name, const cpu_usage_t *usage) {
    printf("%-8s %10.2f%% %10.2f%% %10.2f%% %10.2f%% %10.2f%%\n",
           cpu_name,
           usage->user_pct,
           usage->system_pct,
           usage->idle_pct,
           usage->iowait_pct,
           usage->total_pct);
}

int cpu_monitor_usage(int interval, int count) {
    cpu_stat_t prev_stats[MAX_CPUS + 1];
    cpu_stat_t curr_stats[MAX_CPUS + 1];
    FILE *fp;
    char line[MAX_LINE_LEN];
    int iteration;
    int num_cpus_local = 0;
    
    printf("\n=== Monitoring CPU Usage (Interval: %d seconds) ===\n", interval);
    
    fp = fopen(PROC_STAT, "r");
    if (fp == NULL) {
        perror("Error opening /proc/stat");
        return -1;
    }
    
    num_cpus_local = 0;
    while (fgets(line, sizeof(line), fp) != NULL && num_cpus_local <= MAX_CPUS) {
        if (strncmp(line, "cpu", 3) == 0) {
            sscanf(line, "%s %llu %llu %llu %llu %llu %llu %llu %llu %llu %llu",
                   prev_stats[num_cpus_local].cpu_name,
                   &prev_stats[num_cpus_local].user,
                   &prev_stats[num_cpus_local].nice,
                   &prev_stats[num_cpus_local].system,
                   &prev_stats[num_cpus_local].idle,
                   &prev_stats[num_cpus_local].iowait,
                   &prev_stats[num_cpus_local].irq,
                   &prev_stats[num_cpus_local].softirq,
                   &prev_stats[num_cpus_local].steal,
                   &prev_stats[num_cpus_local].guest,
                   &prev_stats[num_cpus_local].guest_nice);
            num_cpus_local++;
            
            if (prev_stats[num_cpus_local-1].cpu_name[3] != '\0' && 
                !isdigit(prev_stats[num_cpus_local-1].cpu_name[3])) {
                break;
            }
        } else {
            break;
        }
    }
    fclose(fp);
    
    for (iteration = 0; count == -1 || iteration < count; iteration++) {
        sleep(interval);
        
        fp = fopen(PROC_STAT, "r");
        if (fp == NULL) continue;
        
        int cpu_idx = 0;
        while (fgets(line, sizeof(line), fp) != NULL && cpu_idx < num_cpus_local) {
            if (strncmp(line, "cpu", 3) == 0) {
                sscanf(line, "%s %llu %llu %llu %llu %llu %llu %llu %llu %llu %llu",
                       curr_stats[cpu_idx].cpu_name,
                       &curr_stats[cpu_idx].user,
                       &curr_stats[cpu_idx].nice,
                       &curr_stats[cpu_idx].system,
                       &curr_stats[cpu_idx].idle,
                       &curr_stats[cpu_idx].iowait,
                       &curr_stats[cpu_idx].irq,
                       &curr_stats[cpu_idx].softirq,
                       &curr_stats[cpu_idx].steal,
                       &curr_stats[cpu_idx].guest,
                       &curr_stats[cpu_idx].guest_nice);
                cpu_idx++;
            } else {
                break;
            }
        }
        fclose(fp);
        
        time_t now = time(NULL);
        printf("\n[%s]", ctime(&now));
        
        printf("%-8s %10s %10s %10s %10s %10s\n",
               "CPU", "User%", "System%", "Idle%", "IOWait%", "Total%");
        printf("%-8s %10s %10s %10s %10s %10s\n",
               "--------", "----------", "----------", "----------", "----------", "----------");
        
        for (int i = 0; i < num_cpus_local; i++) {
            cpu_usage_t usage;
            calculate_cpu_usage(&prev_stats[i], &curr_stats[i], &usage);
            print_cpu_usage(curr_stats[i].cpu_name, &usage);
            prev_stats[i] = curr_stats[i];
        }
    }
    
    return 0;
}
