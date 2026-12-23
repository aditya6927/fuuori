## Assets
- Host Linux kernel and host filesystem

- Secrets and credentials (API keys, worker auth tokens, PostgreSQL credentials)

- Control plane, PostgreSQL database, and worker nodes

- Other tenants' source code, inputs, and execution results

- Compute resources (CPU, RAM, disk space, process table, network bandwidth)

## Attacker Model
A user who can send arbitrary HTTP API requests and submit malicious C++ source code and stdin designed to crash, escape, exhaust, or spy on the worker host during either compilation or execution

## Trust Assumptions
- The host Linux kernel enforces namespaces, cgroups v2, capabilities, and seccomp as documented
- The Go control plane, PostgreSQL, and the narrow host-side sandbox supervisor are trusted code
- Everything coming from the user—API payloads, C++ source, the compiler while compiling user source, and the compiled binary—is untrusted

## Threat Matrix

| Threat Category | Attack Example | Planned RunForge Mitigation |
| --- | --- | --- |
| **Resource exhaustion** | Infinite loop (`while(true){}`), allocating 10 GB RAM, fork bomb (`fork()` in a loop), printing gigabytes to stdout, filling `/tmp` | cgroup v2 hard caps (`cpu.max`, `memory.max`, `memory.oom.group`, `pids.max`), supervisor monotonic wall-clock deadline, bounded output capture with continuous draining, bounded writable workspace and file-size limits |
| **Compiler abuse** | C++ template/macro explosion, `#include </dev/random>`, triggering compiler bugs | Separate restricted compile stage with its own resource limits, read-only toolchain mount, and dedicated compiler seccomp policy |
| **Filesystem & secret theft** | Reading `/etc/shadow`, host home directory, `/proc`, worker environment variables, or DB credentials | Mount namespace + `pivot_root()` into minimal read-only rootfs, restricted `/proc`, closed inherited file descriptors, zero host secrets passed to sandbox, PostgreSQL kept private to control plane |
| **Network abuse** | Calling external servers (botnet/exfiltration), scanning internal cloud metadata or PostgreSQL port | Isolated network namespace denying host and external network access by default, reinforced by syscall filtering |
| **Privilege escalation & kernel surface** | Abusing root permissions, SUID binaries, or obscure/buggy Linux syscalls | Never run API/worker/sandboxed code as root; run untrusted code as unprivileged UID, drop capabilities, set `no_new_privs`, apply strict separate seccomp allowlists for compile and runtime |
| **Orphaned processes & stale state** | Worker crashes (`SIGKILL`) leaving malicious descendants running; slow/frozen worker overwrites a newer attempt's result | Host-side supervisor owning per-attempt cgroups (not relying on process groups or `PR_SET_PDEATHSIG` alone) for guaranteed cleanup/reconciliation; monotonic fencing tokens checked by PostgreSQL

## Out-of-Scope Threats
- Physical access to the server hardware or a compromised host administrator

- Volumetric network DDoS attacks at the ISP/cloud edge

- Unrestricted public internet submissions from anonymous hostile users (until stronger isolation and external security review exist)

## Residual Risks
- **Shared-kernel vulnerabilities:** Because v1 shares the host Linux kernel across attempts, a Linux kernel zero-day vulnerability could still allow sandbox escape—unlike a hardware-virtualized Firecracker microVM

- **Hardware side-channels:** Shared CPUs and caches can still leak timing information (e.g., Spectre-class issues)

- **Finite testing:** Passing your adversarial test suite proves those specific attacks were blocked—it is not proof that the sandbox is unbreakable