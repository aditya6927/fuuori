# Research: Judge0, Piston, gVisor, and Firecracker

## Judge0

### Problem solved
Open-source online API used by online judges, coding interview platforms, and educational sites, as it supports 60+ programming languages.

### Isolation approach
Isolate is a battle-tested C sandbox that uses Linux namespaces (PID, mount, network, IPC) and cgroups to restrict files, processes, CPU, time, and memory. It runs untrusted code inside numbered boxes as an unprivileged user. It shares the host Linux kernel.

### Process model
A classic asynchronous web-app architecture: the Ruby on Rails web server accepts HTTP requests (submissions) and writes them to PostgreSQL, then pushes job IDs into a Redis queue. Separate Sidekiq worker processes pull jobs from Redis and shell out to Isolate to compile and execute the code.

### Deployment assumptions
Primarily distributed as Docker Compose containers (API server, workers, PostgreSQL, Redis). Because Isolate needs to create namespaces and manipulate cgroups from inside the Docker container, the worker container typically requires `--privileged` mode on Linux with properly configuerd cgroups.

### Pros
- Fast startup.
- Easy REST API.

### Cons
- Running a privileged container widens the host attack surface if anything in the worker layer is compromised.
- Sharing the host kernel means a Linux kernel vulnerability could allow a sandbox escape.
- Redis + PostgreSQL adds extra moving parts for queuing.

---

## Piston

### Problem solved
A high-throughput, lightweight, multi-language code execution engine originally built for coding challenges, Discord bots, and web IDEs.

### Isolation approach
Like Judge0, Piston relies on Linux namespaces and cgroups (via its own native runner rather than IOI Isolate) inside a Docker Compose container. It enforces per-submission unprivileged UIDs, isolated Linux namespaces, no outgoing network, caps on process count (default 256), open files, stdout/stderr size, peak memory, and CPU/wall-clock timeouts, wiping temporary space after each run. It also shares the host Linux kernel.

### Process model
No external database or queue. A Node.js HTTP/WebSocket API sits right inside the container, manages locally installed runtime packages, and invokes Isolate directly to run separate compile and execution stages.

### Deployment assumptions
Designed to run as a self-hosted Docker container on a Linux host with cgroup v2 enabled (v1 disabled). It requires you to put your own load balancer or job queue in front of multiple Piston instances.

### Pros
- Easy to deploy.
- Faster.
- Clean separation of compile vs. run limits and verdict codes.

### Cons
- No built-in job history, retries, or distributed scheduling.
- If the container crashes mid-job, the job is lost.
- Relies on a shared host kernel and privileged sandbox setup inside Docker.

---

## gVisor

### Problem solved
Hardening Linux containers by adding a thick protective wall around standard containers, so running untrusted code from strangers (like in a coding platform or cloud function) is actually safe. Normal Docker containers share the exact same underlying Linux kernel as the host server. If a user submits malicious code that exploits a bug in that Linux kernel, they can break out of the container and take over your entire server. gVisor lets you run untrusted workloads (like multi-tenant cloud functions or untrusted code) without exposing the real host Linux kernel directly to attacker syscalls.

### Isolation approach
An application kernel (written in Go).

Normally, when untrusted code calls `open()` or `socket()`, that syscall goes straight into the host Linux kernel. With gVisor, a user-space component called **Sentry** intercepts almost every syscall from the untrusted program and implements Linux kernel behavior itself in memory-safe Go. The Sentry itself is heavily locked down with seccomp and only makes a small number of syscalls to the real host kernel. File I/O is split off to a separate proxy process called the **Gofer**.

### Process model
Runs as an OCI-compatible container runtime (`runsc`), a drop-in replacement for Docker's `runc`. Each sandbox gets its own Sentry process acting as a private mini-kernel for all processes inside that sandbox, plus a Gofer process for filesystem access.

### Deployment assumptions
Runs on standard Linux hosts. It does not strictly require hardware virtualization (KVM), because it can intercept syscalls through Linux mechanisms like systrap (it may optionally use KVM). This makes it work inside nested cloud VMs where KVM isn't available.

### Pros
- Shrinks the host kernel attack surface without needing full virtual machines.
- Faster startup and lower memory overhead than traditional VMs.
- Works where KVM is unavailable.

### Cons
- Syscall-heavy workloads (lots of file I/O or tiny syscalls, like compiling large C++ projects) suffer noticeable performance overhead because intercepting and emulating syscalls in user space is slower than native Linux.
- Not 100% of obscure Linux syscalls are implemented.

Created by Google; used in Google Cloud Run and GKE Sandbox.

---

## Firecracker (and its jailer)

### Problem solved
Running completely untrusted, multi-tenant code at massive cloud scale with hardware-enforced isolation and sub-second startup times.

### Isolation approach
Lightweight microVMs using Linux KVM (Kernel-based Virtual Machine—hardware CPU virtualization). Every microVM boots its own isolated guest Linux kernel and tiny root filesystem. Even if malicious code finds a zero-day bug and completely takes over the Linux kernel inside the sandbox, it only owns a disposable guest kernel—not the host machine.

**The jailer:** Firecracker itself is a minimal Rust process (the Virtual Machine Monitor / VMM) that emulates only a handful of virtual devices (block, net, serial, vsock) to keep its own code tiny. You shouldn't execute the Firecracker binary directly in production because it lacks host-level containment on its own. You launch it through the jailer helper binary, which wraps each Firecracker process in its own chroot, drops root privileges to a unique UID/GID, puts it in namespaces and cgroups, and applies strict seccomp filters before starting the VM. Even if someone escaped the guest VM into the Firecracker process, they are still trapped inside the jailer.

### Process model
One dedicated Firecracker host process per microVM, controlled by the host over a Unix domain socket REST API. Inside each microVM runs a full (minimal) guest Linux OS and your agent/executor.

### Deployment assumptions
Requires bare-metal Linux or cloud instances with nested hardware virtualization (`/dev/kvm`) enabled. You must build and maintain guest kernel images, rootfs disk images, and virtual networking (TAP devices).

### Pros
- Multi-layered "security onion" used in production (hardware virtualization + separate kernel + minimal Rust VMM + jailer).
- Boots in ~125 ms with small memory footprint (~5 MiB VMM overhead) compared to traditional VMs.

### Cons
- Higher operational complexity (managing guest kernels, VM snapshots, block devices, vsock/TAP networking).
- Requires `/dev/kvm`, which cheap cloud VMs and basic WSL setups often lack or restrict.
- Higher per-sandbox memory footprint than plain namespaces/cgroups.

Created by AWS to power AWS Lambda and Fargate.

---

## Side-by-Side Comparison

| System | Category | Isolation Boundary | Queue / State | Needs KVM? | Lesson for Fuuori |
| --- | --- | --- | --- | --- | --- |
| **Judge0** | Code execution platform | Shared host kernel (`isolate`: namespaces + cgroups) | PostgreSQL + Redis + Sidekiq | No | Separating API, durable DB, and workers scales cleanly—but avoid running the whole worker container as `--privileged`. |
| **Piston** | Code execution engine | Shared host kernel (`isolate`: namespaces + cgroups + UID) | None (stateless API) | No | Clean separation of compile vs. run limits and clear execution verdicts; shows why you need a Control Plane if you want durability/retries. |
| **gVisor** | Application-kernel sandbox | User-space Go kernel (`Sentry`) intercepting syscalls | N/A (runtime layer) | Optional | Shrinks kernel attack surface without KVM, at the cost of syscall/IO overhead (noticeable during compilation). |
| **Firecracker** | MicroVM VMM + Jailer | Hardware virtualization (KVM) + separate guest kernel + jailer | N/A (runtime layer) | **Yes** | Shared-kernel sandboxes are *not* equal to microVMs; the **jailer** pattern shows how to keep privileged setup tiny and drop privileges before running untrusted workloads. |

---

## V1 Direction for Fuuori

V1 of Fuuori uses a shared-kernel Linux sandbox (namespaces + cgroups v2 + seccomp + privilege dropping)—similar in spirit to Isolate, except I am building the supervisor myself in C++ to deeply learn Linux internals, avoiding `--privileged` containers, and pairing it with a PostgreSQL-backed Go control plane (no Redis initially).

**Limitation:** Because V1 shares the host kernel, it is not equivalent to Firecracker.
