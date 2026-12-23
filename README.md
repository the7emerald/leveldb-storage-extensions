# LevelDB Storage Extensions

A C++ storage engine project for **COP290: Design Practices**, Assignment 3 at
IIT Delhi. Built on Google's LevelDB, it adds range scans, range deletion, and
an explicit full-compaction operation while reusing the existing iterator,
write-ahead log, writer queue, and compaction machinery.

Coursework by **Harit Mangal and Suhani Bansal**.

The [24-page design report](doc/cop290-a3-design-report.pdf) explains the original
read/write paths, iterator behavior, compaction, the new APIs, synchronization
decisions, and the evaluation performed for the assignment.

## What we implemented

| C++ API | Behavior | Design approach |
| --- | --- | --- |
| `Scan(options, start, end, &result)` | Copies visible key/value pairs in `[start, end)` into a vector, ordered by the configured comparator. Supports `ReadOptions::snapshot`. | Reuses LevelDB's iterator and version/deletion filtering. |
| `DeleteRange(options, start, end)` | Deletes the currently visible keys in `[start, end)`. Equal or reversed bounds are a successful no-op. | Reserves a position in the writer queue, scans the range, and commits a batch of per-key tombstones through the WAL and memtable. |
| `ForceFullCompaction()` | Synchronously flushes/compacts the full key space and prints compaction counts, file counts, and byte totals to standard error. | Coordinates foreground operations with a condition variable and computes deltas from per-level compaction statistics. |

Both range operations use the database comparator. Range deletion materializes
keys and values before building its deletion batch; it does not introduce a new
range-tombstone format. Memory use and writer stalls can therefore grow with the
range size. `Scan` also materializes its full result; use `NewIterator` when a
streaming interface is preferable.

The synchronization changes include a writer-queue barrier that prevents batch
grouping across exclusive operations, and waits in `Get`, `Write`, `DeleteRange`,
and the public `Scan` entry point during forced compaction. Internal scan and
iterator helpers stay available to queued work so those waits do not create a
circular dependency. See the report for the design rationale and limitations.

## Build and test

Requirements: a C++17 compiler, CMake **3.22 or newer**, Git, and a build tool
such as Make. GoogleTest and Google Benchmark are pinned Git submodules.
Snappy, Zstd, CRC32C, and tcmalloc are optional and detected by CMake.

```sh
git clone --recurse-submodules https://github.com/the7emerald/leveldb-storage-extensions.git
cd leveldb-storage-extensions
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DLEVELDB_BUILD_EXAMPLES=ON
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
```

For an existing clone, run `git submodule update --init --recursive` first.
For a Release build, replace `Debug` with `Release`. To omit benchmark binaries,
add `-DLEVELDB_BUILD_BENCHMARKS=OFF` at configuration time. The commands above
describe the Linux/POSIX build verified for this repository.

To run a smaller benchmark workload after building with the defaults:

```sh
./build/db_bench --benchmarks=fillseq,readrandom --num=10000
```

## Usage

This is an embedded library: an application opens a database directory and calls
the C++ API. It has no standalone database server or SQL interface. The added
operations are declared in [include/leveldb/db.h](include/leveldb/db.h); the C API
has not been extended with wrappers for them.

The [range operations example](examples/range_operations.cc) opens a database,
writes three keys, scans two of them, deletes that range, and runs full compaction.
After building with `LEVELDB_BUILD_EXAMPLES=ON`, run it on Linux with:

```sh
./build/range_operations "$(mktemp -d)/example-db"
```

For applications using CMake, link against the `leveldb` target to inherit its
include paths and detected library dependencies, as the example target does.

The example prints `user:001 = Ada` and `user:002 = Grace`, followed by the
compaction summary on standard error. It leaves `user:003` in the database.
Use a disposable directory: the example intentionally writes and deletes data.

## Documentation and layout

| Path | Contents |
| --- | --- |
| [Design report](doc/cop290-a3-design-report.pdf) | Complete assignment report, including design decisions and reported evaluation. |
| [Scan notes](doc/scan.md), [range-delete notes](doc/delete-range.md) | Implementation walkthroughs checked against this checkout. |
| [Upstream guide](doc/index.md), [implementation overview](doc/impl.md) | Original LevelDB usage and storage internals. |
| `include/leveldb/` | Public library headers. |
| `db/`, `table/`, `util/` | Database implementation, SSTables, utilities, and tests. |
| `port/`, `helpers/`, `cmake/` | Platform support, in-memory environment, and build support. |
| `benchmarks/`, `third_party/` | Benchmark programs and pinned test/benchmark dependencies. |
| `examples/` | Small C++ example of the added operations. |

## Project status

This repository preserves an academic extension of LevelDB, rather than a
production-supported release. Its focus is understanding and extending the
storage engine's existing design. The source layout and original commit history
are retained.

The existing CMake test targets are `leveldb_tests`, `c_test`, and
`env_posix_test` on POSIX (`env_windows_test` on Windows). Some upstream test
sources are excluded in the inherited CMake configuration. The report describes
additional API and concurrency tests from the assignment, but those test cases
are **not present in this checkout**. Passing the available suite and running
the example do not establish those concurrency guarantees. The inherited CI
workflow defines a broader platform matrix; local verification is Linux only.

LevelDB's usual constraints still apply: one process may open a database at a
time, multiple threads may share a DB instance, and there is no built-in
client/server layer. The new pure virtual methods also require updates to any
external `DB` subclasses.

## Attribution and license

Based on Google's LevelDB, originally authored by Sanjay Ghemawat and Jeff Dean.
The original [AUTHORS](AUTHORS), copyright notices, and BSD-style
[LICENSE](LICENSE) are retained. The [original upstream README](doc/upstream-readme.md)
is preserved for provenance; its historical benchmarks and maintenance policy
describe upstream LevelDB, not this coursework. Third-party submodules retain
their respective licenses.
