## Context
Fuuori needs durable job persistence and safe concurrent job claiming by multiple workers so jobs survive crashes and two workers never claim the same queued attempt simultaneously

## Decision
Using PostgreSQL (which is already required for durable `jobs`, `job_attempts`, and `workers` tables) as the initial job queue using short transactions and `SELECT ... FOR UPDATE SKIP LOCKED`, with leases and monotonic fencing tokens

## Alternatives Considered
Redis / Sidekiq (like Judge0) or RabbitMQ / Kafka: Adds an extra service to operate, configure, secure, and monitor. Worse, splitting state between PostgreSQL and a separate broker creates dual-write bugs

## Consequences
Fewer moving parts and rock-solid atomic transactions between job state and queue claiming. Trade-off: PostgreSQL polling/claiming has a lower raw message-per-second ceiling than Kafka/Redis, which is completely fine for v1; we will only introduce a dedicated broker later if M13 benchmarks actually prove PostgreSQL is the bottleneck