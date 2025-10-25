# System Monitor - CPU and Disk I/O Statistics

A comprehensive Linux system monitoring utility written in C that provides detailed CPU and Disk I/O statistics using kernel interfaces (`/proc` and `/sys`).

## Features

### CPU Monitoring
- **System-wide CPU statistics** from `/proc/stat`
- **Per-CPU core statistics** with detailed breakdowns
- **Process-level CPU usage** from `/proc/[pid]/stat`
- **Real-time monitoring mode** with configurable intervals
- **CPU information** from `/proc/cpuinfo`
- **Metrics**: user time, system time, idle time, I/O wait, IRQ time

### Disk I/O Monitoring
- **Overall disk statistics** from `/proc/diskstats`
- **Device-specific stats** from `/sys/block/*/stat`
- **Partition statistics** from `/sys/block/*/partition/stat`
- **Metrics**: reads, writes, MB transferred, I/O time, operations in progress
- **Automatic filtering** of inactive and virtual devices

## Project Structure

```
system_monitor/
├── src/
│   ├── main.c           # Main entry point and CLI
│   ├── cpu_monitor.c    # CPU monitoring implementation
│   ├── cpu_monitor.h    # CPU monitoring header
│   ├── io_monitor.c     # I/O monitoring implementation
│   └── io_monitor.h     # I/O monitoring header
├── Makefile             # Build configuration
└── README.md            # This file
```

## Build Instructions

### Prerequisites

- Linux kernel 2.6+ (for `/proc` and `/sys` interfaces)
- GCC compiler with C99 support
- Make build system
- Standard C library (glibc)

### Building the Project

```bash
# Clone or download the project
# Navigate to project directory

# Build the project
make

# This creates the executable: ./sysmon
```

### Build Options

```bash
# Build with all default optimizations
make

# Clean build artifacts
make clean

# Build with debug symbols
make debug

# Install system-wide (requires sudo)
sudo make install

# Uninstall
sudo make uninstall

# Show available make targets
make help
```

### Alternative Build Methods

#### Direct GCC Compilation

```bash
# Create obj directory
mkdir -p obj

# Compile source files
gcc -Wall -Wextra -O2 -std=c99 -D_POSIX_C_SOURCE=200809L -Isrc -c src/main.c -o obj/main.o
gcc -Wall -Wextra -O2 -std=c99 -D_POSIX_C_SOURCE=200809L -Isrc -c src/cpu_monitor.c -o obj/cpu_monitor.o
gcc -Wall -Wextra -O2 -std=c99 -D_POSIX_C_SOURCE=200809L -Isrc -c src/io_monitor.c -o obj/io_monitor.o

# Link
gcc obj/main.o obj/cpu_monitor.o obj/io_monitor.o -o sysmon -lm
```

#### Using CMake

Create `CMakeLists.txt`:

```cmake
cmake_minimum_required(VERSION 3.10)
project(SystemMonitor C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wall -Wextra -O2 -D_POSIX_C_SOURCE=200809L")

include_directories(src)

add_executable(sysmon
    src/main.c
    src/cpu_monitor.c
    src/io_monitor.c
)

target_link_libraries(sysmon m)
```

Build with CMake:

```bash
mkdir build
cd build
cmake ..
make
```

## Usage

### General Options

```bash
# Show help
./sysmon --help

# Show version
./sysmon --version

# Show all statistics (CPU + I/O)
./sysmon --all
```

### CPU Monitoring

```bash
# Show CPU information
./sysmon --cpu-info

# Show system CPU statistics
./sysmon --cpu-system

# Show per-CPU core statistics
./sysmon --cpu-cores

# Show all process CPU statistics
./sysmon --cpu-process

# Show specific process statistics
./sysmon --cpu-pid 1234

# Monitor CPU usage (1 second intervals)
./sysmon --cpu-monitor 1

# Monitor for 60 iterations
./sysmon --cpu-monitor 1 60
```

### Disk I/O Monitoring

```bash
# Show all disk I/O statistics
./sysmon --io-all

# Show specific device statistics
./sysmon --io-device sda

# Show partition statistics
./sysmon --io-partition sda sda1

# List available block devices
./sysmon --io-list
```

### Combined Monitoring

```bash
# CPU cores and I/O stats
./sysmon --cpu-cores --io-all

# Monitor CPU while showing I/O
./sysmon --cpu-monitor 2 30 --io-all

# Everything at once
./sysmon --all
```

## Example Output

### Quick System Overview

```
System Monitor v1.0.0
==========================================

Quick System Overview:

=== CPU Information ===
Model:           Intel(R) Core(TM) i7-9750H CPU @ 2.60GHz
Processors:      12
CPU MHz:         2600.00
Cores per CPU:   6
Clock ticks/sec: 100

=== System CPU Statistics (/proc/stat) ===
CPU             User         Nice       System         Idle       IOWait          IRQ
--------    ------------  ------------  ------------  ------------  ------------  ------------
cpu         12345678      1234          5678901       98765432      12345         6789

=== Disk I/O Statistics (/proc/diskstats) ===
Device         Read MB     Write MB        Reads       Writes    IO Time In Progress
----------  ------------  ------------  ------------  ------------  ---------- -----------
sda              1234.56      5678.90       123456       567890      45678           0
nvme0n1          9876.54      3210.12       987654       321012      12345           2
```

### Real-time CPU Monitoring

```
=== Monitoring CPU Usage (Interval: 1 seconds) ===

[Sat Oct 25 10:30:00 2025]
CPU         User%    System%      Idle%    IOWait%     Total%
--------  ----------  ----------  ----------  ----------  ----------
cpu         15.50%      3.20%      80.10%      1.20%      19.90%
cpu0        20.30%      4.50%      74.00%      1.20%      26.00%
cpu1        12.10%      2.80%      84.50%      0.60%      15.50%
```

### Process Statistics

```
=== Process CPU Statistics ===
PID      State Command                User%  System%    Total% Threads    CPU
-------- ----- -------------------- -------- -------- -------- -------- ------
1        S     systemd                 0.05%    0.02%    0.07%        1      0
1234     R     firefox                15.30%    3.20%   18.50%       45      3
5678     S     chrome                  8.50%    2.10%   10.60%       28      5
```

### Disk I/O Detailed Statistics

```
=== Device Statistics (/sys/block/sda/stat) ===
Device         Read MB     Write MB        Reads       Writes    IO Time In Progress
----------  ------------  ------------  ------------  ------------  ---------- -----------
sda              1234.56      5678.90       123456       567890      45678           0

Detailed Statistics for sda:
  Reads completed:    123456
  Reads merged:       12345
  Sectors read:       2526699 (1234.56 MB)
  Time reading (ms):  45678
  Writes completed:   567890
  Writes merged:      56789
  Sectors written:    11640012 (5678.90 MB)
  Time writing (ms):  123456
  I/Os in progress:   0
  Time doing I/O (ms): 45678
  Weighted time (ms): 169134
```

## Understanding the Statistics

### CPU Fields

- **User**: Time in user mode (normal processes)
- **Nice**: Time in user mode with low priority
- **System**: Time in kernel mode
- **Idle**: Time idle
- **IOWait**: Time waiting for I/O
- **IRQ**: Time servicing interrupts
- **Total%**: Overall CPU usage (100% - Idle%)

### Process Fields

- **PID**: Process ID
- **State**: R=Running, S=Sleeping, D=Disk sleep, Z=Zombie
- **Command**: Process name
- **User%/System%**: Time spent in each mode
- **Total%**: Total CPU usage since process start
- **Threads**: Number of threads
- **CPU**: CPU core running on

### Disk I/O Fields

- **Read/Write MB**: Total data transferred
- **Reads/Writes**: Number of operations
- **IO Time**: Milliseconds doing I/O
- **In Progress**: Current operations

## Kernel Interfaces

### Files Used

- `/proc/stat` - System-wide CPU statistics
- `/proc/cpuinfo` - CPU hardware information
- `/proc/[pid]/stat` - Per-process statistics
- `/proc/uptime` - System uptime
- `/proc/diskstats` - Disk I/O statistics
- `/sys/block/*/stat` - Device-specific I/O stats
- `/sys/block/*/partition/stat` - Partition stats

### Permissions

All files are typically world-readable. No special privileges required for system-wide stats. For all process stats, run as root:

```bash
sudo ./sysmon --cpu-process
```

## Advanced Usage

### Monitor During Benchmark

```bash
# Terminal 1: Run benchmark
./my_benchmark

# Terminal 2: Monitor
./sysmon --cpu-monitor 1 --io-all
```

### Log CPU Usage

```bash
./sysmon --cpu-monitor 5 720 > cpu_log_$(date +%Y%m%d).txt
# Monitors for 1 hour (720 × 5 seconds)
```

### Find High CPU Processes

```bash
./sysmon --cpu-process | sort -k6 -rn | head -20
```

### Watch Specific Device

```bash
watch -n 1 './sysmon --io-device nvme0n1'
```

### Combine with Other Tools

```bash
# Run stress test and monitor
stress --cpu 4 --io 2 --timeout 60s &
./sysmon --cpu-monitor 1 60 --io-all
```

## Performance Considerations

- **CPU overhead**: Minimal (< 1% for normal monitoring intervals)
- **Recommended intervals**:
  - High-frequency: 100ms - 1s (useful for debugging)
  - Normal: 1s - 5s (balanced)
  - Low-frequency: 5s - 60s (minimal overhead)
- Reading `/proc/stat`: ~1ms
- Reading all processes: ~100ms with many processes
- Reading disk stats: ~1ms

## Troubleshooting

### Error: Cannot open /proc/stat

- Ensure `/proc` is mounted: `mount | grep proc`
- Check file permissions: `ls -l /proc/stat`

### Error: Cannot open /sys/block

- Ensure `sysfs` is mounted: `mount | grep sysfs`
- Verify device exists: `ls /sys/block/`

### No devices shown

- Program filters inactive devices
- Use `--io-list` to see all available devices
- Try specific device with `--io-device`

### Permission denied for process stats

- Some processes require root access
- Run with sudo: `sudo ./sysmon --cpu-process`

### Compilation errors

- Ensure GCC supports C99: `gcc --version`
- Install build essentials: `sudo apt-get install build-essential`
- Check make is installed: `make --version`

## Known Limitations

- Process stats show cumulative time since start
- Short-lived processes may be missed
- Very high frequency monitoring (< 100ms) may have timing issues
- Guest time is included in user/nice time on VMs
- Partition stats have fewer fields than device stats

## Contributing

Contributions are welcome! Feel free to:
- Report bugs
- Suggest features
- Submit pull requests
- Improve documentation

## License

This is free and unencumbered software released into the public domain.

## References

- [Linux kernel documentation - /proc](https://www.kernel.org/doc/Documentation/filesystems/proc.txt)
- [proc(5) man page](https://man7.org/linux/man-pages/man5/proc.5.html)
- [iostats.txt](https://www.kernel.org/doc/Documentation/iostats.txt)
- [sysfs documentation](https://www.kernel.org/doc/Documentation/filesystems/sysfs.txt)

## See Also

- `top` / `htop` - Interactive process viewers
- `iostat` - I/O statistics
- `mpstat` - Multi-processor statistics
- `sar` - System activity reporter
- `vmstat` - Virtual memory statistics
- `dstat` - Versatile resource statistics

---

**System Monitor v1.0.0** - Comprehensive CPU and Disk I/O monitoring for Linux systems.
