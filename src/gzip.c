#include "gzip.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
typedef struct {
  unsigned char *p;
  size_t bit;
} Bits;
static void put(Bits *b, unsigned v, int n) {
  for (int i = 0; i < n; i++, b->bit++)
    if (v & (1u << i))
      b->p[b->bit / 8] |= (unsigned char)(1u << (b->bit % 8));
}
static unsigned rev(unsigned x, int n) {
  unsigned r = 0;
  while (n--) {
    r = (r << 1) | (x & 1);
    x >>= 1;
  }
  return r;
}
static void symbol(Bits *b, unsigned s) {
  unsigned c;
  int n;
  if (s <= 143) {
    c = 0x30 + s;
    n = 8;
  } else if (s <= 255) {
    c = 0x190 + s - 144;
    n = 9;
  } else if (s <= 279) {
    c = s - 256;
    n = 7;
  } else {
    c = 0xc0 + s - 280;
    n = 8;
  }
  put(b, rev(c, n), n);
}
static const unsigned lb[] = {3,  4,  5,  6,   7,   8,   9,   10,  11, 13,
                              15, 17, 19, 23,  27,  31,  35,  43,  51, 59,
                              67, 83, 99, 115, 131, 163, 195, 227, 258};
static const int le[] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2,
                         2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
static const unsigned db[] = {1,    2,    3,    4,     5,     7,    9,    13,
                              17,   25,   33,   49,    65,    97,   129,  193,
                              257,  385,  513,  769,   1025,  1537, 2049, 3073,
                              4097, 6145, 8193, 12289, 16385, 24577};
static const int de[] = {0, 0, 0, 0, 1, 1, 2, 2,  3,  3,  4,  4,  5,  5,  6,
                         6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13};
static void little(unsigned char *p, uint32_t n) {
  for (int i = 0; i < 4; i++)
    p[i] = (unsigned char)(n >> (8 * i));
}
unsigned char *gzip_encode(const unsigned char *in, size_t n, size_t *size) {
  if (n > 65536)
    return NULL;
  size_t capacity = n * 2 + 1024;
  unsigned char *out = calloc(capacity, 1);
  if (!out)
    return NULL;
  const unsigned char header[] = {31, 139, 8, 0, 0, 0, 0, 0, 0, 255};
  memcpy(out, header, 10);
  Bits b = {out, 80};
  put(&b, 1, 1);
  put(&b, 1, 2); /* final block, fixed Huffman */
  for (size_t i = 0; i < n;) {
    size_t best = 0, distance = 0, start = i > 1024 ? i - 1024 : 0;
    for (size_t j = i; j > start;) {
      --j;
      if (in[j] != in[i])
        continue;
      size_t k = 1;
      while (k < 258 && i + k < n && in[j + k] == in[i + k])
        k++;
      if (k > best) {
        best = k;
        distance = i - j;
        if (k == 258)
          break;
      }
    }
    if (best >= 3) {
      unsigned c = 0;
      while (c < 28 && lb[c + 1] <= best)
        c++;
      symbol(&b, 257 + c);
      put(&b, (unsigned)(best - lb[c]), le[c]);
      unsigned d = 0;
      while (d < 29 && db[d + 1] <= distance)
        d++;
      put(&b, rev(d, 5), 5);
      put(&b, (unsigned)(distance - db[d]), de[d]);
      i += best;
    } else
      symbol(&b, in[i++]);
  }
  symbol(&b, 256);
  size_t end = (b.bit + 7) / 8;
  uint32_t crc = 0xffffffffu;
  for (size_t i = 0; i < n; i++) {
    crc ^= in[i];
    for (int k = 0; k < 8; k++)
      crc = (crc >> 1) ^ (0xedb88320u & (0u - (crc & 1)));
  }
  little(out + end, ~crc);
  little(out + end + 4, (uint32_t)n);
  *size = end + 8;
  return out;
}
