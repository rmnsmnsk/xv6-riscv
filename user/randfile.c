#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/fcntl.h"
#include "user/user.h"

#define CHUNK_SIZE (8 * 1024)

static uchar buffer[CHUNK_SIZE];

static void
usage(void)
{
  fprintf(2, "usage:\n");
  fprintf(2, "  randfile create FILE SIZE SEED\n");
  fprintf(2, "  randfile check FILE SIZE SEED\n");
  fprintf(2, "  randfile corrupt FILE OFFSET\n");
}

static int

parse_u64(const *s, uint64 *result)
{
    uint64 value = 0;
    uint64 max = ~(uint64)0;

    if (s == 0 || *s == '\0')
        return -1;

    for (; *s != '\0'; s++){
        if (*s < '0' || *s >'9')
            return -1;

        uint64 digit = *s - '0';

        if (value > (max - digit) / 10)
            return -1;

        value = value * 10 + digit;
    }

    *result = value;
    return 0;


}

