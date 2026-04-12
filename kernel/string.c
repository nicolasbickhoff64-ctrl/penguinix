#include <stdint.h>
#include <stddef.h>

int strlen(char *str) {
    char *p = str;
    while (*str != '\0') str++;
    return (int)str - (int)p;
}

int strcmp(const char *str1, const char *str2) {
    while (*str1 && (*str1 == *str2)) {
        str1++;
        str2++;
    }
    return (unsigned char)*str1 - (unsigned char)*str2;
}

int strncmp(const char *s1, const char *s2, int n) {
    while (n > 0 && *s1 && (*s1 == *s2)) {
        s1++;
        s2++;
        n--;
    }

    if (n == 0)
        return 0;

    return (unsigned char)*s1 - (unsigned char)*s2;
}

void *memmove(void *dest, const void *src, size_t n) {
    unsigned char *d = (unsigned char *)dest;
    const unsigned char *s = (const unsigned char *)src;

    if (d < s) {
        // Copia do início para o fim
        while (n--) {
            *d++ = *s++;
        }
    } else if (d > s) {
        // Copia do fim para o início para evitar sobreposição
        d += n;
        s += n;
        while (n--) {
            *--d = *--s;
        }
    }
    return dest;
}

void* memset(void* s, int c, size_t n) {
    unsigned char* p = s;
    while (n--) {
        *p++ = (unsigned char)c;
    }
    return s;
}

void* memcpy(void *dst, void *src, size_t n) {
    unsigned char *p = dst;
    unsigned char *p1 = src;
    while (n--) {
        *p++ = (uint8_t)*p1++;
    }
    return dst;
}

char* strcpy(char* dest, const char* source) {
    int i = 0;

    while ((dest[i] = source[i]) != '\0')
    {
        i++;
    }

    return dest;
}
