/*
 * System Monitor - Main Entry Point
 * Monitors CPU and Disk I/O statistics on Linux systems
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cpu_monitor.h"
#include "io_monitor.h"

#define VERSION "1.0.0"

void print_usage(const char *program_name) {
    printf("System Monitor v%s - CPU and Disk I/O Statistics\n", VERSION);
    printf("Usage: %s [OPTIONS]\n\n", program_name);
    
    printf("General Options:\n");
    printf("  -h, --help              Show this help message\n");
    printf("  -v, --version           Show version information\n");
    printf("  -a, --all               Show all statistics (CPU + I/O)\n\n");
    
    printf("CPU Monitoring Options:\n");
    printf("  --cpu-info              Show CPU information only\n");
    printf("  --cpu-system            Show system CPU stats\n");
    printf("  --cpu-cores             Show per-CPU core stats\n");
    printf("  --cpu-process           Show all process CPU stats\n");
    printf("  --cpu-pid <pid>         Show specific process CPU stats\n");
    printf("  --cpu-monitor <sec>     Monitor CPU usage (interval in seconds)\n");
    printf("  --cpu-monitor <sec> <n> Monitor CPU for N iterations\n\n");
    
    printf("Disk I/O Monitoring Options:\n");
    printf("  --io-all                Show all disk I/O stats\n");
    printf("  --io-device <dev>       Show stats for specific device\n");
    printf("  --io-partition <dev> <part>  Show partition stats\n");
    printf("  --io-list               List available block devices\n\n");
    
    printf("Examples:\n");
    printf("  %s -a                          Show all statistics\n", program_name);
    printf("  %s --cpu-monitor 1             Monitor CPU every 1 second\n", program_name);
    printf("  %s --cpu-pid 1234              Show CPU stats for process 1234\n", program_name);
    printf("  %s --io-device sda             Show I/O stats for sda\n", program_name);
    printf("  %s --cpu-cores --io-all        Show CPU cores and all disk I/O\n", program_name);
}

void print_version(void) {
    printf("System Monitor v%s\n", VERSION);
    printf("Copyright (C) 2025\n");
    printf("License: Public Domain\n");
}

int main(int argc, char *argv[]) {
    int cpu_shown = 0;
    int io_shown = 0;
    
    /* Initialize subsystems */
    cpu_monitor_init();
    io_monitor_init();
    
    if (argc == 1) {
        /* No arguments - show basic info */
        printf("System Monitor v%s\n", VERSION);
        printf("==========================================\n\n");
        
        printf("Quick System Overview:\n");
        cpu_get_info();
        printf("\n");
        cpu_read_system_stats();
        printf("\n");
        io_read_proc_diskstats();
        
        printf("\n");
        print_usage(argv[0]);
        return 0;
    }
    
    /* Parse command line arguments */
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            print_usage(argv[0]);
            return 0;
        }
        else if (strcmp(argv[i], "-v") == 0 || strcmp(argv[i], "--version") == 0) {
            print_version();
            return 0;
        }
        else if (strcmp(argv[i], "-a") == 0 || strcmp(argv[i], "--all") == 0) {
            printf("System Monitor - Complete Statistics\n");
            printf("=====================================\n");
            
            cpu_get_info();
            cpu_read_system_stats();
            cpu_read_per_cpu_stats();
            cpu_read_all_processes_stats();
            
            io_read_proc_diskstats();
            io_list_block_devices();
            
            cpu_shown = 1;
            io_shown = 1;
        }
        /* CPU monitoring options */
        else if (strcmp(argv[i], "--cpu-info") == 0) {
            cpu_get_info();
            cpu_shown = 1;
        }
        else if (strcmp(argv[i], "--cpu-system") == 0) {
            cpu_read_system_stats();
            cpu_shown = 1;
        }
        else if (strcmp(argv[i], "--cpu-cores") == 0) {
            cpu_read_per_cpu_stats();
            cpu_shown = 1;
        }
        else if (strcmp(argv[i], "--cpu-process") == 0) {
            cpu_read_all_processes_stats();
            cpu_shown = 1;
        }
        else if (strcmp(argv[i], "--cpu-pid") == 0) {
            if (i + 1 < argc) {
                pid_t pid = atoi(argv[++i]);
                cpu_read_process_stats(pid);
                cpu_shown = 1;
            } else {
                fprintf(stderr, "Error: --cpu-pid requires a PID argument\n");
                return 1;
            }
        }
        else if (strcmp(argv[i], "--cpu-monitor") == 0) {
            int interval = 1;
            int count = -1;
            
            if (i + 1 < argc && argv[i+1][0] != '-') {
                interval = atoi(argv[++i]);
            }
            if (i + 1 < argc && argv[i+1][0] != '-') {
                count = atoi(argv[++i]);
            }
            
            cpu_monitor_usage(interval, count);
            cpu_shown = 1;
        }
        /* I/O monitoring options */
        else if (strcmp(argv[i], "--io-all") == 0) {
            io_read_proc_diskstats();
            io_shown = 1;
        }
        else if (strcmp(argv[i], "--io-device") == 0) {
            if (i + 1 < argc) {
                io_read_sysfs_stats(argv[++i]);
                io_shown = 1;
            } else {
                fprintf(stderr, "Error: --io-device requires a device name\n");
                return 1;
            }
        }
        else if (strcmp(argv[i], "--io-partition") == 0) {
            if (i + 2 < argc) {
                char *device = argv[++i];
                char *partition = argv[++i];
                io_read_partition_stats(device, partition);
                io_shown = 1;
            } else {
                fprintf(stderr, "Error: --io-partition requires device and partition names\n");
                return 1;
            }
        }
        else if (strcmp(argv[i], "--io-list") == 0) {
            io_list_block_devices();
            io_shown = 1;
        }
        else {
            fprintf(stderr, "Unknown option: %s\n", argv[i]);
            fprintf(stderr, "Use -h or --help for usage information\n");
            return 1;
        }
    }
    
    if (!cpu_shown && !io_shown) {
        printf("No valid monitoring options specified.\n");
        print_usage(argv[0]);
        return 1;
    }
    
    return 0;
}
