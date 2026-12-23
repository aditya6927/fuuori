## Context
Fuuori needs two very different kinds of software: (a) a concurrent HTTP API, database-backed scheduler, and distributed worker coordinator, and (b) a low-level Linux process supervisor manipulating `fork()`, `execve()`, file descriptors, namespaces, cgroups, and seccomp

## Decision
Using Go for the Control Plane and Worker Agent, and C++ for the Execution Plane (`fuuori-exec`/sandbox supervisor). They communicate across an explicit, binary-safe structured protocol—never by passing shell strings

## Alternatives Considered
- All Go: Go's runtime is always multithreaded (goroutine scheduler + GC). Calling raw `fork()`, manipulating Linux namespaces (`unshare`/`clone`), and installing tight seccomp filters safely from a multithreaded Go process is notoriously tricky and error-prone

- All C++: Writing HTTP APIs, JSON validation, PostgreSQL connection pooling, and concurrent distributed RPCs in C++ is much slower to develop and introduces unnecessary memory-safety risk in the internet-facing API layer

## Consequences
Clean separation of concerns and right tool for each job—at the cost of maintaining two build toolchains (Go + CMake/C++) and a strict, versioned protocol boundary between them