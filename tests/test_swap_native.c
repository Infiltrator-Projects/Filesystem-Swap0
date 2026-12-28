// SPDX-License-Identifier: GPL-3.0-or-later
#include "swap_native.h"

#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define CHECK(condition)                                                        \
    do {                                                                        \
        if (!(condition)) {                                                     \
            (void)fprintf(stderr, "%s:%d: check failed: %s\n",              \
                          __FILE__, __LINE__, #condition);                       \
            exit(EXIT_FAILURE);                                                 \
        }                                                                       \
    } while (0)

#define TEST_PAGE 4096U

static int make_legacy(const char *path, uint32_t physical_pages)
{
    const int fd = open(path, O_CREAT | O_TRUNC | O_RDWR, 0600);
    if (fd < 0)
        return -1;
    if (ftruncate(fd, (off_t)((uint64_t)TEST_PAGE * physical_pages)) != 0) {
        (void)close(fd);
        return -1;
    }
    unsigned char page[TEST_PAGE];
    memset(page, 0, sizeof(page));
    for (uint32_t n = 1; n < physical_pages; ++n)
        if (n != 5u) page[n / 8u] |= (uint8_t)(1u << (n % 8u));
    memcpy(page + TEST_PAGE - 10U, "SWAP-SPACE", 10U);
    const ssize_t written = pwrite(fd, page, sizeof(page), 0);
    const int saved_errno = errno;
    (void)close(fd);
    errno = saved_errno;
    return written == (ssize_t)sizeof(page) ? 0 : -1;
}

static void test_legacy_is_not_misparsed(void)
{
    char path[] = "/tmp/defragmenter-swap-v0.XXXXXX";
    const int temp = mkstemp(path);
    CHECK(temp >= 0);
    (void)close(temp);
    CHECK(make_legacy(path, 20U) == 0);

    LdSwapSummary summary;
    char error[256];
    CHECK(ld_swap_read_summary(path, &summary, error, sizeof(error)) == 0);
    CHECK(summary.format == LD_SWAP_FORMAT_LEGACY);
    CHECK(summary.version == 0U && summary.page_size == TEST_PAGE);
    CHECK(strcmp(ld_swap_format_name(&summary), "linux-v0-legacy") == 0);
    CHECK(summary.last_page == 19u && summary.filesystem_pages == 20u);
    CHECK(summary.usable_pages == 18u && summary.bad_page_count == 1u);
    CHECK(summary.bad_pages[0] == 5u);
    CHECK(strcmp(ld_swap_byte_order_name(&summary), "unknown") == 0);
    CHECK(!summary.uuid_present && summary.label_length == 0u);
    ld_swap_summary_destroy(&summary);
    (void)unlink(path);
}

int main(void)
{
    test_legacy_is_not_misparsed();
    (void)puts("native swap parser tests passed");
    return 0;
}
