/**
 * @file file_system.c
 * @brief Simple file system simulation
 *
 * Contiguous allocation, bitmap free space management, directory tree.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "../common/utils.h"

#define DISK_SIZE       1024
#define BLOCK_SIZE      512
#define MAX_FILES       64
#define MAX_DIRS        32
#define MAX_NAME_LEN    32
#define NAME_LEN        28

typedef struct {
    char    name[NAME_LEN];
    int     size;
    int     start_block;
    int     block_count;
    int     dir_id;
    time_t  create_time;
    time_t  modify_time;
    bool    used;
} FileEntry;

typedef struct {
    char    name[NAME_LEN];
    int     parent_id;
    int     file_ids[MAX_FILES];
    int     file_count;
    time_t  create_time;
    bool    used;
} DirEntry;

typedef struct {
    unsigned char bitmap[DISK_SIZE / 8 + 1];
    unsigned char disk[DISK_SIZE][BLOCK_SIZE];
    FileEntry files[MAX_FILES];
    DirEntry dirs[MAX_DIRS];
    int current_dir;
    int free_blocks;
} FileSystem;

static FileSystem fs;

static void bitmap_init(void) {
    memset(fs.bitmap, 0xFF, sizeof(fs.bitmap));
    fs.free_blocks = DISK_SIZE;
}

static bool bitmap_get(int block) {
    return (fs.bitmap[block / 8] >> (block % 8)) & 1;
}

static void bitmap_set(int block, bool free) {
    if (free)
        fs.bitmap[block / 8] |= (1 << (block % 8));
    else
        fs.bitmap[block / 8] &= ~(1 << (block % 8));
}

static int alloc_blocks(int count) {
    if (fs.free_blocks < count) return -1;

    int start = -1;
    int found = 0;
    for (int i = 0; i < DISK_SIZE; i++) {
        if (bitmap_get(i)) {
            if (start == -1) start = i;
            found++;
            if (found >= count) {
                for (int j = start; j < start + count; j++) {
                    bitmap_set(j, false);
                }
                fs.free_blocks -= count;
                return start;
            }
        } else {
            start = -1;
            found = 0;
        }
    }
    return -1;
}

static void free_blocks(int start, int count) {
    for (int i = start; i < start + count && i < DISK_SIZE; i++) {
        bitmap_set(i, true);
        memset(fs.disk[i], 0, BLOCK_SIZE);
    }
    fs.free_blocks += count;
}

static void print_bitmap_summary(void) {
    printf("  Free block bitmap summary (128 blocks per row):\n");
    for (int row = 0; row < DISK_SIZE; row += 128) {
        printf("  %4d-%4d: ", row, row + 127);
        int free_in_row = 0;
        for (int i = row; i < row + 128 && i < DISK_SIZE; i++) {
            if (bitmap_get(i)) free_in_row++;
        }
        int used_in_row = 128 - free_in_row;
        for (int i = 0; i < used_in_row / 4; i++) printf("█");
        for (int i = 0; i < free_in_row / 4; i++) printf("░");
        printf("  Used:%d Free:%d\n", used_in_row, free_in_row);
    }
}

static void fs_init(void) {
    memset(&fs, 0, sizeof(fs));
    bitmap_init();

    fs.current_dir = 0;
    fs.dirs[0].used = true;
    strcpy(fs.dirs[0].name, "/");
    fs.dirs[0].parent_id = -1;
    fs.dirs[0].file_count = 0;
    fs.dirs[0].create_time = time(NULL);

    for (int i = 0; i < MAX_FILES; i++) fs.files[i].used = false;
    for (int i = 1; i < MAX_DIRS; i++) fs.dirs[i].used = false;
}

static int find_free_file_slot(void) {
    for (int i = 0; i < MAX_FILES; i++) {
        if (!fs.files[i].used) return i;
    }
    return -1;
}

static int find_file(const char* name) {
    DirEntry* dir = &fs.dirs[fs.current_dir];
    for (int i = 0; i < dir->file_count; i++) {
        int fid = dir->file_ids[i];
        if (fs.files[fid].used && strcmp(fs.files[fid].name, name) == 0)
            return fid;
    }
    return -1;
}

static bool fs_create_file(const char* name, int size) {
    if (strlen(name) >= NAME_LEN) {
        printf("  Error: file name too long\n");
        return false;
    }
    if (find_file(name) != -1) {
        printf("  Error: file '%s' already exists\n", name);
        return false;
    }

    int blocks_needed = (size + BLOCK_SIZE - 1) / BLOCK_SIZE;
    if (blocks_needed == 0) blocks_needed = 1;

    int start = alloc_blocks(blocks_needed);
    if (start == -1) {
        printf("  Error: disk full\n");
        return false;
    }

    int fid = find_free_file_slot();
    if (fid == -1) {
        free_blocks(start, blocks_needed);
        printf("  Error: file table full\n");
        return false;
    }

    FileEntry* f = &fs.files[fid];
    strcpy(f->name, name);
    f->size = size;
    f->start_block = start;
    f->block_count = blocks_needed;
    f->dir_id = fs.current_dir;
    f->create_time = time(NULL);
    f->modify_time = f->create_time;
    f->used = true;

    for (int i = 0; i < blocks_needed; i++) {
        memset(fs.disk[start + i], 0, BLOCK_SIZE);
        snprintf((char*)fs.disk[start + i], BLOCK_SIZE,
                 "[Block %d of file '%s']", i, name);
    }

    DirEntry* dir = &fs.dirs[fs.current_dir];
    dir->file_ids[dir->file_count++] = fid;

    printf("  Created file '%s' (size: %d bytes, blocks: %d, start: %d)\n",
           name, size, blocks_needed, start);
    return true;
}

static bool fs_delete_file(const char* name) {
    int fid = find_file(name);
    if (fid == -1) {
        printf("  Error: file '%s' not found\n", name);
        return false;
    }

    FileEntry* f = &fs.files[fid];
    free_blocks(f->start_block, f->block_count);

    DirEntry* dir = &fs.dirs[fs.current_dir];
    for (int i = 0; i < dir->file_count; i++) {
        if (dir->file_ids[i] == fid) {
            for (int j = i; j < dir->file_count - 1; j++) {
                dir->file_ids[j] = dir->file_ids[j + 1];
            }
            dir->file_count--;
            break;
        }
    }

    f->used = false;
    printf("  Deleted file '%s', freed %d disk blocks\n", name, f->block_count);
    return true;
}

static bool fs_read_file(const char* name) {
    int fid = find_file(name);
    if (fid == -1) {
        printf("  Error: file '%s' not found\n", name);
        return false;
    }

    FileEntry* f = &fs.files[fid];
    printf("  File '%s' content (size: %d bytes, %d blocks):\n", name, f->size, f->block_count);
    for (int i = 0; i < f->block_count; i++) {
        printf("  [Block %d] %s\n", f->start_block + i, fs.disk[f->start_block + i]);
    }
    return true;
}

static bool fs_write_file(const char* name, const char* data) {
    int fid = find_file(name);
    if (fid == -1) {
        printf("  Error: file '%s' not found\n", name);
        return false;
    }

    FileEntry* f = &fs.files[fid];
    int len = strlen(data);
    int blocks_needed = (len + BLOCK_SIZE - 1) / BLOCK_SIZE;
    if (blocks_needed == 0) blocks_needed = 1;

    if (blocks_needed > f->block_count) {
        printf("  Error: data exceeds current capacity (%d blocks), delete and recreate\n", f->block_count);
        return false;
    }

    for (int i = 0; i < blocks_needed; i++) {
        int offset = i * BLOCK_SIZE;
        int copy_len = (len - offset < BLOCK_SIZE) ? (len - offset) : BLOCK_SIZE;
        memset(fs.disk[f->start_block + i], 0, BLOCK_SIZE);
        memcpy(fs.disk[f->start_block + i], data + offset, copy_len);
    }

    f->size = len;
    f->modify_time = time(NULL);
    printf("  Wrote %d bytes to file '%s'\n", len, name);
    return true;
}

static void fs_list_files(void) {
    DirEntry* dir = &fs.dirs[fs.current_dir];
    printf("\n");
    print_line('-', 80);
    printf("  %-20s %-10s %-10s %-12s %-20s\n",
           "Name", "Size", "Blocks", "Start", "Modified");
    print_line('-', 80);

    for (int i = 0; i < dir->file_count; i++) {
        FileEntry* f = &fs.files[dir->file_ids[i]];
        if (!f->used) continue;
        char time_str[26];
        ctime_r(&f->modify_time, time_str);
        time_str[24] = '\0';
        printf("  %-20s %-10d %-10d %-12d %-20s\n",
               f->name, f->size, f->block_count, f->start_block, time_str);
    }

    if (dir->file_count == 0) {
        printf("  (empty directory)\n");
    }
    print_line('-', 80);
    printf("  Total: %d files, disk free: %d/%d blocks (%.1f%%)\n",
           dir->file_count, fs.free_blocks, DISK_SIZE,
           (double)fs.free_blocks / DISK_SIZE * 100.0);
}

static int find_free_dir_slot(void) {
    for (int i = 0; i < MAX_DIRS; i++) {
        if (!fs.dirs[i].used) return i;
    }
    return -1;
}

static int find_dir(const char* name) {
    for (int i = 0; i < MAX_DIRS; i++) {
        if (fs.dirs[i].used && fs.dirs[i].parent_id == fs.current_dir
            && strcmp(fs.dirs[i].name, name) == 0)
            return i;
    }
    return -1;
}

static bool fs_mkdir(const char* name) {
    if (find_dir(name) != -1) {
        printf("  Error: directory '%s' already exists\n", name);
        return false;
    }

    int did = find_free_dir_slot();
    if (did == -1) {
        printf("  Error: directory table full\n");
        return false;
    }

    DirEntry* d = &fs.dirs[did];
    strcpy(d->name, name);
    d->parent_id = fs.current_dir;
    d->file_count = 0;
    d->create_time = time(NULL);
    d->used = true;

    printf("  Created directory '%s'\n", name);
    return true;
}

static bool fs_chdir(const char* name) {
    if (strcmp(name, "..") == 0) {
        if (fs.dirs[fs.current_dir].parent_id == -1) {
            printf("  Error: already at root\n");
            return false;
        }
        fs.current_dir = fs.dirs[fs.current_dir].parent_id;
        printf("  Changed to parent directory\n");
        return true;
    }

    int did = find_dir(name);
    if (did == -1) {
        printf("  Error: directory '%s' not found\n", name);
        return false;
    }
    fs.current_dir = did;
    printf("  Changed to directory '%s'\n", name);
    return true;
}

static void fs_pwd(void) {
    char path[256] = "";
    int dirs_stack[32];
    int sp = 0;
    int cur = fs.current_dir;

    while (cur != -1) {
        dirs_stack[sp++] = cur;
        cur = fs.dirs[cur].parent_id;
    }

    for (int i = sp - 1; i >= 0; i--) {
        strcat(path, "/");
        strcat(path, fs.dirs[dirs_stack[i]].name);
    }
    if (strlen(path) == 0) strcpy(path, "/");

    printf("  Current path: %s\n", path);
}

static void print_prompt(void) {
    char path[256] = "";
    int cur = fs.current_dir;
    while (cur != -1) {
        char tmp[256];
        snprintf(tmp, sizeof(tmp), "/%s%s", fs.dirs[cur].name, path);
        strcpy(path, tmp);
        cur = fs.dirs[cur].parent_id;
    }
    if (strlen(path) == 0) strcpy(path, "/");
    printf("\n%s> ", path);
}

static void show_help(void) {
    printf("\n");
    print_line('=', 60);
    printf("  File System Commands\n");
    print_line('=', 60);
    printf("  create <name> <size>  - Create file\n");
    printf("  delete <name>         - Delete file\n");
    printf("  read <name>           - Read file\n");
    printf("  write <name> <data>   - Write file\n");
    printf("  ls                    - List files\n");
    printf("  mkdir <name>          - Create directory\n");
    printf("  cd <name>             - Change directory ('..' for parent)\n");
    printf("  pwd                   - Show current path\n");
    printf("  bitmap                - Show free block bitmap\n");
    printf("  help                  - Show this help\n");
    printf("  exit                  - Exit\n");
    print_line('=', 60);
}

static void shell_loop(void) {
    char cmd[256];
    char arg1[32];
    char arg2[256];

    printf("\n");
    print_line('=', 60);
    printf("  Simple File System Simulator\n");
    print_line('=', 60);
    printf("  Disk: %d blocks x %d bytes = %d KB\n", DISK_SIZE, BLOCK_SIZE, DISK_SIZE * BLOCK_SIZE / 1024);
    printf("  Max files: %d, max dirs: %d\n", MAX_FILES, MAX_DIRS);
    printf("  Type 'help' for command list\n");
    print_line('=', 60);

    while (1) {
        print_prompt();
        if (fgets(cmd, sizeof(cmd), stdin) == NULL) break;

        cmd[strcspn(cmd, "\n")] = '\0';

        if (strncmp(cmd, "create ", 7) == 0) {
            if (sscanf(cmd + 7, "%s %s", arg1, arg2) == 2) {
                fs_create_file(arg1, atoi(arg2));
            } else {
                printf("  Usage: create <name> <size>\n");
            }
        }
        else if (strncmp(cmd, "delete ", 7) == 0) {
            if (sscanf(cmd + 7, "%s", arg1) == 1) {
                fs_delete_file(arg1);
            } else {
                printf("  Usage: delete <name>\n");
            }
        }
        else if (strncmp(cmd, "read ", 5) == 0) {
            if (sscanf(cmd + 5, "%s", arg1) == 1) {
                fs_read_file(arg1);
            } else {
                printf("  Usage: read <name>\n");
            }
        }
        else if (strncmp(cmd, "write ", 6) == 0) {
            char* space = strchr(cmd + 6, ' ');
            if (space) {
                *space = '\0';
                strcpy(arg1, cmd + 6);
                fs_write_file(arg1, space + 1);
            } else {
                printf("  Usage: write <name> <data>\n");
            }
        }
        else if (strcmp(cmd, "ls") == 0) {
            fs_list_files();
        }
        else if (strncmp(cmd, "mkdir ", 6) == 0) {
            if (sscanf(cmd + 6, "%s", arg1) == 1) {
                fs_mkdir(arg1);
            } else {
                printf("  Usage: mkdir <name>\n");
            }
        }
        else if (strncmp(cmd, "cd ", 3) == 0) {
            if (sscanf(cmd + 3, "%s", arg1) == 1) {
                fs_chdir(arg1);
            } else {
                printf("  Usage: cd <name>\n");
            }
        }
        else if (strcmp(cmd, "pwd") == 0) {
            fs_pwd();
        }
        else if (strcmp(cmd, "bitmap") == 0) {
            print_bitmap_summary();
        }
        else if (strcmp(cmd, "help") == 0) {
            show_help();
        }
        else if (strcmp(cmd, "exit") == 0 || strcmp(cmd, "quit") == 0) {
            printf("Goodbye!\n");
            break;
        }
        else if (strlen(cmd) > 0) {
            printf("  Unknown command: '%s', type 'help' for help\n", cmd);
        }
    }
}

static void quick_demo(void) {
    fs_init();
    printf("\n");
    print_line('=', 60);
    printf("  File System Quick Demo\n");
    print_line('=', 60);

    fs_create_file("readme.txt", 300);
    fs_create_file("data.bin", 1500);
    fs_create_file("image.png", 2500);
    fs_list_files();

    fs_mkdir("docs");
    fs_chdir("docs");
    fs_create_file("report.md", 800);
    fs_list_files();
    fs_pwd();

    fs_chdir("..");
    fs_read_file("readme.txt");
    fs_write_file("readme.txt", "Hello, File System! This is a test.");
    fs_read_file("readme.txt");

    fs_delete_file("data.bin");
    fs_list_files();
    print_bitmap_summary();

    printf("\n  Demo complete!\n");
}

int main(void) {
    printf("\n");
    print_line('=', 60);
    printf("  File System Simulator\n");
    print_line('=', 60);
    printf("\n  1. Quick demo\n");
    printf("  2. Interactive Shell\n");
    printf("  0. Exit\n");
    print_line('=', 60);

    int mode = safe_input_int("Select: ");

    if (mode == -1 || mode == 1) {
        quick_demo();
    } else if (mode == 2) {
        fs_init();
        shell_loop();
    }

    return 0;
}
