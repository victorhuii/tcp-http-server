#define _POSIX_C_SOURCE 200809L
#include "gzip.h"
#include <arpa/inet.h>
#include <errno.h>
#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#define CAP 131072
static int queue[64], head, tail, count;
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t ready = PTHREAD_COND_INITIALIZER;
static int sendall(int fd, const void *p, size_t n) {
  const char *s = p;
  while (n) {
    ssize_t k = send(fd, s, n, 0);
    if (k < 0 && errno == EINTR)
      continue;
    if (k <= 0)
      return -1;
    s += k;
    n -= (size_t)k;
  }
  return 0;
}
static int token(const char *s) {
  if (!*s)
    return 0;
  for (; *s; s++)
    if (!strchr("!#$%&'*+-.^_`|~", *s) && !(*s >= '0' && *s <= '9') &&
        !(*s >= 'A' && *s <= 'Z') && !(*s >= 'a' && *s <= 'z'))
      return 0;
  return 1;
}
static int has(const char *s, const char *word) {
  char copy[1024];
  if (strlen(s) >= sizeof copy)
    return 0;
  strcpy(copy, s);
  char *save = NULL;
  for (char *p = strtok_r(copy, ",", &save); p;
       p = strtok_r(NULL, ",", &save)) {
    while (*p == ' ' || *p == '\t')
      p++;
    char *end = p + strlen(p);
    while (end > p && (end[-1] == ' ' || end[-1] == '\t'))
      *--end = 0;
    if (!strcasecmp(p, word))
      return 1;
  }
  return 0;
}
static void reply(int fd, int code, const unsigned char *body, size_t n,
                  int close_conn, int zip, int is_head) {
  unsigned char *compressed = NULL;
  size_t len = n;
  if (zip) {
    compressed = gzip_encode(body, n, &len);
    if (!compressed)
      return;
  }
  char h[512];
  const char *reason = code == 200   ? "OK"
                       : code == 404 ? "Not Found"
                       : code == 405 ? "Method Not Allowed"
                       : code == 413 ? "Content Too Large"
                       : code == 501 ? "Not Implemented"
                                     : "Bad Request";
  int k = snprintf(h, sizeof h,
                   "HTTP/1.1 %d %s\r\nContent-Length: %zu\r\nContent-Type: "
                   "application/octet-stream\r\nConnection: %s\r\nVary: "
                   "Accept-Encoding\r\n%s%s\r\n",
                   code, reason, len, close_conn ? "close" : "keep-alive",
                   zip ? "Content-Encoding: gzip\r\n" : "",
                   code == 405 ? "Allow: GET, HEAD, POST\r\n" : "");
  if (sendall(fd, h, (size_t)k) == 0 && !is_head)
    sendall(fd, compressed ? compressed : body, len);
  free(compressed);
}
static void handle(int fd) {
  unsigned char *buf = malloc(CAP);
  if (!buf)
    return;
  size_t used = 0;
  struct timeval timeout = {5, 0};
  setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof timeout);
  setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof timeout);
  for (int requests = 0; requests < 100; requests++) {
    size_t end = 0;
    while (!end) {
      for (size_t i = 0; i + 3 < used; i++)
        if (!memcmp(buf + i, "\r\n\r\n", 4)) {
          end = i + 4;
          break;
        }
      if (end)
        break;
      if (used >= 16384)
        goto bad;
      ssize_t n = recv(fd, buf + used, CAP - used, 0);
      if (n <= 0)
        goto done;
      used += (size_t)n;
    }
    if (end > 16384 || memchr(buf, 0, end))
      goto bad;
    char headers[16385];
    memcpy(headers, buf, end);
    headers[end] = 0;
    char *line_end = strstr(headers, "\r\n");
    if (!line_end)
      goto bad;
    *line_end = 0;
    if (strchr(headers, '\t') || headers[0] == ' ' ||
        strchr(headers, ' ') == NULL)
      goto bad;
    char *first = strchr(headers, ' '), *second = strchr(first + 1, ' ');
    if (!second || strchr(second + 1, ' ') || second == first + 1)
      goto bad;
    char method[16], path[2048], version[16], extra;
    if (sscanf(headers, "%15s %2047s %15s %c", method, path, version, &extra) !=
            3 ||
        strcmp(version, "HTTP/1.1") || path[0] != '/' || !token(method))
      goto bad;
    size_t length = 0;
    int seen_length = 0, host = 0, close_conn = requests == 99, zip = 0,
        transfer = 0;
    char *p = line_end + 2;
    while (*p) {
      char *next = strstr(p, "\r\n");
      if (!next)
        goto bad;
      *next = 0;
      if (!*p)
        break;
      char *colon = strchr(p, ':');
      if (!colon)
        goto bad;
      *colon = 0;
      if (!token(p))
        goto bad;
      char *v = colon + 1;
      while (*v == ' ' || *v == '\t')
        v++;
      for (char *x = v; *x; x++)
        if (((unsigned char)*x < 32 && *x != '\t') || (unsigned char)*x == 127)
          goto bad;
      if (!strcasecmp(p, "Host")) {
        if (host++ || !*v)
          goto bad;
      }
      if (!strcasecmp(p, "Content-Length")) {
        if (seen_length++ || !*v)
          goto bad;
        for (char *x = v; *x; x++) {
          if (*x < '0' || *x > '9')
            goto bad;
          if (length > 65536 / 10)
            goto large;
          length = length * 10 + (size_t)(*x - '0');
          if (length > 65536)
            goto large;
        }
      }
      if (!strcasecmp(p, "Transfer-Encoding"))
        transfer = 1;
      if (!strcasecmp(p, "Connection") && has(v, "close"))
        close_conn = 1;
      if (!strcasecmp(p, "Expect"))
        goto bad;
      if (!strcasecmp(p, "Accept-Encoding") && has(v, "gzip"))
        zip = 1;
      p = next + 2;
    }
    if (!host)
      goto bad;
    if (transfer) {
      reply(fd, 501, (const unsigned char *)"transfer encoding unsupported\n",
            30, 1, 0, 0);
      goto done;
    }
    while (used < end + length) {
      ssize_t n = recv(fd, buf + used, CAP - used, 0);
      if (n <= 0)
        goto done;
      used += (size_t)n;
    }
    int is_head = !strcmp(method, "HEAD");
    if (strcmp(method, "GET") && strcmp(method, "POST") && !is_head)
      reply(fd, 405, (const unsigned char *)"method unsupported\n", 19,
            close_conn, 0, 0);
    else if (!strcmp(path, "/echo"))
      reply(fd, 200, buf + end, length, close_conn, zip, is_head);
    else if (!strcmp(path, "/"))
      reply(fd, 200, (const unsigned char *)"raw tcp http server\n", 20,
            close_conn, zip, is_head);
    else
      reply(fd, 404, (const unsigned char *)"not found\n", 10, close_conn, zip,
            is_head);
    memmove(buf, buf + end + length, used - end - length);
    used -= end + length;
    if (close_conn)
      goto done;
    continue;
  large:
    reply(fd, 413, (const unsigned char *)"body too large\n", 15, 1, 0, 0);
    goto done;
  bad:
    reply(fd, 400, (const unsigned char *)"bad request\n", 12, 1, 0, 0);
    goto done;
  }
done:
  free(buf);
}
static void *worker(void *unused) {
  (void)unused;
  for (;;) {
    pthread_mutex_lock(&lock);
    while (!count)
      pthread_cond_wait(&ready, &lock);
    int fd = queue[head];
    head = (head + 1) % 64;
    count--;
    pthread_mutex_unlock(&lock);
    handle(fd);
    close(fd);
  }
  return NULL;
}
int main(int argc, char **argv) {
  int port = 8080;
  if (argc > 2)
    return 2;
  if (argc == 2) {
    char *end;
    errno = 0;
    long value = strtol(argv[1], &end, 10);
    if (errno || !*argv[1] || *end || value < 0 || value > 65535)
      return 2;
    port = (int)value;
  }
  if (port < 0 || port > 65535)
    return 2;
  signal(SIGPIPE, SIG_IGN);
  int fd = socket(AF_INET, SOCK_STREAM, 0), one = 1;
  setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
  struct sockaddr_in a = {0};
  a.sin_family = AF_INET;
  inet_pton(AF_INET, "127.0.0.1", &a.sin_addr);
  a.sin_port = htons((unsigned short)port);
  if (bind(fd, (struct sockaddr *)&a, sizeof a) || listen(fd, 64)) {
    perror("listen");
    return 1;
  }
  socklen_t size = sizeof a;
  getsockname(fd, (struct sockaddr *)&a, &size);
  printf("LISTEN %u\n", ntohs(a.sin_port));
  fflush(stdout);
  for (int i = 0; i < 8; i++) {
    pthread_t t;
    if (pthread_create(&t, NULL, worker, NULL))
      return 1;
    pthread_detach(t);
  }
  for (;;) {
    int client = accept(fd, NULL, NULL);
    if (client < 0) {
      if (errno == EINTR)
        continue;
      break;
    }
    pthread_mutex_lock(&lock);
    if (count == 64)
      close(client);
    else {
      queue[tail] = client;
      tail = (tail + 1) % 64;
      count++;
      pthread_cond_signal(&ready);
    }
    pthread_mutex_unlock(&lock);
  }
  close(fd);
  return 0;
}
