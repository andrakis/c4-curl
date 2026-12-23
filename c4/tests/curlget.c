/* curlget.c: libcurl on C4IX, for test-tls (ports/curl, c4/README.md).
 *
 *   curlget [-k] [-L] [-z] [-d DATA] [-m] URL...
 *
 * Fetches each URL with curl's easy interface, or with -m all at once on
 * one multi handle (curl_multi_poll, which a socketpair wakes), as NetSurf's
 * fetcher does. For each it prints the body's CRC-32 and length, as C4IX's
 * crc32 does, "CRC LEN", then a line "curlget: URL: HTTP CODE, suite 0xXXXX
 * (TLS)" or "curlget: URL: error N: MESSAGE". -k checks no certificate, -L
 * follows redirects, -z asks for gzip and deflate (curl inflates them),
 * -d posts DATA. A body under 200 bytes is printed too. Exit 0, 3 if a
 * certificate was refused, 2 for an HTTP status of 400 and up, 1 otherwise. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <curl/curl.h>
#include <bearssl.h>
#include "zlib.h"

#define MAXURL 8

struct job {
  const char *url;
  CURL *h;
  unsigned long crc, len;
  char small[200];
  unsigned suite;                 /* the TLS cipher suite, read while connected */
  char err[CURL_ERROR_SIZE];
};

static size_t body(char *p, size_t size, size_t n, void *ctx) {
  struct job *j = ctx;
  size_t k = size * n;
  if (!j->suite) {
    /* while the connection is there: a server that closes it after the
       answer leaves none to ask once the transfer is done */
    struct curl_tlssessioninfo *ti = 0;
    if (curl_easy_getinfo(j->h, CURLINFO_TLS_SSL_PTR, &ti) == CURLE_OK && ti && ti->internals) {
      br_ssl_session_parameters p;
      br_ssl_engine_get_session_parameters(&((br_ssl_client_context *)ti->internals)->eng, &p);
      j->suite = p.cipher_suite;
    }
  }
  j->crc = crc32(j->crc, (const unsigned char *)p, (uInt)k);
  if (j->len + k < sizeof j->small) memcpy(j->small + j->len, p, k);
  j->len += k;
  return k;
}

static int insecure, follow, gz;
static const char *post;

static void setup(struct job *j) {
  j->h = curl_easy_init();
  j->crc = crc32(0L, Z_NULL, 0);
  curl_easy_setopt(j->h, CURLOPT_URL, j->url);
  curl_easy_setopt(j->h, CURLOPT_WRITEFUNCTION, body);
  curl_easy_setopt(j->h, CURLOPT_WRITEDATA, j);
  curl_easy_setopt(j->h, CURLOPT_ERRORBUFFER, j->err);
  curl_easy_setopt(j->h, CURLOPT_TIMEOUT, 120L);
  if (insecure) {
    curl_easy_setopt(j->h, CURLOPT_SSL_VERIFYPEER, 0L);
    curl_easy_setopt(j->h, CURLOPT_SSL_VERIFYHOST, 0L);
  }
  if (follow) curl_easy_setopt(j->h, CURLOPT_FOLLOWLOCATION, 1L);
  if (gz) curl_easy_setopt(j->h, CURLOPT_ACCEPT_ENCODING, "gzip, deflate");
  if (post) curl_easy_setopt(j->h, CURLOPT_POSTFIELDS, post);
}

/* the job's lines; its exit status */
static int report(struct job *j, CURLcode r) {
  long code = 0;
  printf("%08lx %lu\n", j->crc, j->len);
  if (j->len < sizeof j->small) {
    j->small[j->len] = 0;
    if (j->len) printf("%s%s", j->small, j->small[j->len - 1] == '\n' ? "" : "\n");
  }
  if (r != CURLE_OK) {
    printf("curlget: %s: error %d: %s\n", j->url, (int)r, j->err[0] ? j->err : curl_easy_strerror(r));
    return r == CURLE_PEER_FAILED_VERIFICATION ? 3 : 1;
  }
  curl_easy_getinfo(j->h, CURLINFO_RESPONSE_CODE, &code);
  printf("curlget: %s: HTTP %ld", j->url, code);
  if (j->suite) printf(", suite 0x%04x", j->suite);
  printf("\n");
  return code >= 400 ? 2 : 0;
}

int main(int argc, char **argv) {
  struct job jobs[MAXURL];
  int n = 0, i, multi = 0, st = 0;
  memset(jobs, 0, sizeof jobs);
  for (i = 1; i < argc; i++) {
    if (!strcmp(argv[i], "-k")) insecure = 1;
    else if (!strcmp(argv[i], "-L")) follow = 1;
    else if (!strcmp(argv[i], "-z")) gz = 1;
    else if (!strcmp(argv[i], "-m")) multi = 1;
    else if (!strcmp(argv[i], "-d") && i + 1 < argc) post = argv[++i];
    else if (n < MAXURL) jobs[n++].url = argv[i];
  }
  if (!n) {
    fprintf(stderr, "usage: curlget [-k] [-L] [-z] [-d DATA] [-m] URL...\n");
    return 4;
  }
  if (curl_global_init(CURL_GLOBAL_DEFAULT) != CURLE_OK) { printf("curlget: curl_global_init failed\n"); return 1; }
  printf("curlget: %s\n", curl_version());
  if (!multi) {
    for (i = 0; i < n; i++) {
      int s;
      setup(&jobs[i]);
      s = report(&jobs[i], curl_easy_perform(jobs[i].h));
      if (s > st) st = s;
      curl_easy_cleanup(jobs[i].h);
    }
  } else {
    CURLM *m = curl_multi_init();
    int running = 1, left;
    CURLMsg *msg;
    for (i = 0; i < n; i++) { setup(&jobs[i]); curl_multi_add_handle(m, jobs[i].h); }
    while (running) {
      if (curl_multi_perform(m, &running) != CURLM_OK) break;
      if (running) curl_multi_poll(m, NULL, 0, 1000, NULL);
    }
    while ((msg = curl_multi_info_read(m, &left)))
      if (msg->msg == CURLMSG_DONE)
        for (i = 0; i < n; i++)
          if (jobs[i].h == msg->easy_handle) {
            int s = report(&jobs[i], msg->data.result);
            if (s > st) st = s;
          }
    for (i = 0; i < n; i++) { curl_multi_remove_handle(m, jobs[i].h); curl_easy_cleanup(jobs[i].h); }
    curl_multi_cleanup(m);
  }
  curl_global_cleanup();
  return st;
}
