# Fuuori

A Linux-based sandboxed code execution system
for untrusted C++23 programs.

## Overview

Fuuori is an exploration of building a secure code execution platform. It aims to compile and execute untrusted C++ programs inside restricted Linux environments while maintaining control over the
host system.

## Project Status

Early development. Initial architecture, requirements, threat model, and architectural decisions are documented.
Implementation is ongoing.

## Technology Stack

- Go — Control Plane and Worker Agent
- C++ — Linux Sandbox Supervisor
- PostgreSQL — Durable job state
- Linux — Execution and isolation environment

## Design

Fuuori separates job coordination from untrusted code execution. Its initial design uses Linux namespaces, cgroups v2, and seccomp.

See [Architecture](docs/architecture.md).

## Documentation

- [Project Charter](docs/project-charter.md)
- [Requirements](docs/requirements.md)
- [Architecture](docs/architecture.md)
- [Threat Model](docs/threat-model.md)
- [Research](docs/research.md)
- [Glossary](docs/glossary.md)
- [Architecture Decision Records](docs/adr/)

## Development

Build and test instructions will be added as
implementation progresses.