#define _GNU_SOURCE
#include <gnu/libc-version.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>
#if defined(__x86_64__)
#include <cpuid.h>
#endif

static void *(*volatile copy_bytes)(void *, const void *, size_t) = memcpy;
static void *(*volatile move_bytes)(void *, const void *, size_t) = memmove;

static void fail(const char *operation, size_t length, size_t offset)
{
    fprintf(stderr, "%s failed (length %zu, offset %zu)\n", operation, length, offset);
    exit(EXIT_FAILURE);
}

static unsigned char *guarded(size_t length, size_t page)
{
    unsigned char *map = mmap(NULL, length + 2 * page, PROT_NONE,
                             MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (map == MAP_FAILED || mprotect(map + page, length, PROT_READ | PROT_WRITE) < 0) {
        perror("guarded buffer");
        exit(EXIT_FAILURE);
    }
    return map + page;
}

static void fill(unsigned char *buffer, size_t length)
{
    uint32_t pattern = 1;
    for (size_t i = 0; i < length; ++i) {
        pattern = pattern * 1664525u + 1013904223u;
        buffer[i] = pattern >> 24;
    }
}

static void check(void)
{
    long sys_page = sysconf(_SC_PAGESIZE);
    if (sys_page <= 0)
        fail("page size", 0, 0);
    size_t page = sys_page;
    size_t length = ((1u << 20) + page - 1) / page * page;
    unsigned char *source = guarded(length, page);
    unsigned char *target = guarded(length, page);
    size_t sizes[] = {0, 1, 15, 16, 17, 31, 32, 33, 63, 64, 65, 127, 128, 129,
                      4095, 4096, 4097, page - 1, page, page + 1, length - 65, length};
    fill(source, length);
    if (mprotect(source, length, PROT_READ) < 0) {
        perror("read-only source");
        exit(EXIT_FAILURE);
    }
    for (size_t i = 0; i < sizeof(sizes) / sizeof(sizes[0]); ++i) {
        size_t size = sizes[i];
        for (size_t end = 0; end < 2; ++end) {
            size_t offset = end ? length - size : 0;
            memset(target, 0, length);
            if (copy_bytes(target + offset, source + offset, size) != target + offset ||
                memcmp(target + offset, source + offset, size) != 0)
                fail("memcpy", size, offset);
            size_t untouched_offset = end ? 0 : size;
            for (size_t j = 0; j < length - size; ++j)
                if (target[untouched_offset + j] != 0)
                    fail("memcpy bounds", size, offset);
        }
    }

    size_t distances[] = {0, 1, 15, 31, 32, 63, 64, 4093};
    for (size_t i = 0; i < sizeof(distances) / sizeof(distances[0]); ++i) {
        size_t distance = distances[i];
        size_t size = length - distance;
        for (size_t reverse = 0; reverse < 2; ++reverse) {
            size_t from = reverse ? distance : 0;
            size_t to = reverse ? 0 : distance;
            copy_bytes(target, source, length);
            if (move_bytes(target + to, target + from, size) != target + to ||
                memcmp(target + to, source + from, size) != 0)
                fail("memmove overlap", size, distance);
            size_t untouched_offset = reverse ? size : 0;
            if (memcmp(target + untouched_offset, source + untouched_offset, distance) != 0)
                fail("memmove bounds", size, distance);
        }
    }
    munmap(source - page, length + 2 * page);
    munmap(target - page, length + 2 * page);
    puts("copy checks passed");
}

static double now(void)
{
    struct timespec stamp;
    if (clock_gettime(CLOCK_MONOTONIC, &stamp) < 0) {
        perror("clock_gettime");
        exit(EXIT_FAILURE);
    }
    return stamp.tv_sec + 1e-9 * stamp.tv_nsec;
}

static void bench(size_t length, size_t offset)
{
    void *source_alloc;
    void *target_alloc;
    if (posix_memalign(&source_alloc, 4096, length + 64) ||
        posix_memalign(&target_alloc, 4096, length + 64))
        fail("allocation", length, offset);

    unsigned char *source = source_alloc;
    unsigned char *target = target_alloc;
    fill(source, length);
    memset(target, 0, length + 64);
    unsigned char *from = source;
    unsigned char *to = target + offset;
    const size_t iterations = (1u << 30) / length;
    for (size_t sample = 0; sample < 3; ++sample) {
        double start = now();
        for (size_t i = 0; i < iterations; ++i) {
            copy_bytes(to, from, length);
            unsigned char *swap = to;
            to = from;
            from = swap;
        }
        double elapsed = now() - start;
        if (memcmp(source, target + offset, length) != 0)
            fail("timed memcpy", length, offset);
        printf("copy length=%zu offset=%zu sample=%zu %.3f GiB/s\n",
               length, offset, sample + 1, 1.0 / elapsed);
    }
    free(source);
    free(target);
}

int main(int argc, char **argv)
{
    if (argc > 2 || (argc == 2 && strcmp(argv[1], "--bench") != 0)) {
        fprintf(stderr, "Usage: %s [--bench]\n", argv[0]);
        return EXIT_FAILURE;
    }
    const char *tunables = getenv("GLIBC_TUNABLES");
    printf("glibc %s, GLIBC_TUNABLES=%s\n", gnu_get_libc_version(), tunables ? tunables : "(unset)");
#if defined(__x86_64__)
    unsigned int eax, ebx, ecx, edx;
    if (__get_cpuid_count(7, 0, &eax, &ebx, &ecx, &edx))
        printf("ERMS=%u FSRM=%u AVX2=%u\n", (ebx >> 9) & 1, (edx >> 4) & 1, (ebx >> 5) & 1);
#endif
    check();
    if (argc == 2)
        for (size_t length = 1u << 15; length <= (1u << 27); length <<= 4) {
            bench(length, 0);
            bench(length, 17);
        }
    return EXIT_SUCCESS;
}
