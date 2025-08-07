#include "common.h"

void* zeno_malloc(size_t size) {
    void *ptr = malloc(size);
    if (!ptr) {
        zeno_error("Memory allocation failed");
    }
    return ptr;
}

void* zeno_realloc(void *ptr, size_t size) {
    void *new_ptr = realloc(ptr, size);
    if (!new_ptr) {
        zeno_error("Memory reallocation failed");
    }
    return new_ptr;
}

char* zeno_strdup(const char *str) {
    size_t len = strlen(str) + 1;
    char *copy = zeno_malloc(len);
    memcpy(copy, str, len);
    return copy;
}

void zeno_error(const char *message) {
    fprintf(stderr, "Error: %s\n", message);
    exit(1);
}

bool file_exists(const char *path) {
    FILE *file = fopen(path, "r");
    if (file) {
        fclose(file);
        return true;
    }
    return false;
}

char* read_file(const char *path) {
    FILE *file = fopen(path, "r");
    if (!file) return NULL;
    
    fseek(file, 0, SEEK_END);
    long size = ftell(file);
    fseek(file, 0, SEEK_SET);
    
    char *content = zeno_malloc(size + 1);
    fread(content, 1, size, file);
    content[size] = '\0';
    
    fclose(file);
    return content;
}

int write_file(const char *path, const char *content) {
    FILE *file = fopen(path, "w");
    if (!file) return -1;
    
    fputs(content, file);
    fclose(file);
    return 0;
}