# ============================================================================
# OS Basic Project - Makefile
# One-click compile and run all modules
# ============================================================================

CC      = gcc
CFLAGS  = -Wall -Wextra -O2 -std=c99 -I./common -D_GNU_SOURCE
LDFLAGS = -lpthread -lm

BINDIR  = bin

TARGETS = $(BINDIR)/cpu_scheduling \
          $(BINDIR)/page_replacement \
          $(BINDIR)/partition_alloc \
          $(BINDIR)/producer_consumer \
          $(BINDIR)/reader_writer \
          $(BINDIR)/philosopher \
          $(BINDIR)/file_system

COMMON_SRC = common/utils.c

.PHONY: all run clean help

all: $(TARGETS)

run: all
	@echo "========================================"
	@echo "  Running OS Basic Modules..."
	@echo "========================================"
	@echo ""
	@echo "[Module 1] CPU Scheduling"
	@echo "========================================"
	@echo "5" | timeout 10 ./$(BINDIR)/cpu_scheduling || true
	@echo ""
	@echo "[Module 2-1] Page Replacement (FIFO + LRU)"
	@echo "========================================"
	@printf "2\n3\n1\n3\n" | timeout 10 ./$(BINDIR)/page_replacement || true
	@echo ""
	@echo "[Module 2-2] Dynamic Partition Allocation (FF + BF)"
	@echo "========================================"
	@echo "1" | timeout 10 ./$(BINDIR)/partition_alloc || true
	@echo ""
	@echo "[Module 3-1] Producer-Consumer Problem"
	@echo "========================================"
	@echo "1" | timeout 15 ./$(BINDIR)/producer_consumer || true
	@echo ""
	@echo "[Module 3-2] Reader-Writer Problem"
	@echo "========================================"
	@echo "1" | timeout 15 ./$(BINDIR)/reader_writer || true
	@echo ""
	@echo "[Module 3-3] Dining Philosophers Problem"
	@echo "========================================"
	@echo "" | timeout 15 ./$(BINDIR)/philosopher || true
	@echo ""
	@echo "[Module 4] File System"
	@echo "========================================"
	@echo "1" | timeout 10 ./$(BINDIR)/file_system || true
	@echo ""
	@echo "========================================"
	@echo "  All modules completed!"
	@echo "========================================"

$(BINDIR)/cpu_scheduling: cpu_scheduling/cpu_scheduling.c $(COMMON_SRC) | $(BINDIR)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)
	@echo "[BUILD] $@"

$(BINDIR)/page_replacement: memory_management/page_replacement.c $(COMMON_SRC) | $(BINDIR)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)
	@echo "[BUILD] $@"

$(BINDIR)/partition_alloc: memory_management/partition_alloc.c $(COMMON_SRC) | $(BINDIR)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)
	@echo "[BUILD] $@"

$(BINDIR)/producer_consumer: process_sync/producer_consumer.c $(COMMON_SRC) | $(BINDIR)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)
	@echo "[BUILD] $@"

$(BINDIR)/reader_writer: process_sync/reader_writer.c $(COMMON_SRC) | $(BINDIR)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)
	@echo "[BUILD] $@"

$(BINDIR)/philosopher: process_sync/philosopher.c $(COMMON_SRC) | $(BINDIR)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)
	@echo "[BUILD] $@"

$(BINDIR)/file_system: file_system/file_system.c $(COMMON_SRC) | $(BINDIR)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)
	@echo "[BUILD] $@"

$(BINDIR):
	mkdir -p $(BINDIR)

clean:
	rm -rf $(BINDIR)
	@echo "[CLEAN] Done"

help:
	@echo "OS Basic Project - Available commands:"
	@echo ""
	@echo "  make        - Compile all modules"
	@echo "  make run    - Compile and run all modules"
	@echo "  make clean  - Clean build artifacts"
	@echo "  make help   - Show this help"
	@echo ""
	@echo "Individual modules:"
	@echo "  ./bin/cpu_scheduling       - CPU scheduling"
	@echo "  ./bin/page_replacement     - Page replacement"
	@echo "  ./bin/partition_alloc      - Partition allocation"
	@echo "  ./bin/producer_consumer    - Producer-consumer"
	@echo "  ./bin/reader_writer        - Reader-writer"
	@echo "  ./bin/philosopher          - Dining philosophers"
	@echo "  ./bin/file_system          - File system"
