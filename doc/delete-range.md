# DeleteRange implementation

`DB::DeleteRange` is declared in [db.h](../include/leveldb/db.h) and implemented
by `DBImpl::DeleteRange` in [db_impl.cc](../db/db_impl.cc).

The operation deletes visible keys in the comparator-defined half-open range
`[start_key, end_key)`. Equal or reversed bounds return success without a write.
It uses point tombstones rather than adding a range-tombstone record type.

## Writer ordering and persistence

1. Enqueue a writer with `stall_writer_queue = true` and wait for the queue head.
   `BuildBatchGroup` stops at such writers, keeping the range operation separate
   from ordinary grouped writes.
2. Release the mutex and call `ScanImpl` while retaining the queue position.
   Other writers cannot commit ahead of this operation once it is at the head.
3. Build one `WriteBatch` of point deletions for the scanned keys.
4. Reacquire the mutex and use the existing space-management, sequence-number,
   WAL, optional `WriteOptions::sync`, and memtable-insertion machinery.
5. Remove the writer from the queue and signal the next writer.

Releasing the mutex around the scan allows the iterator path to acquire it.
Calling the private `ScanImpl` also avoids waiting on a forced compaction that
could itself be queued behind this range deletion. These choices are explained
in the [design report](cop290-a3-design-report.pdf).

Tombstones make the deleted keys invisible to subsequent reads; compaction can
reclaim their old records once snapshots and lower-level data permit it. A later
write can insert a key in the range again. The existing on-disk deletion record
format is reused.

## Costs and verification limits

The implementation materializes the scan's keys **and values**, then constructs
the deletion batch. Its memory requirements and time spent holding up the writer
queue grow with the selected data. This is not a constant-size range tombstone.

The report discusses tests of writer ordering, overlapping deletes, and
concurrent operations. Those specific test cases are absent from this checkout;
the older standalone notes referred to test locations that no longer matched
the source. The [example](../examples/range_operations.cc) exercises a basic
delete followed by a scan, while the available CMake tests cover existing
LevelDB behavior. Neither substitutes for dedicated concurrency and fault
injection testing of this extension.
