# Threads

Mana threads are operating system threads, and they share data through
types made for sharing, such as channels, mutexes, and atomics. If a
thread closure captures a value that isn't safe to send to another
thread, `mana check` reports `E_SEND`.

In this chapter you'll write a program that hands names to three worker
threads, collects a checksum for each name, and counts the jobs:

```mana
import sync.{Mutex};
import thread;
import thread.{AtomicInt, Channel};

fn checksum(text: str) -> int {
    var sum = 0;
    for byte in text.bytes() {
        sum = (sum * 31 + int(byte)) % 1000003;
    }
    return sum;
}

fn main() {
    let jobs = Channel[str].new();
    let results = Channel[(str, int)].new();
    let processed = AtomicInt.new(0);
    let log = Mutex.new(List[str]());
    var workers: List[thread.Thread] = [];
    for id in [1, 2, 3] {
        let queue = jobs.share();
        let out = results.share();
        let count = processed.share();
        let lines = log.share();
        workers.push(thread.spawn(once fn() {
            while let .Some(name) = queue.recv() {
                out.send((copy(name), checksum(name)));
                count.add(1);
                var held = lines.lock();
                held.value().push(f"worker {id} took {name}");
            }
        }));
    }
    for name in ["alpha", "beta", "gamma", "delta"] {
        jobs.send(name.to_str());
    }
    jobs.close();
    for worker in own workers {
        worker.join();
    }
    results.close();
    var total = 0;
    while let .Some(pair) = results.recv() {
        total += pair.1;
    }
    print(f"{processed.load()} jobs, checksum total {total}");
    var held = log.lock();
    print(f"{held.value().len()} log lines");
}
```

```text
4 jobs, checksum total 1518413
4 log lines
```

## Spawning

`thread.spawn(once fn() { ... })` starts a thread that runs the closure.
The closure takes ownership of what it captures. That's why each
worker gets its own handles from `share()`.

`join()` waits for the thread to finish. A `Thread` that goes out of
scope also joins.

## Channels

- `Channel[T].new()` creates a queue with no size limit.
- `Channel[T].bounded(n)` creates one that holds at most `n` values.
- `share()` returns another handle to the same channel.

- `send(value)` moves a value into the channel.
- `recv()` waits for a value and returns `.Some(value)`, or `.None` once
  the channel is closed and empty.
- `close()` ends the stream, so each worker's `while let` loop stops.

## Mutexes and atomics

`Mutex.new(value)` guards a value.

- `lock()` waits for the lock and returns a guard.
- `guard.value()` gives write access to the value.
- The lock is released when the guard goes out of scope.

`AtomicInt` holds an `int` that threads can change without a lock:
`add`, `load`, `store`, and `compare_exchange`.

## Shared values

`Shared.new(value)` lets several threads read the same data. Its payload
must stay immutable through shared access. Strings, lists of immutable
values, and records of those values qualify. For example,
`Shared.new(["alpha", "beta"])` shares a list of names.

Put mutable data directly in `Mutex.new(value)`. Wrapping a mutex,
read-write lock, atomic, channel, or thread handle in `Shared` is an
error. Those types can retain mutable state behind a read-only handle.

The compiler calls this requirement `Frozen` and checks it from the
stored values. Ordinary calls need no extra annotation. `value()` reads
the payload, and `share()` creates another handle to the same payload.

Next: [A web service](07-web-service.md).
