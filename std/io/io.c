// Zeno Standard Library - I/O Module (C Implementation)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>

// Print functions
void zeno_print(const char* msg) {
    printf("%s", msg);
}

void zeno_println(const char* msg) {
    printf("%s\n", msg);
}

void zeno_eprint(const char* msg) {
    fprintf(stderr, "%s", msg);
}

void zeno_eprintln(const char* msg) {
    fprintf(stderr, "%s\n", msg);
}

// Read a line from stdin (allocates memory)
char* zeno_read_line() {
    char* buffer = NULL;
    size_t bufsize = 0;
    ssize_t chars_read = getline(&buffer, &bufsize, stdin);
    
    if (chars_read > 0) {
        // Remove trailing newline if present
        if (buffer[chars_read - 1] == '\n') {
            buffer[chars_read - 1] = '\0';
        }
        return buffer;
    }
    
    free(buffer);
    return NULL;
}

// File operations
typedef struct {
    FILE* handle;
    char* path;
    char* mode;
} ZenoFile;

typedef struct {
    int is_ok;
    union {
        void* ok_value;
        char* err_msg;
    } data;
} ZenoResult;

ZenoResult zeno_file_open(const char* path, const char* mode) {
    ZenoResult result;
    FILE* file = fopen(path, mode);
    
    if (file) {
        ZenoFile* zf = malloc(sizeof(ZenoFile));
        zf->handle = file;
        zf->path = strdup(path);
        zf->mode = strdup(mode);
        
        result.is_ok = 1;
        result.data.ok_value = zf;
    } else {
        result.is_ok = 0;
        result.data.err_msg = strdup("Failed to open file");
    }
    
    return result;
}

ZenoResult zeno_file_read_all(ZenoFile* file) {
    ZenoResult result;
    
    if (!file || !file->handle) {
        result.is_ok = 0;
        result.data.err_msg = strdup("Invalid file handle");
        return result;
    }
    
    // Get file size
    fseek(file->handle, 0, SEEK_END);
    long file_size = ftell(file->handle);
    fseek(file->handle, 0, SEEK_SET);
    
    // Allocate buffer and read
    char* buffer = malloc(file_size + 1);
    size_t bytes_read = fread(buffer, 1, file_size, file->handle);
    buffer[bytes_read] = '\0';
    
    result.is_ok = 1;
    result.data.ok_value = buffer;
    return result;
}

ZenoResult zeno_file_write(ZenoFile* file, const char* content) {
    ZenoResult result;
    
    if (!file || !file->handle) {
        result.is_ok = 0;
        result.data.err_msg = strdup("Invalid file handle");
        return result;
    }
    
    if (fputs(content, file->handle) != EOF) {
        result.is_ok = 1;
        result.data.ok_value = NULL;
    } else {
        result.is_ok = 0;
        result.data.err_msg = strdup("Write failed");
    }
    
    return result;
}

ZenoResult zeno_file_writeln(ZenoFile* file, const char* content) {
    ZenoResult result;
    
    if (!file || !file->handle) {
        result.is_ok = 0;
        result.data.err_msg = strdup("Invalid file handle");
        return result;
    }
    
    if (fprintf(file->handle, "%s\n", content) >= 0) {
        result.is_ok = 1;
        result.data.ok_value = NULL;
    } else {
        result.is_ok = 0;
        result.data.err_msg = strdup("Write failed");
    }
    
    return result;
}

ZenoResult zeno_file_close(ZenoFile* file) {
    ZenoResult result;
    
    if (!file || !file->handle) {
        result.is_ok = 0;
        result.data.err_msg = strdup("Invalid file handle");
        return result;
    }
    
    if (fclose(file->handle) == 0) {
        free(file->path);
        free(file->mode);
        free(file);
        result.is_ok = 1;
        result.data.ok_value = NULL;
    } else {
        result.is_ok = 0;
        result.data.err_msg = strdup("Failed to close file");
    }
    
    return result;
}

bool zeno_file_exists(const char* path) {
    return access(path, F_OK) == 0;
}

ZenoResult zeno_file_delete(const char* path) {
    ZenoResult result;
    
    if (remove(path) == 0) {
        result.is_ok = 1;
        result.data.ok_value = NULL;
    } else {
        result.is_ok = 0;
        result.data.err_msg = strdup("Failed to delete file");
    }
    
    return result;
}