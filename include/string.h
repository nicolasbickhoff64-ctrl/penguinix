#ifndef STRING_H
#define STRING_H

#include <stdint.h>
#include <stddef.h>

int strlen(char *str);
int strcmp(const char *str1, const char *str2);
int strncmp(const char *str1, const char *str2, size_t n);
void *memmove(void *dest, const void *src, size_t n);
void* memset(void* s, int c, size_t n);

#endif
