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

parse_u64(const char *s, uint64 *result)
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

struct generator {
  uint64 state;
  uint64 word;
  int bytes_left;
};

static void
generator_init(struct generator *gen, uint64 seed)
{
  gen->state = seed;
  gen->word = 0;
  gen->bytes_left = 0;
}

static uchar
generator_next_byte(struct generator *gen)
{
  uchar result;

  if (gen->bytes_left == 0) {
    gen->state =
        gen->state * 6364136223846793005ULL
        + 1442695040888963407ULL;

    gen->word = gen->state;
    gen->bytes_left = 8;
  }

  result = gen->word & 0xff;
  gen->word >>= 8;
  gen->bytes_left--;

  return result;
}

static void
generator_fill(struct generator *gen, uchar *dst, uint n)
{
  for (uint i = 0; i < n; i++)
    dst[i] = generator_next_byte(gen);
}

static int
create_file(const char *name, uint64 size, uint64 seed)
{
  int fd;
  struct generator gen;
  uint64 offset = 0;

  fd = open(name, O_CREATE | O_WRONLY | O_TRUNC);
  if (fd < 0) {
    fprintf(2, "randfile: cannot create %s\n", name);
    return 1;
  }

  generator_init(&gen, seed);

  while (offset < size) {
    uint64 remaining = size - offset;
    uint chunk;

    if (remaining > CHUNK_SIZE)
      chunk = CHUNK_SIZE;
    else
      chunk = (uint)remaining;

    generator_fill(&gen, buffer, chunk);

    int written = write(fd, buffer, chunk);

    if (written < 0) {
      fprintf(2,
              "randfile: write error at offset %lu\n",
              offset);
      close(fd);
      return 1;
    }

    if (written != chunk) {
      fprintf(2,
              "randfile: short write at offset %lu: "
              "expected %u bytes, wrote %d\n",
              offset, chunk, written);
      close(fd);
      return 1;
    }

    offset += chunk;
  }

  if (close(fd) < 0) {
    fprintf(2, "randfile: cannot close %s\n", name);
    return 1;
  }

  printf("randfile: created %s, size %lu, seed %lu\n",
         name, size, seed);

  return 0;
}

int
main(int argc, char **argv)
{
  uint64 size;
  uint64 seed;

  if (argc < 2) {
    usage();
    return 1;
  }

  if (strcmp(argv[1], "create") == 0) {
    if (argc != 5) {
      usage();
      return 1;
    }

    if (parse_u64(argv[3], &size) < 0) {
      fprintf(2, "randfile: invalid size: %s\n", argv[3]);
      return 1;
    }

    if (parse_u64(argv[4], &seed) < 0) {
      fprintf(2, "randfile: invalid seed: %s\n", argv[4]);
      return 1;
    }

    return create_file(argv[2], size, seed);
  }

  fprintf(2, "randfile: mode is not implemented yet: %s\n",
          argv[1]);
  usage();
  return 1;
}
