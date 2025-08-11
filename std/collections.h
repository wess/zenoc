#ifndef STD_COLLECTIONS_H
#define STD_COLLECTIONS_H

#include <stdlib.h>
#include <stddef.h>

// Array implementation for Zeno language
typedef struct {
    void* data;
    size_t length;
    size_t capacity;
    size_t element_size;
} Array;

// Array functions
Array* Array_new(size_t element_size);
void Array_free(Array* arr);
void Array_push(Array* arr, void* element);
void* Array_get(Array* arr, size_t index);
void Array_set(Array* arr, size_t index, void* element);
size_t Array_length(Array* arr);

// HashMap implementation
typedef struct HashMap HashMap;
HashMap* HashMap_new(void);
void HashMap_free(HashMap* map);
void HashMap_set(HashMap* map, const char* key, void* value);
void* HashMap_get(HashMap* map, const char* key);

#endif