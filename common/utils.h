/**
 * @file utils.h
 * @brief Common utility functions header
 */

#ifndef UTILS_H
#define UTILS_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <sys/time.h>

#define MAX_PROCESSES   100
#define MAX_NAME_LEN    32

typedef enum { false, true } bool;

void print_line(char c, int len);
void clear_screen(void);
void pause_for_input(void);
double get_time_ms(void);
int safe_input_int(const char* prompt);
void safe_input_string(const char* prompt, char* buffer, int size);

#endif
