# 0001-macos-reuse-counts-in-footprint.patch

On macOS mimalloc 2 hands the pages of a segment it keeps back to the kernel
with `MADV_FREE_REUSABLE`, which takes them out of the process's footprint,
and in a release build leaves them committed: when it uses them again it
calls nothing, and the kernel, which counts a reusable page again only after
`MADV_FREE_REUSE`, leaves them out of the footprint while they are in use. A
program that holds 1 GiB this way shows about half of it (test/footprint_test.c),
as libmalloc's reuse does; a program that sizes its work by its footprint
(clice's worker scheduler) takes on too much. The patch has the decommit ask
for a recommit, as debug builds already do, and the recommit on macOS tell the
kernel `MADV_FREE_REUSE`, as mimalloc 3 does when it reuses memory.

# 0002-linux-direct-os-alloc-reserve.patch

On Linux with the default heuristic overcommit (`vm.overcommit_memory = 0`),
`unix_mmap` sets `MAP_NORESERVE` on every `mmap`, including direct-OS committed
allocations that bypass arenas (any single allocation larger than the arena
reserve, such as a multi-tens-of-GiB constexpr array in clang). `MAP_NORESERVE`
skips the kernel's `__vm_enough_memory` heuristic, so the `mmap` succeeds up
front and the caller then faults pages until the OOM killer shoots the process,
whereas glibc `malloc` omits `MAP_NORESERVE` and fails immediately with
`ENOMEM` at zero extra RSS. The patch keeps `MAP_NORESERVE` for arena
reservations (`mi_reserve_os_memory_ex`) and `PROT_NONE` mappings, and omits it
for direct-OS committed allocations.
