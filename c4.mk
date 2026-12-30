# c4.mk -- curl's part of c4's Makefile. c4 includes it from ports/curl/c4.mk,
# its submodule, and runs it from c4's root, with c4's tools and variables
# (ports/README.md in c4). Without it, c4 builds everything else.

# libcurl is upstream's units, compiled by c4lc against C4IX's libc with
# lib/curl_config.h (by hand: HTTP and HTTPS, BearSSL set up by C4IX's libtls,
# gzip and deflate by ports/zlib) at 32 and 64 bits: a static library, one
# object, which a program links whole with ports/zlib's libz.c4l, libtls's
# objects and BearSSL's (test-tls links c4/tests/curlget.c so). A port that
# uses it compiles with $(CURL_CFLAGS). ports/zlib's c4.mk comes after this one
# (make reads them by name), so what takes its flags is expanded late (=). At
# 64 bits also .curl/lp64, the same units -mlp64 (a 4-byte int, c4's
# plan-lp64 L8d), for LP64 programs, with zlib's .zlib/lp64: the 64-bit disk's
# build keeps it in $T/lib/lp64, beside libc's LP64 copy.
CU        := ports/curl
CU_UNITS  := $(shell cat $(CU)/c4/units.txt)
CU_HDRS   := $(wildcard $(CU)/include/curl/*.h $(CU)/lib/*.h $(CU)/lib/*/*.h) $(wildcard ports/zlib/*.h) \
             $(wildcard third_party/bearssl/inc/*.h src/c4ix/libc/include/*.h src/c4ix/libc/include/sys/*.h)
CU_DEFS   := -D __STDC__=1 -D CURL_STATICLIB
CURL_CFLAGS = -I $(CU)/include $(CU_DEFS) $(ZL_CFLAGS)
CU_FLAGS  = -O $(IMG_G) -mfuse -conforming -fno-builtin -c -D __C4IX_UNSIGNED_SIZE_T=2 \
             -D HAVE_CONFIG_H -D BUILDING_LIBCURL -D CURL_HIDDEN_SYMBOLS= $(CURL_CFLAGS) -I $(CU)/lib \
             -I third_party/bearssl/inc -I src/c4ix/libc/include
define CU_RULES
.curl/$(1)/%.c4o: $$(CU)/lib/%.c $$(CU_HDRS) $$(C4LC_LISP) .img_g | $(3)
	@mkdir -p $$(dir $$@)
	$(2) $$(CU_FLAGS) $(5) $$< $$@ > /dev/null
.curl/$(1)/libcurl.c4l: $$(CU_UNITS:%=.curl/$(1)/%.c4o) | $(4)
	./$(4) -r $$^ -o $$@ > /dev/null
endef
$(eval $(call CU_RULES,32,$(call lc32,-c 16000000),$(LC32_BIN),c4rlink32))
$(eval $(call CU_RULES,64,$(call lc64,-c 16000000),$(LC64_BIN),c4rlink))
$(eval $(call CU_RULES,lp64,$(call lc64,-c 16000000),$(LC64_BIN),c4rlink,-mlp64))
curl-objs: .curl/32/libcurl.c4l
PORT_OBJS += curl-objs
PHONY += curl-objs
.c4pc/disk64.tar: .curl/64/libcurl.c4l .curl/lp64/libcurl.c4l
# test-tls links c4/tests/curlget.c with these when they are here (LP64:
# PORTS_LP64=1's 64-bit programs)
CURL_TLS_DEPS := .curl/32/libcurl.c4l .curl/64/libcurl.c4l .curl/lp64/libcurl.c4l .zlib/32/libz.c4l .zlib/64/libz.c4l \
                 .zlib/lp64/libz.c4l $(CU)/c4/tests/curlget.c
