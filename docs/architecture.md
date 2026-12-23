## Overview and Architectural Style
- **Two-Plane Split:** Fuuori separtes Control Plane from the Execution Plane, so that untrusted code never touches databases, API secrets, or scheduling logic

- **Modular Monolith First:** The Control Plane starts as one deployable binary (holding the API, scheduler and worker registry in separate internal packages) rather than separate microservices, and will only split if real bottlenecks demand it

## High Level System Diagram
```mermaid
flowchart TD
    Client["Developer / Client"]

    subgraph CP ["Control Plane (Trusted)"]
        API["Go Control Plane<br/>API · Scheduler · Worker Registry"]
        DB[("PostgreSQL<br/>jobs · job_attempts · workers · api_keys")]
        API <-->|"Short SQL txns<br/>FOR UPDATE SKIP LOCKED"| DB
    end

    Client -->|"HTTP / JSON API<br/>Submit & Inspect"| API

    subgraph W1 ["Linux Worker Host A"]
        AgentA["Go Worker Agent<br/>(Unprivileged)"]
        SupA["Host Sandbox Supervisor<br/>(C++ / Linux)"]

        subgraph SandA ["Isolated Attempt (Untrusted)"]
            CompileA["Stage 1: Compile Sandbox<br/>RO toolchain + bounded workspace"]
            RuntimeA["Stage 2: Runtime Sandbox<br/>Fresh env + compiled binary only"]
            CompileA -->|"Extract binary artifact"| RuntimeA
        end

        AgentA <-->|"Narrow IPC / structured protocol"| SupA
        SupA -->|"Create, limit, monitor & cleanup<br/>(namespaces · cgroups v2 · seccomp)"| SandA
    end

    subgraph W2 ["Linux Worker Host B"]
        AgentB["Go Worker Agent<br/>(Unprivileged)"]
        SupB["Host Sandbox Supervisor<br/>(C++ / Linux)"]
        AgentB <--> SupB
    end

    AgentA <-->|"Authenticated Worker API (TLS)<br/>claim · heartbeat · result"| API
    AgentB <-->|"Authenticated Worker API (TLS)<br/>claim · heartbeat · result"| API
```

## Component Responsibilities
| Component | Language / Tech | Owns (Responsibilities) | Explicitly Does NOT Own |
| --- | --- | --- | --- |
| **Control Plane** | Go | HTTP API, request validation, auth, job/attempt state machine, scheduling, worker registry, leases, fencing verification | Compiling or running user code; creating Linux sandboxes |
| **Database** | PostgreSQL | Durable storage for `jobs`, `job_attempts`, `workers`, `api_keys`; transactional job claiming (`FOR UPDATE SKIP LOCKED`) | Direct connections from remote workers in production |
| **Worker Agent** | Go | Registering with Control Plane, claiming attempts, sending heartbeats to renew leases, passing jobs to the local sandbox supervisor, reporting results | Running as `root`; executing raw shell strings; owning kernel cleanup after its own crash |
| **Host Sandbox Supervisor & Executor** | C++ / Linux | Spawning processes via explicit `execve` (no shell), piping stdin/stdout/stderr, wall-clock deadlines, namespaces, mounts, cgroups v2, seccomp, resource accounting, and cgroup cleanup | Network/HTTP APIs, database credentials, retry scheduling

## Data Flow and Key Boundaries
Execution Lifecycle:
1. The Go API logs a new job in the database
2. An execution attempt is created
3. The worker attempting the job is given a time-limited liease
4. Worker sends the code to sandboxed environment
5. If compilation succeds the executable binary is moved to a new sandboxed environment
6. Binary runs with limited access to memory, CPU, disk storage, output size, and limited number of processes and wall-clock time
7. A trusted C++ supervisor observes environment and captures the stdout, stderr, exit code, and resource usage
8. The result is sent back to the Control Plane by the latest assigned worker, and saves it to the database
9. The user queries the API to view the results as or other system metrics

Two critical handoffs:
1. The Claiming & Result Handoff (Control Plane ↔ Worker)
    - The Control Plane uses short database transactions (FOR UPDATE SKIP LOCKED) to claim a job and commits the claim before the worker begins compiling
    - Each new attempt gets a strictly increasing fencing token and a time-limited lease checked against PostgreSQL's clock
    - Execution is at-least-once, and only the current valid attempt can write the authoritative result—stale worker results are rejected

2. The Worker ↔ C++ Executor Boundary
    - The worker passes a structured request (request ID, attempt ID, artifact path, explicit argv, bounded limits)
    - Output (stdout/stderr) is treated as raw binary bytes, sent over a dedicated result channel that untrusted user code cannot write to or corrupt

## Trust Boundaries
1. **Untrusted zone:** Incoming HTTP payloads, user C++ source code, the compiler while processing user code, and the compiled binary while running

2. **Constrained / Semi-Trusted zone:** Remote worker nodes

3. **Trusted zone:** Host Linux kernel, the narrow host-side sandbox supervisor, the Go Control Plane, and PostgreSQL

## Architectural Rules
1. **Database Ownership Rule:** Early local experiments may let local workers query Postgres while learning transactional claiming, but the target architecture keeps Postgres private to the Control Plane behind an authenticated internal worker API so DB credentials never live on worker hosts

2. **Privilege Boundary and Crash-Cleanup Rule:** Never run the API, database, or entire Go worker as root just to configure sandboxes. Privileged Linux setup will either use rootless user namespaces + delegated cgroups, or a tiny host-side supervisor that only accepts narrow, validated commands. Because a worker can die suddenly (SIGKILL), per-attempt cleanup must be owned outside the worker's process lifetime—using a host supervisor and a dedicated cgroup per attempt rather than relying on process groups or parent-death signals alone

3. **Two-Stage Separation Rule:** Treat the compiler as handling attacker-controlled input. Stage 1 mounts the compiler toolchain read-only with a bounded writable workspace and extracts only the compiled binary. Stage 2 launches that binary in a brand-new runtime environment with its own limits and security policy, with zero access to the compiler's workspace

## Deployment Topologies
1. **Phase 1 (local dev):** Single Ubuntu Linux environment, with all components running locally. Final cgroup delegation, mount behavior, and sandbox assumptions will be re-validated on a conventional Linux VM because WSL2 is not identical to a standalone Linux server

2. **Phase 2 (distributed deployment):** Static frontend hosting, Control Plane API on a Linux VM, PostgreSQL on a private network, and dedicated Linux Worker VMs making outbound TLS connections to the Control Plane. Untrusted code is never executed on the public API host

## Open Design Decisions
- Exact structured request/result IPC protocol between Go worker and C++ executor
- Rootless user namespaces vs privileged host-side sandbox helper
- Exact syscall allowlists for compiler vs runtime seccomp profiles
- Scheduling policy beyond basic FIFO claiming