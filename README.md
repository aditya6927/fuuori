# Fuuori

A Linux-based code execution system for untrusted C++23 programs.

## Overview

Fuuori is an exploration of building a secure code execution platform. It aims to compile and execute untrusted C++ programs inside restricted Linux environments while maintaining control over the host system.

## Project Status

Early development.

The initial project architecture, requirements, threat model, and architectural decisions are documented. The first C++ specification CLI lab is implemented, with configuration parsing, validation, and JSON output.

Sandbox isolation and the end-to-end execution pipeline are not implemented yet.

## Technology Stack

- Go — Control Plane and Worker Agent
- C++23 — Execution and Sandbox Components
- PostgreSQL — Durable job state
- Linux — Execution and isolation environment

## Design

Fuuori separates job coordination from untrusted code execution. The planned isolation mechanisms include Linux namespaces, cgroups v2, and seccomp.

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

The current C++ specification CLI lab is located at `sandbox/labs/spec_cli`.

### Build

From the repository root:

```bash
cmake -S sandbox/labs/spec_cli -B build/spec_cli \
  -DCMAKE_BUILD_TYPE=Debug

cmake --build build/spec_cli
```

### Test

```bash
ctest --test-dir build/spec_cli --output-on-failure
```

### Run

```bash
./build/spec_cli/fuuori-spec \
  --config sandbox/labs/spec_cli/examples/valid.conf
```

### Build and test with sanitizers

```bash
cmake -S sandbox/labs/spec_cli -B build/spec_cli-sanitized \
  -DCMAKE_BUILD_TYPE=Debug \
  -DFUUORI_ENABLE_SANITIZERS=ON

cmake --build build/spec_cli-sanitized
ctest --test-dir build/spec_cli-sanitized --output-on-failure
```