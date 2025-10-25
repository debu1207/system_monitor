/*
 * CPU Monitor - Header File
 * Function declarations for CPU monitoring
 */

#ifndef CPU_MONITOR_H
#define CPU_MONITOR_H

#include <sys/types.h>

/* Initialize CPU monitoring subsystem */
void cpu_monitor_init(void);

/* Get CPU information from /proc/cpuinfo */
int cpu_get_info(void);

/* Read system-wide CPU statistics */
int cpu_read_system_stats(void);

/* Read per-CPU core statistics */
int cpu_read_per_cpu_stats(void);

/* Read statistics for a specific process */
int cpu_read_process_stats(pid_t pid);

/* Read statistics for all processes */
int cpu_read_all_processes_stats(void);

/* Monitor CPU usage over time */
int cpu_monitor_usage(int interval, int count);

#endif /* CPU_MONITOR_H */

