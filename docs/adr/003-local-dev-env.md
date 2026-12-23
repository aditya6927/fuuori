## Context
Development starts on a Windows machine, while Fuuori targets Linux-specific kernel features (POSIX syscalls, namespaces, cgroups v2, seccomp)

## Decision
Develop inside the existing Ubuntu on WSL2 distribution, storing all repository and build files inside the native Linux filesystem (`~/fuuori`) rather than `/mnt/c/...`

## Alternatives Considered
- Developing under `/mnt/c/...`: Severe filesystem performance penalties and Linux file-permission quirks when using Linux compilers/CMake

- Immediate cloud VMs from day one: Unnecessary cost and friction while learning basic C++, POSIX syscalls, and local process supervision

## Consequences
Fast, convenient Linux dev workflow for early milestones. Important constraint: WSL2 runs a managed Microsoft VM kernel whose cgroup delegation, mount behavior, and systemd/privilege semantics are not identical to a standard Linux server—so all final cgroup, privilege-boundary, and security claims must be re-tested and validated on a conventional Linux VM or dedicated Linux host