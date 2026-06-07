/**
 * @file utils.c
 * @brief Common utility functions implementation
 */

#include "utils.h"
#include <sys/ioctl.h>

void print_line(char c, int len) {
    for (int i = 0; i < len; i++) putchar(c);
    putchar('\n');
}

void clear_screen(void) {
    printf("\033[2J\033[H");
}

void pause_for_input(void) {
    if (!isatty(STDIN_FILENO)) {
        printf("\n");
        return;
    }
    printf("\nPress Enter to continue...");
    getchar();
}

double get_time_ms(void) {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return tv.tv_sec * 1000.0 + tv.tv_usec / 1000.0;
}

int safe_input_int(const char* prompt) {
    int val;
    char buf[256];
    while (1) {
        printf("%s", prompt);
        if (fgets(buf, sizeof(buf), stdin) == NULL) {
            return -1;
        }
        if (sscanf(buf, "%d", &val) == 1) return val;
        printf("Invalid input, please try again.\n");
    }
}

void safe_input_string(const char* prompt, char* buffer, int size) {
    printf("%s", prompt);
    if (fgets(buffer, size, stdin)) {
        size_t len = strlen(buffer);
        if (len > 0 && buffer[len-1] == '\n') buffer[len-1] = '\0';
    }
}
