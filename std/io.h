#ifndef STD_IO_H
#define STD_IO_H

#include <stdio.h>

// Standard I/O functions for Zeno language
void println(const char* msg);
void print(const char* msg);
int read_line(char* buffer, int size);
void write_file(const char* filename, const char* content);
char* read_file(const char* filename);

#endif