#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <unistd.h>

/* TweetNaCl key-generation support. The runtime verifier does not generate
 * keys, but the upstream translation unit also exports keypair functions.
 * Keep those functions backed by the OS CSPRNG rather than a weak fallback. */
void randombytes(unsigned char *out, unsigned long long length) {
    int fd = open("/dev/urandom", O_RDONLY);
    if (fd < 0) abort();
    while (length > 0) {
        size_t chunk = length > 1048576ULL ? 1048576U : (size_t)length;
        ssize_t n = read(fd, out, chunk);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) { close(fd); abort(); }
        out += (size_t)n;
        length -= (unsigned long long)n;
    }
    close(fd);
}
