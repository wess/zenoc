#ifndef COMMON_H
#define COMMON_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#define ZENO_VERSION "0.1.0"

void* zeno_malloc(size_t size);
void* zeno_realloc(void *ptr, size_t size);
char* zeno_strdup(const char *str);
void zeno_error(const char *message);
bool file_exists(const char *path);
char* read_file(const char *path);
int write_file(const char *path, const char *content);

#endif