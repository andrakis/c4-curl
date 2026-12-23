# curl for C4IX

This branch, `c4`, is curl at upstream's tag `curl-8_14_1` (curl/curl) with
C4IX's port on top. c4 (andrakis/c4) has it as the submodule `ports/curl`
and includes `c4.mk` from it (c4's `ports/README.md`). NetSurf's fetcher
(`content/fetchers/curl.c`) is what it is for.

8.14.1 because it is the last curl with BearSSL, the TLS C4IX has: 8.15.0
removed `lib/vtls/bearssl.c` (BearSSL has no TLS 1.3). Fixes after it reach
this branch only by hand.

It is libcurl alone (no `curl` program), built for what NetSurf needs:
HTTP/1.1 and HTTPS, cookies, proxies, HTTP authentication (Basic and
Digest), forms and MIME, and gzip and deflate (`ports/zlib`, which it needs:
`c4/needs.txt`). Not FTP, FILE, the mail protocols or the others, not
HTTP/2, not IPv6 (C4IX has none), and no resolver of its own: a name is
looked up by C4IX's `getaddrinfo`, and the lookup blocks.

Upstream's files are as they are but for two, each a commit of its own:

- `include/curl/system.h`: a branch for c4lc (`__c4_inttypes__`), whose
  `curl_off_t` is `long long`. For a compiler it does not know, curl takes
  `long`, which is 32 bits on C4IX's 32-bit system, and refuses to build
  ("curl_off_t must be exactly 64 bits").
- `lib/vtls/bearssl.c`: under `USE_C4IX_LIBTLS` (which C4IX's
  `curl_config.h` defines), the client is set up by C4IX's libtls
  (`tls_c4_client_setup`, src/c4ix/tls in c4) in place of
  `br_ssl_client_init_full`, this file's X.509 engine and its decoding of
  every root of the CA file at each connection. So libcurl has what C4IX's
  `fetch` has: the accelerated primitives, the roots decoded only when a
  certificate names one, libtls's checks of the chain, the name and the
  dates (and its words for a refusal: "certificate refused: expired"), TLS
  1.2 with libtls's suites, X25519 first, and random numbers from the
  kernel. Upstream's code stays beside it, under `#else`.

The port's own files:

| path | what it is |
|---|---|
| `lib/curl_config.h` | by hand, for C4IX's libc at both word sizes (`__c4_word__`), in place of `./configure`'s |
| `c4.mk` | c4's rules: libcurl's units by c4lc for 32 and 64 bits (`.curl/32`, `.curl/64`); `CURL_CFLAGS` for what uses it |
| `c4-images.sh` | its part of c4's image builds: the library kept beside libc |
| `c4/units.txt` | the units: every `.c` under `lib/`, each compiled to nothing where `curl_config.h` turns it off |
| `c4/needs.txt` | zlib |
| `c4/tests/curlget.c` | the test program: one or more URLs, easy or multi, each body's CRC-32 |

curl's build passes `-D __STDC__=1`: c4lc defines no `__STDC__`, and
`system.h` and `curl.h` choose their macros by it.

Its test is in c4's `make test-tls`: where `ports/curl` is here, curlget
goes on both machines' disks, linked with `libcurl.c4l`, `libz.c4l`,
libtls and BearSSL, and fetches from the test's servers what `fetch`
does, plus gzip and deflate bodies, a POST and three URLs at once.
