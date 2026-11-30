#ifndef GZIP_H
#define GZIP_H
#include <stddef.h>
unsigned char *gzip_encode(const unsigned char *in, size_t n, size_t *size);
#endif
