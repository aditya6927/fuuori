# Mental Model and Core Vocabulary

## The Two Parts of Fuuori

Fuuori is divided into two parts:

1. **Control plane:** Accepts requests from the user, logs them in the database, and assigns a worker to execute the request.
2. **Execution plane:** Creates a small, sandboxed Linux environment for code execution, reports the result back, and destroys the environment.

## The 9-Step Request Lifecycle

1. **Validate and record:** The Go API receives the source code and checks for anomalies, logging a new job in the database otherwise.
2. **Schedule an attempt:** Creates an execution attempt.
3. **Acquire a lease:** Gives the worker attempting that job a time-limited lease, for example, attempt 1.
4. **Restricted compile stage:** The worker sends the code to the sandboxed environment. The compiler is treated with caution at this stage, as a malicious file can exploit compiler bugs or take up all the RAM during compilation.
5. **Fresh runtime stage:** After compilation succeeds, the resulting binary executable is moved to a new locked room. The runtime is isolated from the compiler.
6. **Enforced execution:** The binary runs with limited CPU, memory, number of processes, wall-clock time, disk storage, and output size.
7. **Supervisor and measure:** A trusted supervisor watches the locked room, capturing stdout, stderr, exit code (or crash signal), and exact resource usage.
8. **Commit authoritative result:** The worker sends the result back to the control plane, which verifies whether the worker is still the owner of the job and saves the result in the database.
9. **Inspect:** The user queries the API to view the results, such as `OK`, `TIME_LIMIT`, `MEMORY_LIMIT`, or other system metrics.

---

## Execution Plane: Core Vocabulary

### 1. Program and Process

A program is a passive file sitting on disk. When the Linux kernel loads it into memory and starts executing it, it becomes a process.

Every process is given a unique process ID (PID), its own memory space, and a parent process ID (PPID).

### 2. Kernel and System Calls (Syscalls)

The kernel is the software that has direct control over RAM, CPU, disk, and network.

Normal programs run in restricted "user space." For example, a C++ program that wants to print text, read a file, allocate memory, or start another process cannot do so directly. It asks the kernel through a syscall.

### 3. Namespace

A Linux namespace puts blinders on its process so that the process only sees its own private world.

- A PID namespace makes the untrusted program think it is PID 1 and the only process on the machine.
- A mount namespace gives it its own tiny, fake filesystem so it can't see `/home` or `/etc/shadow`.
- A network namespace gives it an isolated network stack with no internet or access to your database.
- Basically, it restricts what the process sees.

### 4. Cgroup (Control Group)

The process can still burn up CPU or RAM. A cgroup is a kernel feature that groups processes and puts hard caps on the hardware resources those processes can use while tracking their exact usage.

### 5. Seccomp (Secure Computing)

A program can still ask the kernel for hundreds of different syscalls; some may contain security bugs. Seccomp attaches a filter to the process, allowing only allowed syscalls. A forbidden syscall is killed immediately by the kernel.
Seccomp supports several filter actions, including returning errors, delivering signals and terminating processes

---

## Control Plane: Core Vocabulary

### 1. Lease

The control plane assigns the worker a lease: temporary ownership of the job with an expiration timestamp, after which the job will be passed to another worker in case the current worker freezes or crashes.

### 2. Fencing Token

In certain cases, the worker may not crash but may freeze long enough for its lease to expire. The job is then passed to another worker, and the original worker may wake up, leaving two workers doing the same job.

A fencing token prevents stale writes to the database in such cases. Just when the lease is issued to the worker, a strictly increasing number is also attached to it. Since the expired but awakened worker will send a lower token, its write won't be written to the database and will be rejected.

### 3. Idempotency

An operation is idempotent if doing it multiple times has the same effect as doing it just one time.

Since networks drop packets and workers retry requests, Fuuori's API and result-acceptance logic must be idempotent so a retried message does not duplicate or corrupt jobs.
