## 2026-12-25 — Environment Baseline

- **Repo Path:** `/home/aditya_bhardwaj/fuuori`
- **OS:** Ubuntu 26.04.1 LTS
- **Kernel:** `6.18.33.2-microsoft-standard-WSL2`
- **C++ Toolchain:**
  - `g++`: 15.2.0 (`Ubuntu 15.2.0-16ubuntu1`)
  - `cmake`: 4.2.3
  - `ninja`: 1.13.2
  - `gdb`: 17.1
  - `strace`: 6.19
- **Go Toolchain:** `go1.26.8 linux/amd64`
- **cgroups:** `cgroup2fs` (unified cgroups v2 active)
- **Available Controllers:** `cpuset`, `cpu`, `io`, `memory`, `hugetlb`, `pids`, `rdma`

## 2026-12-28
add config (ExecutionSpec), and unit tests
add validator + tests on boundary

## 2026-12-29
CliError, CliOptions, and parsing, cli tests passed
-` R"(...)”` is a C++ raw string literal. It lets you write backslashes and quotes without C++ interpreting them as escape sequences

- `<span>`: a view over contiguous data, A span lets a function access a sequence of elements without owning or copying them

## 2026-12-30
cli built, tested
Used `strace` to inspect file and system-call behaviour.
- **File descriptor allocation:** `valid.conf` was opened as FD 3.
Linux generally assigns the lowest available file descriptor. FDs 0, 1, and 2 are conventionally stdin, stdout, and stderr.

- **O_CLOEXEC:** Observed on shared-library file descriptors.
This flag causes the descriptor to close automatically when a successful `execve()` replaces the process image.

- **stdout vs stderr:** Observed different write behaviour.
stdout was attached to a terminal and appeared line-buffered, while stderr writes appeared immediately.

- **Sanitizer runtime:** Observed `write(5, ...)` calls.
These appeared to originate from the sanitizer runtime; investigate further if their exact purpose becomes relevant.

cpp:
- `gcount()` tells you how many bytes were actually read. this is better than `std::ostringstream` as, `std::ostringstream buffer; buffer << file.rdbuf();` reads the entire file into memory before you get a chance to check its size.

- Opening with `std::ios::binary` makes the byte limit precise, avoiding text-mode newline translation on platforms where that applies

- rejected invalid utf8 in source_path 