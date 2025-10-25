/*
 * I/O Monitor - Implementation
 * Disk I/O statistics monitoring functions
 */

#include "io_monitor.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <errno.h>

#define PROC_DISKSTATS "/proc/diskstats"
#define SYS_BLOCK_PATH "/sys/block"
#define MAX_LINE_LEN 512
#define MAX_DEVICE_NAME 32

typedef struct {
    char device_name[MAX_DEVICE_NAME];
    unsigned long reads_completed;
    unsigned long reads_merged;
    unsigned long sectors_read;
    unsigned long time_reading;
    unsigned long writes_completed;
    unsigned long writes_merged;
    unsigned long sectors_written;
    unsigned long time_writing;
    unsigned long io_in_progress;
    unsigned long time_doing_io;
    unsigned long weighted_time_doing_io;
} disk_stats_t;

static double sectors_to_mb(unsigned long sectors);
static int is_physical_device(const char *device_name);
static void print_disk_header(void);
static void print_disk_stats(const disk_stats_t *stats);

void io_monitor_init(void) {
    /* Currently no initialization needed */
}

static double sectors_to_mb(unsigned long sectors) {
    return (sectors * 512.0) / (1024.0 * 1024.0);
}

static int is_physical_device(const char *device_name) {
    if (strncmp(device_name, "loop", 4) == 0 ||
        strncmp(device_name, "ram", 3) == 0) {
        return 0;
    }
    
    int len = strlen(device_name);
    if (len > 0 && device_name[len-1] >= '0' && device_name[len-1] <= '9') {
        return 0;
    }
    
    return 1;
}

static void print_disk_header(void) {
    printf("\n%-10s %12s %12s %12s %12s %10s %10s\n",
           "Device", "Read MB", "Write MB", "Reads", "Writes", "IO Time", "In Progress");
    printf("%-10s %12s %12s %12s %12s %10s %10s\n",
           "----------", "------------", "------------", "------------", 
           "------------", "----------", "-----------");
}

static void print_disk_stats(const disk_stats_t *stats) {
    printf("%-10s %12.2f %12.2f %12lu %12lu %10lu %11lu\n",
           stats->device_name,
           sectors_to_mb(stats->sectors_read),
           sectors_to_mb(stats->sectors_written),
           stats->reads_completed,
           stats->writes_completed,
           stats->time_doing_io,
           stats->io_in_progress);
}

int io_read_proc_diskstats(void) {
    FILE *fp;
    char line[MAX_LINE_LEN];
    disk_stats_t stats;
    int device_count = 0;
    
    fp = fopen(PROC_DISKSTATS, "r");
    if (fp == NULL) {
        perror("Error opening /proc/diskstats");
        return -1;
    }
    
    printf("\n=== Disk I/O Statistics (/proc/diskstats) ===\n");
    print_disk_header();
    
    while (fgets(line, sizeof(line), fp) != NULL) {
        unsigned int major, minor;
        
        memset(&stats, 0, sizeof(disk_stats_t));
        
        int parsed = sscanf(line, "%u %u %s %lu %lu %lu %lu %lu %lu %lu %lu %lu %lu %lu",
                           &major, &minor,
                           stats.device_name,
                           &stats.reads_completed,
                           &stats.reads_merged,
                           &stats.sectors_read,
                           &stats.time_reading,
                           &stats.writes_completed,
                           &stats.writes_merged,
                           &stats.sectors_written,
                           &stats.time_writing,
                           &stats.io_in_progress,
                           &stats.time_doing_io,
                           &stats.weighted_time_doing_io);
        
        if (parsed >= 14) {
            if (is_physical_device(stats.device_name) && 
                (stats.reads_completed > 0 || stats.writes_completed > 0)) {
                print_disk_stats(&stats);
                device_count++;
            }
        }
    }
    
    fclose(fp);
    
    if (device_count == 0) {
        printf("No active physical devices found.\n");
    }
    
    return device_count;
}

void io_list_block_devices(void) {
    DIR *dir;
    struct dirent *entry;
    
    printf("\n=== Available Block Devices (%s) ===\n", SYS_BLOCK_PATH);
    
    dir = opendir(SYS_BLOCK_PATH);
    if (dir == NULL) {
        perror("Error opening /sys/block");
        return;
    }
    
    while ((entry = readdir(dir)) != NULL) {
        if (entry->d_name[0] != '.' && is_physical_device(entry->d_name)) {
            printf("  - %s\n", entry->d_name);
        }
    }
    
    closedir(dir);
}

int io_read_sysfs_stats(const char *device) {
    char stat_path[256];
    FILE *fp;
    disk_stats_t stats;
    
    memset(&stats, 0, sizeof(disk_stats_t));
    strncpy(stats.device_name, device, MAX_DEVICE_NAME - 1);
    
    snprintf(stat_path, sizeof(stat_path), "%s/%s/stat", SYS_BLOCK_PATH, device);
    
    fp = fopen(stat_path, "r");
    if (fp == NULL) {
        fprintf(stderr, "Error opening %s: %s\n", stat_path, strerror(errno));
        return -1;
    }
    
    int parsed = fscanf(fp, "%lu %lu %lu %lu %lu %lu %lu %lu %lu %lu %lu",
                       &stats.reads_completed,
                       &stats.reads_merged,
                       &stats.sectors_read,
                       &stats.time_reading,
                       &stats.writes_completed,
                       &stats.writes_merged,
                       &stats.sectors_written,
                       &stats.time_writing,
                       &stats.io_in_progress,
                       &stats.time_doing_io,
                       &stats.weighted_time_doing_io);
    
    fclose(fp);
    
    if (parsed >= 11) {
        printf("\n=== Device Statistics (%s) ===\n", stat_path);
        print_disk_header();
        print_disk_stats(&stats);
        
        printf("\nDetailed Statistics for %s:\n", device);
        printf("  Reads completed:    %lu\n", stats.reads_completed);
        printf("  Reads merged:       %lu\n", stats.reads_merged);
        printf("  Sectors read:       %lu (%.2f MB)\n", 
               stats.sectors_read, sectors_to_mb(stats.sectors_read));
        printf("  Time reading (ms):  %lu\n", stats.time_reading);
        printf("  Writes completed:   %lu\n", stats.writes_completed);
        printf("  Writes merged:      %lu\n", stats.writes_merged);
        printf("  Sectors written:    %lu (%.2f MB)\n", 
               stats.sectors_written, sectors_to_mb(stats.sectors_written));
        printf("  Time writing (ms):  %lu\n", stats.time_writing);
        printf("  I/Os in progress:   %lu\n", stats.io_in_progress);
        printf("  Time doing I/O (ms): %lu\n", stats.time_doing_io);
        printf("  Weighted time (ms): %lu\n", stats.weighted_time_doing_io);
        
        return 0;
    } else {
        fprintf(stderr, "Error parsing statistics from %s\n", stat_path);
        return -1;
    }
}

int io_read_partition_stats(const char *device, const char *partition) {
    char stat_path[256];
    FILE *fp;
    disk_stats_t stats;
    
    memset(&stats, 0, sizeof(disk_stats_t));
    snprintf(stats.device_name, MAX_DEVICE_NAME, "%s/%s", device, partition);
    
    snprintf(stat_path, sizeof(stat_path), "%s/%s/%s/stat", 
             SYS_BLOCK_PATH, device, partition);
    
    fp = fopen(stat_path, "r");
    if (fp == NULL) {
        fprintf(stderr, "Error opening %s: %s\n", stat_path, strerror(errno));
        return -1;
    }
    
    int parsed = fscanf(fp, "%lu %lu %lu %lu",
                       &stats.reads_completed,
                       &stats.sectors_read,
                       &stats.writes_completed,
                       &stats.sectors_written);
    
    fclose(fp);
    
    if (parsed >= 4) {
        printf("\n=== Partition Statistics (%s) ===\n", stat_path);
        print_disk_header();
        print_disk_stats(&stats);
        return 0;
    } else {
        fprintf(stderr, "Error parsing partition statistics from %s\n", stat_path);
        return -1;
    }
}
