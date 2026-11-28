#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

#define PAGE_SIZE 4096
#define HEAP_PAGES 3
#define FLAG_A (1UL << 6)
#define FLAG_D (1UL << 7)

static volatile int global_value = 7;
static volatile int global_array[128] = {19};

static void
show_table(char *stage)
{
  printf("\n=== %s ===\n", stage);
  vmprint();
}

static void
show_flags(char *name, void *buf, uint64 len)
{
  int accessed = checkPageFlags(buf, len, FLAG_A);
  int dirty = checkPageFlags(buf, len, FLAG_D);

  printf("%s %p: A=%d D=%d\n", name, buf, accessed, dirty);
}

static int
clear_region(char *name, void *buf, int len)
{
  if (clearflags(buf, len, FLAG_A | FLAG_D) < 0) {
    fprintf(2, "clearflags: %s failed\n", name);
    return -1;
  }
  return 0;
}

static void
show_all_flags(volatile int *stack_value, volatile int *stack_array,
               unsigned char *heap_array)
{
  show_flags("global value", (void *)&global_value, sizeof(global_value));
  show_flags("global array", (void *)global_array, sizeof(global_array));
  show_flags("stack value", (void *)stack_value, sizeof(*stack_value));
  show_flags("stack array", (void *)stack_array, 128 * sizeof(int));
  show_flags("heap array", heap_array, HEAP_PAGES * PAGE_SIZE);
}

int
main(void)
{
  volatile int stack_value = 11;
  volatile int stack_array[128] = {23};
  unsigned char *allocation;
  unsigned char *heap_array;
  int sum;

  show_table("startup");

  allocation = malloc((HEAP_PAGES + 1) * PAGE_SIZE);
  if (allocation == 0) {
    fprintf(2, "clearflags: malloc failed\n");
    exit(1);
  }

  heap_array = (unsigned char *)(((uint64)allocation + PAGE_SIZE - 1) &
                                 ~((uint64)PAGE_SIZE - 1));
  for (int page = 0; page < HEAP_PAGES; page++)
    heap_array[page * PAGE_SIZE + 17] = page + 1;

  show_table("after allocation");
  show_all_flags(&stack_value, stack_array, heap_array);

  printf("\n=== after clearing A/D ===\n");
  if (clear_region("global value", (void *)&global_value,
                   sizeof(global_value)) < 0 ||
      clear_region("global array", (void *)global_array,
                   sizeof(global_array)) < 0 ||
      clear_region("heap array", heap_array,
                   HEAP_PAGES * PAGE_SIZE) < 0 ||
      clear_region("stack array", (void *)stack_array,
                   sizeof(stack_array)) < 0 ||
      clear_region("stack value", (void *)&stack_value,
                   sizeof(stack_value)) < 0) {
    free(allocation);
    exit(1);
  }
  vmprint();
  show_all_flags(&stack_value, stack_array, heap_array);

  sum = global_value;
  sum += global_array[0];
  sum += stack_value;
  sum += stack_array[0];
  for (int page = 0; page < HEAP_PAGES; page++)
    sum += heap_array[page * PAGE_SIZE + 17];

  show_table("after reading");
  printf("read sum: %d\n", sum);
  show_all_flags(&stack_value, stack_array, heap_array);

  global_value++;
  global_array[0]++;
  stack_value++;
  stack_array[0]++;
  for (int page = 0; page < HEAP_PAGES; page++)
    heap_array[page * PAGE_SIZE + 17]++;

  show_table("after writing");
  show_all_flags(&stack_value, stack_array, heap_array);

  free(allocation);
  show_table("after free");

  exit(0);
}
