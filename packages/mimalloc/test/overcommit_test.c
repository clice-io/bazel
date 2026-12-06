#include <mimalloc.h>

#ifdef __linux__
#include <stdio.h>
#include <sys/sysinfo.h>

static int overcommit_mode(void) {
  FILE* f = fopen("/proc/sys/vm/overcommit_memory", "r");
  if (!f) return -1;
  int c = fgetc(f);
  fclose(f);
  return c - '0';
}

/* Under default Linux heuristic overcommit (overcommit_memory=0), a direct-OS
   allocation larger than RAM + swap fails up front with NULL instead of
   succeeding via MAP_NORESERVE and faulting pages until OOM kill (patches/0002). */
int main(void) {
  void* small = mi_malloc(64 * 1024);
  if (!small) return 2;
  mi_free(small);

  if (overcommit_mode() != 0) return 0;

  struct sysinfo info;
  if (sysinfo(&info) != 0) return 0;
  size_t total = ((size_t)info.totalram + (size_t)info.totalswap) * (size_t)info.mem_unit;
  size_t huge = total * 2;
  if (huge < ((size_t)64 << 30)) huge = ((size_t)64 << 30);

  void* p = mi_malloc(huge);
  if (p != NULL) {
    mi_free(p);
    fprintf(stderr, "unexpectedly allocated %zu GiB under overcommit_memory=0\n", huge >> 30);
    return 1;
  }
  printf("ok: mi_malloc(%zu GiB) returned NULL up front\n", huge >> 30);
  return 0;
}
#else
int main(void) { return 0; }
#endif
