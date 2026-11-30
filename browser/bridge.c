
#include <sys/socket.h>
#include <sys/types.h>
static ssize_t lab_recv(int, void *, size_t, int);
static ssize_t lab_send(int, const void *, size_t, int);
static int lab_setsockopt(int, int, int, const void *, socklen_t);
#define main native_main
#define recv lab_recv
#define send lab_send
#define setsockopt lab_setsockopt
#include "../src/server.c"
#undef main
#undef recv
#undef send
#undef setsockopt
static const unsigned char *input;
static size_t input_n, input_i, chunk;
static unsigned char output[262144];
static size_t output_n;
static ssize_t lab_recv(int fd, void *p, size_t n, int flags) {
  (void)fd;
  (void)flags;
  if (n > input_n - input_i)
    n = input_n - input_i;
  if (chunk && n > chunk)
    n = chunk;
  memcpy(p, input + input_i, n);
  input_i += n;
  return (ssize_t)n;
}
static ssize_t lab_send(int fd, const void *p, size_t n, int flags) {
  (void)fd;
  (void)flags;
  if (chunk && n > chunk)
    n = chunk;
  if (n > sizeof output - output_n) {
    errno = ENOBUFS;
    return -1;
  }
  memcpy(output + output_n, p, n);
  output_n += n;
  return (ssize_t)n;
}
static int lab_setsockopt(int fd, int level, int option, const void *p,
                          socklen_t n) {
  (void)fd;
  (void)level;
  (void)option;
  (void)p;
  (void)n;
  return 0;
}
int lab_run(const unsigned char *p, int n, int fragment) {
  if (n < 0 || n > 65536 || fragment < 0)
    return -1;
  input = p;
  input_n = (size_t)n;
  input_i = output_n = 0;
  chunk = (size_t)fragment;
  handle(0);
  return (int)output_n;
}
unsigned char *lab_output(void) { return output; }
