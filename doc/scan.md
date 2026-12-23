# Scan implementation

`DB::Scan` is declared in [db.h](../include/leveldb/db.h) and implemented by
`DBImpl::Scan` and `DBImpl::ScanImpl` in [db_impl.cc](../db/db_impl.cc).

The public method briefly acquires the database mutex and waits for an active
forced compaction before entering `ScanImpl`. The helper:

1. Clears the caller's output vector.
2. Returns success with no results if the comparator orders `start_key` at or
   after `end_key`.
3. Creates a normal database iterator with the supplied `ReadOptions`.
4. Seeks to `start_key` and copies entries until the comparator reaches
   `end_key`, giving a half-open range `[start_key, end_key)`.
5. Returns the iterator's status and deletes the iterator.

Reusing [DBIter](../db/db_iter.cc) preserves LevelDB's existing filtering of
obsolete values and point tombstones. `NewIterator` binds the read to an explicit
snapshot, if supplied, or to the sequence visible when the iterator is created.
Use an explicit snapshot when several separate reads must share the same view.

`ScanImpl` deliberately does not wait for forced compaction: `DeleteRange` calls
it while occupying the head of the writer queue, and a forced compaction queued
behind that deletion must be able to let the deletion finish.

The output must be a valid, non-null vector. The scan copies all matching keys
and values into memory. If iteration fails, the returned status reports that
failure and the vector can contain a partial result. For large or streamed reads,
prefer the underlying iterator API.

The [design report](cop290-a3-design-report.pdf) describes boundary, snapshot,
deletion-visibility, and concurrency tests performed for the assignment. Those
specific test cases are not included in the current source tree. The runnable
[example](../examples/range_operations.cc) exercises a basic range scan; the
available CMake suite tests the underlying LevelDB behavior.
