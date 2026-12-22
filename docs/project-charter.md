# Problem Statement

How do we execute potentially hostile programs while maintaining control over the machine that executes them?

Fuuori aims to solve the problem of executing untrusted, user-submitted code on computing infrastructure without allowing that code to take control of the infrastructure, consume unlimited resources, or interfere with other workloads.

Executing untrusted, user-submitted code on shared computing infrastructure introduces significant security, resource-management, and reliability challenges.

A submitted program may consume excessive CPU or memory, create large numbers of processes, or access unauthorized files. Simply compiling and executing submitted code directly on a host exposes the infrastructure to potentially harmful workloads.

## Target Users

- Myself, as the initial tester.
- Eventually, authenticated developers.

## In Scope for v1

- Single language: C++23 on Linux.
- Separate compilation and runtime stages with enforced resource limits.
- Durable job lifecycle with leases, retries, and fencing.
- Start locally on one host, then expand to independent Linux worker machines.

## Out of Scope for v1

- Multi-language support initially.
- Kubernetes, Kafka, or RabbitMQ, unless measurements prove a need.
- Custom hypervisor.
- OAuth, complex user accounts, or collaborative IDE features.
- Unrestricted public execution of arbitrary internet code.

A shared-kernel sandbox is not equivalent to a Firecracker microVM. Passing a test suite does not provide mathematical proof that a sandbox is unbreakable, and running two workers on one laptop does not prove multi-machine reliability.

