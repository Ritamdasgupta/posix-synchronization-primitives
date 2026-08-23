# POSIX Synchronization Primitives

Three C programs that exercise pthread synchronization through a bounded producer-consumer queue and reader-writer locks with different fairness policies.

> **Academic provenance:** Originally developed as undergraduate coursework for MTL458 Operating Systems at IIT Delhi under Prof. Ashutosh Rai. This repository was documented, tested, and published with the other course projects in August 2026 as a portfolio archive; its GitHub publication date is not the original implementation date.

## Implementations

### Bounded producer-consumer queue

`producer_consumer.c` coordinates one producer and one consumer over a 100-element circular buffer. A mutex protects queue state, while `not_full` and `not_empty` condition variables block each side without busy waiting.

The producer reads unsigned integers from `input-part1.txt` until the terminating `0`. The consumer records each value and the remaining queue state in `output-part1.txt`.

### Reader-preference lock

`reader_preference_rwlock.c` allows new readers to enter whenever no writer is active. Multiple readers can hold the lock concurrently, but a sustained stream of readers can delay a waiting writer.

### Writer-preference lock

`writer_preference_rwlock.c` blocks new readers as soon as a writer begins waiting. Existing readers finish, then a waiting writer can acquire exclusive access without starvation from newly arriving readers.

Both lock programs read `shared-file.txt`, append `Hello world!` for each writer, and record lock activity in their respective output files.

## Build and test

The project targets Linux or WSL and requires a C11 compiler, GNU Make, Bash, and pthreads.

```bash
make
make test
```

The smoke suite sends 250 items through the 100-slot queue to force full-buffer coordination. It also validates reader/writer counts, output formats, and exclusive writer updates for both lock policies.

## Run

Producer-consumer:

```bash
printf '3\n5\n2\n6\n0\n' > input-part1.txt
./build/producer-consumer
cat output-part1.txt
```

Reader-writer policies, using 5 reader threads and 2 writer threads:

```bash
printf 'Initial contents\n' > shared-file.txt
./build/reader-preference 5 2
./build/writer-preference 5 2
```

## Repository layout

- `producer_consumer.c`: bounded circular-buffer implementation
- `reader_preference_rwlock.c`: reader-preference policy
- `writer_preference_rwlock.c`: writer-preference policy
- `tests/smoke_test.sh`: end-to-end concurrency checks
- `Makefile`: reproducible build and test commands

## Background

Developed for the synchronization assignment in the MTL458 Operating Systems course at IIT Delhi. The original [assignment specification](assignment-specification.pdf) is included with permission.