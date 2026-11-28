#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

#define PAGE_SIZE 4096

static int global_value;

static void
report(char *name, void *buf, uint64 len)
{
  int accessed = checkPageFlags(buf, len, PAGEFLAG_A);
  int dirty = checkPageFlags(buf, len, PAGEFLAG_D);
  int either = checkPageFlags(buf, len, PAGEFLAG_A | PAGEFLAG_D);

  printf("%s: A=%d D=%d AD=%d\n", name, accessed, dirty, either);
}

int
main(void)
{
  volatile int stack_value = 7;
  char *allocation = malloc(3 * PAGE_SIZE);
  char *buf;
  uint64 len = 2000;
  volatile unsigned char value;

  if (allocation == 0) {
    fprintf(2, "pageflagtest: malloc failed\n");
    exit(1);
  }

  buf = allocation + 3000;

  printf("invalid flags: %d\n",
         checkPageFlags(buf, len, PAGEFLAG_A | 1));

  report("heap before", buf, len);
  value = buf[0];
  report("heap after read", buf, len);
  buf[len - 1] = value + 1;
  report("heap after write", buf, len);

  report("global before", &global_value, sizeof(global_value));
  value = global_value;
  report("global after read", &global_value, sizeof(global_value));
  global_value = value + 1;
  report("global after write", &global_value, sizeof(global_value));

  report("stack", (void *)&stack_value, sizeof(stack_value));

  free(allocation);
  exit(0);
}
