## Functional Requirements (FR)
- FR-01: Accept C++23 source-code submissions through an HTTP API
- FR-02: Validate incoming requests and enforce configured payload size limits
- FR-03: durably persist (surviving service restarts) accepted jobs before acknowledging successful submission
- FR-04: Allow clients to retrieve job status using a job identifier
- FR-05: Allow clients to retrieve completed job results
- FR-06: Maintain and expose the execution-attempt history of each job
- FR-07: Compile submitted C++23 source code inside a restricted environment
- FR-08: Execute the compiled artifact in a separate restricted environment
- FR-09: Launch compiler and executable processes without constructing shell command strings from user input
- FR-10: Classify execution outcomes using the following verdicts:

    | Verdict | Meaning |
    |---|---|
    | `OK` | Execution completed successfully |
    | `COMPILE_ERROR` | Compilation failed |
    | `RUNTIME_ERROR` | Program failed during execution |
    | `TIME_LIMIT` | Execution exceeded its time limit |
    | `MEMORY_LIMIT` | Execution exceeded its Memory limit |
    | `PROCESS_LIMIT` | Process limit exceeded |
    | `OUTPUT_LIMIT` | Output limit exceeded |
    | `STORAGE_LIMIT` | Storage limit exceeded |
    | `SYSCALL_VIOLATION` | Configured syscall policy violated |
    | `CANCELLED` | Job Execution was cancelled |
    | `INFRASTRUCTURE_ERROR` | RunForge encountered an infrastructure failure |

    For runtime failures, the result must include:
    - exit_code: process exit code, if available
    - signal: terminating signal, if applicable
    - termination_reason: reason the process terminated
    - stderr: captured standard error

- FR-11: Accept standard input while enforcing a configured size limit
- FR-12: Capture stdout and stderr independently, stdout and stderr must be handled as arbitrary bytes (binary-safe), not assumed to be UTF-8
- FR-13: Enforce configured output limits without allowing child processes to block indefinitely, When output exceeds the cap, the supervisor must keep draining/discarding excess bytes (so the child doesn't deadlock) and return a truncation indicator alongside the captured byte counts

## Non-Functional Requirements (NFR)
- NFR-01: Enforce execution deadlines using a monotonic clock in the trusted supervisor
- NFR-02: Enforce CPU, memory, and PID limits using Linux cgroups v2
- NFR-03: Enforce temporary storage and open-file-descriptor limits
- NFR-04:The runtime environment must receive only the compiled artifact and approved inputs, it must have no access to the compiler's writable workspace, toolchain, or host files
- NFR-05: Close unnecessary file descriptors across process boundaries
- NFR-06: Never pass API, database, or other control-plane secrets into compilation or runtime environments
- NFR-07: Clean up temporary directories, mounts, cgroups, and controlled processes after every attempt
- NFR-08: Support at-least-once execution semantics. Do not claim exactly-once execution
- NFR-09: Accept at most one authoritative result per logical job
- NFR-10: Use monotonically increasing fencing tokens to reject stale worker writes
- NFR-11: Prevent worker or supervisor failures from leaving submitted child processes running indefinitely or reconcile surviving cgroups on restart
- NFR-12: Collect separate timing measurements for:
    - Compile duration
    - Runtime duration
    - Queue wait time
    - Sandbox setup and teardown overhead
- NFR-13: Enforce rate/execution quotas on submissions and never write raw secrets or unbounded user source code to operational logs
- NFR-14: A clean checkout on a documented Linux environment must build and pass the automated test suite using only the documented README instructions