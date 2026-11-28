#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

#define PTE_A (1UL << 6)
#define PTE_D (1UL << 7)

char buf[4096];

int
main(int argc, char *argv[])
{
  memset(buf, 1, sizeof(buf));

  if (clearflags(buf, sizeof(buf), PTE_A | PTE_D) < 0) {
    fprintf(2, "clear_page_flags: system call failed\n");
    exit(1);
  }

  exit(0);
}
