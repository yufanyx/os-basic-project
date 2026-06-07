## Project Overview

This project implements the basic required components of an OS course, covering four core modules: CPU scheduling, memory management, process synchronization, and file systems. All code is written in C and supports compilation and execution on Linux.

## Project Structure

```
os-basic-project/
├── Makefile                          # One-click build/run
├── README.md                         # This file
├── common/
│   ├── utils.h                       # Common utility header
│   └── utils.c                       # Common utility implementation
├── cpu_scheduling/
│   └── cpu_scheduling.c              # (1) CPU Scheduling: FCFS/SJF/RR/Priority
├── memory_management/
│   ├── page_replacement.c            # (2-1) Page Replacement: FIFO/LRU
│   └── partition_alloc.c             # (2-2) Partition Allocation: FF/BF
├── process_sync/
│   ├── producer_consumer.c           # (3-1) Producer-Consumer
│   ├── reader_writer.c               # (3-2) Reader-Writer
│   └── philosopher.c                 # (3-3) Dining Philosophers
└── file_system/
    └── file_system.c                 # (4) File System
```

## Requirements

- Linux OS
- GCC compiler
- POSIX Threads (pthread)
- Make

## Quick Start

### Build and run all modules

```bash
cd os-basic-project
make run
```

### Build only

```bash
make        # Compile all modules
make clean  # Clean build artifacts
```

### Run individual modules

```bash
./bin/cpu_scheduling         # CPU Scheduling (interactive menu)
./bin/page_replacement       # Page Replacement (FIFO/LRU comparison)
./bin/partition_alloc        # Partition Allocation (interactive)
./bin/producer_consumer      # Producer-Consumer (multithreaded)
./bin/reader_writer          # Reader-Writer (multithreaded)
./bin/philosopher            # Dining Philosophers (multithreaded)
./bin/file_system            # File System (interactive shell)
```

## Module Details

### (1) CPU Scheduling

Implements four classic CPU scheduling algorithms:

| Algorithm | Feature |
|-----------|---------|
| **FCFS** | First-Come-First-Served, simple, fair |
| **SJF** | Shortest Job First, minimum average waiting time |
| **RR** | Round Robin, good response time for time-sharing |
| **Priority** | Priority scheduling, urgent tasks first |

Features:
- Dynamic process parameter input (arrival, burst, priority)
- Gantt chart, turnaround time, waiting time output
- Comprehensive comparison of all four algorithms

### (2) Memory Management

#### Page Replacement

Implements FIFO and LRU page replacement algorithms:
- Manual or default page access sequence input
- Step-by-step page fault/hit trace with frame state
- Page fault rate statistics
- Side-by-side algorithm comparison

#### Dynamic Partition Allocation

Implements First Fit (FF) and Best Fit (BF) strategies:
- Interactive memory allocation and deallocation
- Visual memory map (ASCII art)
- Automatic adjacent free partition merging
- Memory usage and fragmentation statistics

### (3) Process Synchronization

Uses POSIX threads and semaphores/mutexes for three classic problems:

#### Producer-Consumer
- Multiple producers and consumers
- Semaphore-based buffer synchronization
- Mutex-protected critical section

#### Reader-Writer
- Reader-priority strategy
- Multiple concurrent readers, exclusive writer access

#### Dining Philosophers
- 5 philosophers concurrent dining model
- "Limit concurrent diners" deadlock avoidance strategy

### (4) File System

Implements a simple file system based on contiguous allocation:

**File Operations**:
- Create, delete, read, write files
- Multi-level directory hierarchy

**Directory Operations**:
- Create, change, list directories
- Show current path

**Storage Management**:
- Free block bitmap
- Visual disk space usage
- 1024 blocks, 512 bytes per block

**Interaction**:
- Interactive shell (Linux-like terminal)
- Supports `create`, `delete`, `read`, `write`, `ls`, `mkdir`, `cd`, `pwd`, `bitmap`, `help`, `exit`

## Knowledge Mapping

| Module | Key Concepts |
|--------|-------------|
| CPU Scheduling | Scheduling algorithms, turnaround/waiting/response time, CPU utilization, throughput |
| Page Replacement | Belady's anomaly, locality principle, page fault rate, hit rate |
| Partition Allocation | External fragmentation, memory coalescing, First Fit vs Best Fit |
| Process Sync | Semaphore, mutex, critical section, deadlock avoidance, thread safety |
| File System | Bitmap, directory tree, file allocation, free space management |

## Author

- **Name**: Wang Yufan
- **Course**: Operating Systems
- **Content**: Basic Required Components
