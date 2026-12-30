# c4-images.sh c4ix|c4ix64 -- curl's part of c4's build-images.sh (c4ix) and of
# c4pc's src/c4pc/disk64.sh (c4ix64), which source it from c4's root
# (ports/README.md in c4). No program and nothing on the disk: the static
# library make built (c4.mk), kept beside libc ($PB/lib, and the 64-bit
# disk's $T/lib) for what links with it, NetSurf. At 64 bits its LP64 copy
# (-mlp64, c4's plan-lp64 L8d) too, beside libc's in $T/lib/lp64.
case "$1" in
c4ix)   if [ -f .curl/32/libcurl.c4l ]; then keep .curl/32/libcurl.c4l lib/libcurl.c4l; fi ;;
c4ix64) cp .curl/64/libcurl.c4l $T/lib/libcurl.c4l
        mkdir -p $T/lib/lp64 && cp .curl/lp64/libcurl.c4l $T/lib/lp64/libcurl.c4l ;;
esac
