/* SPDX-License-Identifier: GPL-3.0-only
 * The few C library calls the stand-in tape uses, for the browser: there is no library there. */
#include <stddef.h>
#include <stdint.h>
void *memset(void *d, int c, size_t n) { uint8_t *p = d; while (n--) *p++ = (uint8_t)c; return d; }
void *memcpy(void *d, const void *s, size_t n) { uint8_t *p = d; const uint8_t *q = s; while (n--) *p++ = *q++; return d; }
void *memmove(void *d, const void *s, size_t n) { uint8_t *p = d; const uint8_t *q = s; if (p < q) while (n--) *p++ = *q++; else while (n--) p[n] = q[n]; return d; }
int strcmp(const char *a, const char *b) { while (*a && *a == *b) a++, b++; return (uint8_t)*a - (uint8_t)*b; }
int strncmp(const char *a, const char *b, size_t n) { while (n && *a && *a == *b) a++, b++, n--; return n ? (uint8_t)*a - (uint8_t)*b : 0; }
size_t strlen(const char *s) { size_t n = 0; while (s[n]) n++; return n; }
char *strcpy(char *d, const char *s) { char *r = d; while ((*d++ = *s++)) {} return r; }
char *strncpy(char *d, const char *s, size_t n) { char *r = d; while (n && (*d = *s)) d++, s++, n--; while (n--) *d++ = 0; return r; }
char *strstr(const char *s, const char *w) { size_t n = strlen(w); for (; *s; s++) if (!strncmp(s, w, n)) return (char *)(uintptr_t)s; return 0; }
double fmod(double a, double b) { return b == 0 ? 0 : a - (double)(int64_t)(a / b) * b; }
double strtod(const char *s, char **e) { double v = 0, f = 0.1; int neg = *s == '-'; if (neg) s++; while (*s >= '0' && *s <= '9') v = v * 10 + (*s++ - '0'); if (*s == '.') for (s++; *s >= '0' && *s <= '9'; s++, f *= 0.1) v += (*s - '0') * f; if (e) *e = (char *)(uintptr_t)s; return neg ? -v : v; }
