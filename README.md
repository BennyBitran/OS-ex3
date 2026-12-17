# Multithreaded News Broadcasting Pipeline (Producer – Dispatcher – Co-Editor)

A concurrent **C++11** POSIX-threaded news broadcasting simulation implementing the **Producer–Dispatcher–Co-Editor** architecture with custom **Counting Semaphores** and **thread-safe Bounded Buffers**—achieving zero busy-waiting synchronization across concurrent stages.

![Producer-Dispatcher-CoEditor Pipeline](assets/news_broadcast_pipeline.png)

## System Architecture

1. **Custom Counting Semaphores (`BoundedBuffer.h/.cpp`):**
   - `CountingSemaphore` built from two POSIX binary semaphores (`sem_t s1`, `sem_t s2`) protecting the internal resource counter without busy-waiting.
2. **Thread-Safe `BoundedBuffer`:**
   - Synchronized FIFO queue guarded by `emptySlots`, `fullSlots`, and `bufferMutex` (`sem_t`).
3. **Producers (`main.cpp`):**
   - Spawned dynamically from configuration (`config1.txt`), generating categorized news streams (`SPORTS`, `NEWS`, `WEATHER`) into dedicated per-producer bounded buffers and terminating with a `"DONE"` sentinel.
4. **Round-Robin `Dispatcher` (`Dispatcher.h/.cpp`):**
   - Polls active producer buffers in Round-Robin order, routes messages by category into three type-specific `BoundedBuffer` queues (`SPORTS`, `NEWS`, `WEATHER`), and broadcasts `"DONE"` once all producers finish.
5. **Concurrent `Co-Editors` & `Screen Manager` (`main.cpp`):**
   - Three independent Co-Editor threads process category queues (`usleep(100000)`) into a shared screen buffer consumed by the `Screen Manager` until all 3 `"DONE"` signals arrive.

## Build & Run (Linux / WSL)

```bash
make
./ex3.out config1.txt
```

### Configuration Format (`config1.txt`)
```text
PRODUCER <id>
<num_products>
queue size = <producer_queue_capacity>
...
Co-Editor queue size = <screen_queue_capacity>
```
