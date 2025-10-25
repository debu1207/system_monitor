/*
 * I/O Monitor - Header File
 * Function declarations for disk I/O monitoring
 */

#ifndef IO_MONITOR_H
#define IO_MONITOR_H

/* Initialize I/O monitoring subsystem */
void io_monitor_init(void);

/* Read and display statistics from /proc/diskstats */
int io_read_proc_diskstats(void);

/* Read statistics from sysfs for a specific device */
int io_read_sysfs_stats(const char *device);

/* Read partition statistics */
int io_read_partition_stats(const char *device, const char *partition);

/* List all available block devices */
void io_list_block_devices(void);

#endif /* IO_MONITOR_H */

