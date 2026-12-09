# Øvespørgsmål til 02159 Operating Systems – eksamen 10. december 2026

Lavet ud fra W12 Exam Prep, slides W1–W8, kodeeksemplerne fra DTU Learn, OS Challenge-specifikationen, vores rapport og eksamenssættet fra 2025.

## Eksamensformat 2026 (fra W12-slides)

- **20 korte spørgsmål á 5 point** (100 point). W12 nævner **ingen** lange spørgsmål, i modsætning til 2025 (16×4 + 3×12).
- Tre typer spørgsmål:
  1. **Teori:** forklar et OS-begreb *med dine egne ord* (ikke copy/paste fra bog eller slides).
  2. **Kritisk tænkning:** fordele/ulemper, trade-offs og anvendelse på virkelige problemer. *Motivér altid dit valg*, og skriv dine antagelser.
  3. **Kodeopgaver:** "What will this print?", "What is the problem with this code?", "Fix this code". C eller pseudokode.
- **Global forståelse af OS Challenge** forventes, også af holdkammeratens eksperiment og de andre gruppers eksperimenter.
- Tips fra underviseren: vær **kort og præcis**. Beder spørgsmålet dig om at *nævne* noget, er en punktliste nok.
- Hjælpemidler: alt er tilladt undtagen internet og AI. Man pages og terminalen må bruges, så du kan **kompilere og køre kodeopgaverne** under eksamen.

## Sådan bruger du dokumentet

Del 1 er korte teori- og kritisk tænkning-spørgsmål, ordnet efter uge. Del 2 er kodeopgaver. Del 3 handler om OS Challenge. Del 4 er længere spørgsmål i 2025-stil, hvis formatet alligevel skulle indeholde dem.

Hvert spørgsmål har et kort modelsvar i en sammenfoldet blok. **Prøv selv først**, og fold så svaret ud. Modelsvarene er på engelsk, fordi eksamen er på engelsk.

Spørgsmål markeret med **(K)** er kritisk tænkning, og der kan være flere rigtige svar.

---

# DEL 1 – Korte spørgsmål (teori og kritisk tænkning)

## 1.1 Computerorganisation og OS-strukturer (W1–W2)

**Q1.** Name the two main roles of an operating system and give one example of each.
<details><summary>Svar</summary>

1. **Resource management:** sharing CPU, memory and devices between processes (e.g. the scheduler decides who gets the CPU).
2. **Abstraction:** hiding ugly hardware behind clean interfaces (e.g. files instead of disk blocks, processes instead of raw CPU).
</details>

**Q2.** Why do CPUs have a user mode and a kernel mode? What is the cost of this design?
<details><summary>Svar</summary>

User mode restricts which instructions and memory a program can use. Only the kernel can access hardware directly and run privileged instructions. This gives **protection/isolation** (a buggy program cannot crash the system), **security** in multi-user systems, and lets the OS **enforce policies**. The cost: every system call needs a mode switch (trap), which is expensive compared to a normal function call.
</details>

**Q3.** What happens when a program calls `read(fd, buf, n)`? Describe the main steps.
<details><summary>Svar</summary>

The library procedure puts the parameters and the system-call number in registers or on the stack, then executes a **trap** instruction. The CPU switches to kernel mode and jumps to a fixed entry point. The kernel dispatches to the correct handler via the system-call table. The handler does the work (possibly blocking the process while waiting for the device) and stores a return value. Control returns to user mode, to the instruction after the trap, and the library returns the result to the caller.
</details>

**Q4.** What is the main disadvantage of a microkernel compared to a monolithic kernel?
<details><summary>Svar</summary>

**Performance:** OS services (drivers, file system) run as separate user-mode processes, so a request needs several messages/IPC and mode/context switches instead of a single function call inside the kernel. That gives higher overhead.
</details>

**Q5.** What is the main disadvantage of a layered OS structure?
<details><summary>Svar</summary>

Low efficiency: a request must pass through many layers, each with its own interface (similar to several system-call crossings). It can also be hard to decide which layer a function belongs in, because real dependencies are not strictly hierarchical.
</details>

**Q6. (K)** Windows (NT kernel) and macOS (XNU) use hybrid kernels. Why would an OS designer choose a hybrid design?
<details><summary>Svar</summary>

To get a trade-off between **stability and efficiency**. Performance-critical services (e.g. file system, graphics, some drivers) stay in kernel space for speed, while a microkernel-like structure and message passing keep the design modular. Some components can run in user space for isolation.
</details>

**Q7.** Explain temporal and spatial locality, and why caches only work because of locality.
<details><summary>Svar</summary>

- **Temporal locality:** data used recently will probably be used again soon (e.g. a loop counter).
- **Spatial locality:** data close to recently used data will probably be used soon (e.g. the next array element).

The cache cannot know the future, so it *guesses* that the program behaves with locality. It keeps recently used data and fetches whole cache lines. Without locality, almost every access would miss.
</details>

**Q8.** What is the difference between hardware multithreading (hyperthreading) and a multicore CPU?
<details><summary>Svar</summary>

**Hyperthreading:** one core holds the state of two threads and switches between them in nanoseconds when one stalls (e.g. on a cache miss). This is pseudo-parallelism that hides memory latency, and the threads share execution units. **Multicore:** several complete cores give true parallelism.
</details>

**Q9.** Name three ways the CPU can perform I/O with a device, and give one disadvantage of each.
<details><summary>Svar</summary>

1. **Programmed I/O / busy waiting (polling):** the CPU wastes cycles and energy waiting.
2. **Interrupt-driven I/O:** one interrupt per unit of data (e.g. per character), so a lot of interrupt overhead at high rates.
3. **DMA:** needs extra hardware (cost); a DMA controller is often slower than the CPU and pointless if the CPU is idle anyway.
</details>

**Q10.** What is POSIX and why does it matter?
<details><summary>Svar</summary>

POSIX is a standard API (system calls and libraries, e.g. `fork`, `read`, `pthread_create`) for Unix-like OSes. Code written against POSIX can be compiled on Linux, macOS, FreeBSD and others with little or no change. That is portability: the OS Challenge was developed on macOS and run on Linux.
</details>

---

## 1.2 Processer, systemkald og signaler (W3)

**Q11.** What is a process? What information does the OS keep about it in the process table (PCB)?
<details><summary>Svar</summary>

A process is a **program in execution**: code plus its address space (text, data, heap, stack) and execution state. The PCB contains:
- registers, PC, SP, PSW;
- state, priority, PID, parent PID;
- pointers to memory segments / page table;
- open file descriptors, working directory, UID/GID;
- signal information and CPU-time accounting.
</details>

**Q12.** What is the difference between a zombie process and an orphan process?
<details><summary>Svar</summary>

- **Zombie:** the child has terminated, but the parent has not yet called `wait`/`waitpid`. Its entry, with the exit status, stays in the process table.
- **Orphan:** the parent terminated while the child is still running. The child is adopted by `init` (PID 1) or a subreaper, which reaps it later.
</details>

**Q13.** Why does UNIX separate process creation into `fork()` and `exec()` instead of having one "spawn" call?
<details><summary>Svar</summary>

Between `fork` and `exec`, the child can set up its environment using the normal system calls: redirect file descriptors with `dup2` (how the shell implements `>` and `|`), close files, change directory, and so on. Two simple calls are therefore more flexible than one complex call. Copy-on-write makes `fork` cheap, even though the address space is replaced immediately.
</details>

**Q14.** What is copy-on-write and why does it make `fork()` efficient?
<details><summary>Svar</summary>

After `fork`, parent and child share the same physical pages, marked read-only. Only when one of them **writes** to a page does a page fault copy that page. Pages that are never written (e.g. code, or everything when `exec` follows immediately) are never copied. This saves time and memory.
</details>

**Q15.** What is a signal? Name a signal that cannot be caught or ignored, and explain why it makes sense that it cannot be.
<details><summary>Svar</summary>

A signal is a software interrupt sent to a process (by the kernel, another process with `kill()`, or itself with `alarm()`). The process can use the default action, ignore it, or catch it with a handler. **SIGKILL** (and SIGSTOP) cannot be caught or ignored, so the administrator/OS always has a guaranteed way to stop a misbehaving process.
</details>

**Q16.** What are file descriptors 0, 1 and 2? How does the shell implement `ls > out.txt`?
<details><summary>Svar</summary>

0 = STDIN, 1 = STDOUT, 2 = STDERR. The shell forks; the child opens `out.txt`, calls `dup2(fd, 1)` so FD 1 points to the file, closes the original fd, and calls `exec("ls")`. `ls` writes to FD 1 as usual, without knowing it is a file.
</details>

**Q17.** What does the permission `chmod 750 file` mean?
<details><summary>Svar</summary>

7 = 111 = rwx for the **owner**; 5 = 101 = r-x for the **group**; 0 = 000 = no rights for **others**.
</details>

**Q18.** What is a pipe, and what are its limitations?
<details><summary>Svar</summary>

A pipe is a kernel buffer that works as a **one-way** byte stream between two processes: one writes to `fd[1]`, the other reads from `fd[0]`. Limitations: unidirectional (you need two pipes for two-way communication), only between related processes (created before `fork`), no message boundaries, and a limited buffer (the writer blocks when it is full).
</details>

**Q19. (K)** "Everything in UNIX is a file." What is the advantage of this design?
<details><summary>Svar</summary>

The same small set of system calls (`open`/`read`/`write`/`close`) works for regular files, devices, pipes, sockets and kernel information. Programs therefore become general and composable (redirection and pipes work for everything), and the API stays small and uniform.
</details>

---

## 1.3 Processer, tråde og scheduling (W4)

**Q20.** Draw/describe the three process states and the transitions between them. Why is there no transition directly from Blocked to Running?
<details><summary>Svar</summary>

The states are Running, Ready and Blocked.
- Running → Blocked: the process waits for I/O.
- Running → Ready: the scheduler preempts it.
- Ready → Running: the scheduler picks it.
- Blocked → Ready: the I/O completes.

There is no Blocked → Running because when the event occurs, the CPU may be busy with another process. The process becomes *ready*, and the **scheduler** decides when it runs.
</details>

**Q21.** Which resources do threads in the same process share, and which are private to each thread?
<details><summary>Svar</summary>

- **Shared:** address space (code, globals, heap), open files, child processes, signals, alarms.
- **Private:** program counter, registers, **stack**, thread state.

In short: "shared process resources, private execution context".
</details>

**Q22.** Give two advantages of threads over processes and two disadvantages.
<details><summary>Svar</summary>

- **Advantages:** cheaper to create, terminate and switch between (no new address space and no TLB flush); communication through shared memory without IPC.
- **Disadvantages:** no protection between threads (one bug or segfault kills the entire process, and a thread can overwrite another thread's data); shared data requires synchronization, with the risk of race conditions and deadlocks.
</details>

**Q23. (K)** Chrome uses one process per tab instead of one thread per tab. Why?
<details><summary>Svar</summary>

**Isolation:** a crash or memory error in one tab (e.g. a bad website or plugin) only kills that process, not the whole browser. **Security:** a compromised tab cannot read other tabs' memory (e.g. your bank tab), and processes can be sandboxed. The cost of higher memory use and slower creation is acceptable.
</details>

**Q24.** What is the difference between user-level threads and kernel-level threads? Give one advantage of each.
<details><summary>Svar</summary>

- **User-level threads:** managed by a library in user space; the kernel only sees the process. Advantage: very fast switching (no trap). Disadvantage: one blocking system call blocks all threads, and they cannot run in parallel on several cores.
- **Kernel-level threads:** the kernel schedules each thread. Advantage: a blocking call blocks only that thread, and threads can run on multiple cores. The cost is that every switch goes through the kernel.
</details>

**Q25.** What is the difference between a CPU-bound and an I/O-bound process? Which should be given higher priority and why?
<details><summary>Svar</summary>

- **CPU-bound:** long CPU bursts, rarely waits for I/O (e.g. hashing in the OS Challenge).
- **I/O-bound:** short CPU bursts between I/O operations (e.g. a text editor).

**I/O-bound processes should get high priority.** They use the CPU only briefly and then start I/O, so the I/O device and the CPU are both kept busy. Interactive responsiveness also improves.
</details>

**Q26.** What is the trade-off in choosing the quantum for Round Robin? What happens if the quantum is extremely large or extremely small?
<details><summary>Svar</summary>

It is an efficiency vs. response time trade-off:
- A short quantum gives fast response, but many context switches (overhead). With a quantum of one instruction, the CPU spends almost all its time switching.
- A long quantum gives low overhead but slow response. With a very large quantum, RR degenerates to **FCFS**.

Typical quantum: 20–50 ms.
</details>

**Q27.** Why is SJF optimal for mean turnaround time, and why is it rarely used directly in practice?
<details><summary>Svar</summary>

Running short jobs first means fewer jobs wait behind each long job, which minimizes the sum of waiting times. In practice, **the run time is not known in advance**. It must be estimated (e.g. from history), and long jobs can starve.
</details>

**Q28.** Four processes arrive as follows:

| Process | Arrival | Burst |
|---|---|---|
| A | 0 | 6 |
| B | 1 | 3 |
| C | 2 | 1 |
| D | 3 | 4 |

Compute the average turnaround time for (a) FCFS, (b) non-preemptive SJF, (c) SRTN (preemptive SJF), (d) Round Robin with quantum 2. For RR, assume a newly arrived process enters the queue before a process that has just been preempted.
<details><summary>Svar</summary>

- **FCFS:** A 0–6, B 6–9, C 9–10, D 10–14. Turnaround 6, 8, 8, 11 → **8.25**.
- **SJF:** A 0–6 (only A is present), then C 6–7, B 7–10, D 10–14. Turnaround A 6, B 9, C 5, D 11 → **7.75**.
- **SRTN:** A 0–1, B 1–2, C 2–3, B 3–5, D 5–9, A 9–14. Turnaround A 14, B 4, C 1, D 6 → **6.25**.
- **RR q=2:** A 0–2, B 2–4, C 4–5, A 5–7, D 7–9, B 9–10, A 10–12, D 12–14. Turnaround A 12, B 9, C 3, D 11 → **8.75**.
</details>

**Q29.** What is lottery scheduling, and what is one advantage?
<details><summary>Svar</summary>

Each process gets a number of tickets; the scheduler draws a random ticket and the winner runs. A process with X% of the tickets gets about X% of the CPU. Advantages: simple proportional sharing, highly responsive (a new process immediately has a chance to win), and processes can give tickets to each other (e.g. a client to a server).
</details>

**Q30.** What problem does fair-share scheduling solve?
<details><summary>Svar</summary>

Ordinary schedulers are fair per *process*, so a user with 9 processes gets 9× more CPU than a user with 1. Fair-share scheduling distributes the CPU per **user** (owner), and then among each user's processes.
</details>

**Q31.** Why is preemptive scheduling impossible without a hardware clock?
<details><summary>Svar</summary>

The OS only gets the CPU back when an interrupt or system call occurs. A process in `while(1){}` makes no system calls. Only a **clock interrupt** guarantees that the kernel gets control periodically and can take the CPU from the process.
</details>

**Q32.** In priority scheduling, how can a dynamic priority based on 1/f (f = the fraction of the last quantum used) favour I/O-bound processes?
<details><summary>Svar</summary>

An I/O-bound process blocks quickly and uses, say, 2% of its quantum, giving priority 1/0.02 = 50. A CPU-bound process that uses the whole quantum gets 1/1 = 1. I/O-bound processes are therefore automatically pushed up without anyone having to classify them manually.
</details>

---

## 1.4 IPC og synkronisering (W5)

**Q33.** Define a race condition. Why is ordinary testing not enough to find them?
<details><summary>Svar</summary>

A race condition occurs when two or more threads/processes access shared data and the result depends on the **exact order (timing)** of their execution. The order depends on the scheduler and is effectively random, so the bug may appear only once in a million runs. A program can pass every test and still fail in production.
</details>

**Q34.** List the four conditions a good solution to the critical-region problem must satisfy.
<details><summary>Svar</summary>

1. No two processes may be in their critical regions at the same time (mutual exclusion).
2. No assumptions may be made about speeds or the number of CPUs.
3. No process outside its critical region may block others.
4. No process should have to wait forever to enter its critical region (no starvation).
</details>

**Q35.** Why is disabling interrupts not a good mutual-exclusion method for user programs? When is it acceptable?
<details><summary>Svar</summary>

If a user program disables interrupts and never re-enables them (bug or malice), the system freezes. It also only works on a **single CPU**: other cores keep running. It is acceptable **inside the kernel** for very short critical regions on single-processor systems (e.g. small embedded OSes such as Contiki).
</details>

**Q36.** How does the TSL (Test and Set Lock) instruction solve the lock-variable problem?
<details><summary>Svar</summary>

The problem with a plain lock variable is that "read lock" and "set lock = 1" are two separate operations, and a process can be preempted between them. TSL reads the old value and writes 1 in **one atomic operation**, locking the memory bus so other CPUs cannot interleave. A loop `while (TSL(lock) == 1);` therefore gives safe mutual exclusion (as a spinlock).
</details>

**Q37.** What is wrong with strict alternation (`while(turn != 0); critical(); turn = 1;`)?
<details><summary>Svar</summary>

It is safe, but it violates condition 3. A process cannot enter twice in a row; it must wait for the other process to take its turn, even if the other is not interested at all. A slow process thus blocks a fast one, and it uses busy waiting.
</details>

**Q38.** What is the difference between a mutex and a semaphore? Do not confuse them!
<details><summary>Svar</summary>

- **Mutex:** used for **mutual exclusion**. It has an *owner*: the thread that locks it must unlock it (lock/unlock are paired), and it has two states.
- **Semaphore:** a counter used for **signalling/synchronization** and counting resources (`down`/`up`). It has no owner, so one thread can `down` and another `up`. It tells you *how many* resources are free, not which ones.
</details>

**Q39.** Explain the "lost wakeup" problem in producer–consumer with `sleep()`/`wakeup()`.
<details><summary>Svar</summary>

The consumer reads `count == 0` and is about to sleep, but is preempted *before* it calls `sleep()`. The producer inserts an item, sets `count = 1` and sends `wakeup()` to the consumer, which is not asleep yet, so the wakeup is lost. The consumer then sleeps. The producer fills the buffer and also sleeps. Both sleep forever. Semaphores solve this, because `up` is "remembered" in the counter.
</details>

**Q40.** In the semaphore solution for producer–consumer, what are the three semaphores `mutex`, `empty` and `full` used for, and what are their initial values?
<details><summary>Svar</summary>

- `mutex = 1`: mutual exclusion around the buffer itself.
- `empty = N`: counts free slots; the producer does `down(empty)`.
- `full = 0`: counts filled slots; the consumer does `down(full)`.

The order matters: `down(empty)` must come *before* `down(mutex)`, otherwise the system can deadlock.
</details>

**Q41.** Name the four conditions (Coffman) that must all hold for a deadlock to occur.
<details><summary>Svar</summary>

1. **Mutual exclusion:** a resource can be held by only one at a time.
2. **Hold and wait:** a process holds a resource while waiting for another.
3. **No preemption:** resources cannot be taken away by force.
4. **Circular wait:** there is a cycle of processes, each waiting for the next.

Removing one of them (e.g. circular wait, through fixed lock ordering) prevents deadlocks.
</details>

**Q42.** Give one advantage and one disadvantage of message passing compared to shared memory.
<details><summary>Svar</summary>

- **Advantage:** no shared data, so no race conditions on that data, and it works across machines (distributed systems).
- **Disadvantage:** overhead from copying and system calls. Over a network, messages can be lost, duplicated or arrive out of order, which requires acknowledgements and sequence numbers.
</details>

**Q43. (K)** A `pthread_mutex_t` is declared as a global variable and the program then calls `fork()`. Can the mutex protect a file shared between parent and child? Why not, and what could you use instead?
<details><summary>Svar</summary>

No. After `fork`, each process has its **own copy** of the global mutex, so they lock two different mutexes. Alternatives:
- a file lock (`lockf`/`flock`) on a common file;
- a POSIX named semaphore;
- placing the mutex in shared memory (`mmap(MAP_SHARED)`) with the `PTHREAD_PROCESS_SHARED` attribute.
</details>

---

## 1.5 Hukommelse (W6)

**Q44.** With dynamic relocation, base = 20000 and limit = 6000. What happens with logical address 4000, and with logical address 7000?
<details><summary>Svar</summary>

- 4000 < limit → physical address 20000 + 4000 = **24000**.
- 7000 ≥ limit → the hardware raises a **trap** (protection fault). The process tried to access memory outside its address space.
</details>

**Q45.** What is external fragmentation, and how does paging solve it?
<details><summary>Svar</summary>

External fragmentation: free memory is split into many small holes, so a large contiguous request cannot be satisfied even though the total free memory is enough. Paging lets a process's pages be placed in **any** free frames, so physical memory no longer needs to be contiguous. The price is **internal** fragmentation: on average half a page is wasted in the last page.
</details>

**Q46.** Compare bitmaps and linked lists for keeping track of free memory.
<details><summary>Svar</summary>

- **Bitmap:** 1 bit per allocation unit. It is compact and has a fixed size, but finding k consecutive free units requires a slow scan.
- **Linked list:** one entry per segment (process or hole). It is fast to search for holes, and merging neighbouring holes when memory is freed is easy.
</details>

**Q47.** Explain first fit, best fit and worst fit. Why is best fit not always best?
<details><summary>Svar</summary>

- **First fit:** take the first hole that is large enough (fast).
- **Best fit:** take the smallest hole that fits.
- **Worst fit:** take the largest hole.

Best fit is slower (it searches the whole list) and leaves **many tiny, unusable holes**, so it often wastes more memory than first fit.
</details>

**Q48.** Page size 4 KB (4096 bytes). The page table is: page 0 → frame 3, page 1 → frame 7, page 2 → not present, page 3 → frame 1, page 4 → not present, page 5 → frame 2. Translate virtual addresses 5000, 13000, 9000 and 21000.
<details><summary>Svar</summary>

- **5000:** page 1, offset 904 → 7·4096 + 904 = **29576**.
- **13000:** page 3, offset 712 → 1·4096 + 712 = **4808**.
- **9000:** page 2 is not present → **page fault**.
- **21000:** page 5, offset 520 → 2·4096 + 520 = **8712**.

Method: page = ⌊addr / 4096⌋, offset = addr mod 4096, physical = frame · 4096 + offset.
</details>

**Q49.** With 32-bit virtual addresses, 4 KB pages and 4-byte page table entries, how big is a single-level page table per process? How do multi-level page tables help?
<details><summary>Svar</summary>

2³² / 2¹² = 2²⁰ pages, and 2²⁰ × 4 B = **4 MB per process**, even if the process only uses a little memory. With multi-level page tables (e.g. 10/10/12 bits), you only allocate the second-level tables for regions actually in use. Large unused holes in the address space then cost nothing.
</details>

**Q50.** What is a TLB? Is a TLB miss the same as a page fault?
<details><summary>Svar</summary>

The TLB is a small, fast associative cache in the MMU that stores recent virtual-page → frame translations, so we avoid reading the page table from memory on every access. **No:** a TLB miss only means the translation is not in the TLB. The page can still be in RAM, in which case the translation is fetched from the page table. A page fault means the page is not in RAM at all.
</details>

**Q51.** Describe what happens on a page fault. Is a page fault an error?
<details><summary>Svar</summary>

The MMU finds the present bit = 0 and traps to the OS. The OS:
1. finds a free frame (or chooses a victim with page replacement, writing it to disk if it is dirty);
2. reads the page from disk into the frame;
3. updates the page table;
4. restarts the instruction.

**Not an error:** it is the normal mechanism behind demand paging. Only an access to an address that is not valid at all leads to a segfault.
</details>

**Q52.** What are the referenced (R) and modified (M, "dirty") bits used for?
<details><summary>Svar</summary>

- **R** is set on every access. Replacement algorithms (NRU, Clock, aging) use it to see which pages are in use.
- **M** is set on writes. A dirty page must be written back to disk before its frame is reused; a clean page can simply be overwritten, which is cheaper. That is why clean pages are preferred as victims.
</details>

**Q53.** Reference string `2 3 2 1 5 2 4 5 3 2 5 2` with 3 frames (initially empty). How many page faults with FIFO, LRU and Optimal?
<details><summary>Svar</summary>

**FIFO = 9, LRU = 7, Optimal = 6.** (With 4 frames: FIFO 6, LRU 6, OPT 5.)
</details>

**Q54.** What is Belady's anomaly?
<details><summary>Svar</summary>

With FIFO, **more frames can give more page faults**. Example: reference string 1 2 3 4 1 2 5 1 2 3 4 5 gives 9 faults with 3 frames but 10 faults with 4 frames. Stack algorithms such as LRU and Optimal do not have this problem.
</details>

**Q55.** How does the Clock algorithm (second chance) work, and why is it better than FIFO?
<details><summary>Svar</summary>

The frames form a circle with a "hand". On a page fault, the hand looks at the current page. If R = 1, it clears R and moves on (the page gets a second chance). If R = 0, that page is evicted. It is better than FIFO because heavily used old pages are not thrown out, and it is cheap to implement (no list reordering, unlike second chance).
</details>

**Q56.** Why is exact LRU rarely used in practice?
<details><summary>Svar</summary>

The list or timestamp would have to be updated on **every** memory access. That requires special hardware or would make every memory access much slower. Instead we use approximations such as aging or Clock, using the R bit.
</details>

**Q57.** How does aging fix NFU's problem?
<details><summary>Svar</summary>

NFU only adds R to the counter, so it never forgets old activity. With aging, the counter is shifted one bit **to the right** before R is inserted as the **leftmost** bit on each clock tick. Old references thus lose weight exponentially, and recently used pages get the highest counters.
</details>

**Q58.** What is thrashing, and how does the working-set model help?
<details><summary>Svar</summary>

Thrashing: the processes do not have room for their working sets in RAM, so they constantly page-fault and the CPU mostly waits for disk I/O. Throughput collapses. With the working-set model, the OS tracks which pages each process has used within the last τ time units, and keeps the working set in memory (or swaps whole processes out if there is not enough room for all working sets).
</details>

**Q59. (K)** Give a real-world example where LRU performs very poorly.
<details><summary>Svar</summary>

A **cyclic sequential scan** of data slightly larger than memory, e.g. a video player or database repeatedly reading a 5 GB file through a 4 GB cache in a loop. LRU always evicts exactly the page that is needed next, so *every* access is a page fault. MRU or random replacement would do better.
</details>

**Q60. (K)** What are the pros and cons of a larger page size?
<details><summary>Svar</summary>

- **Pros:** smaller page tables, better TLB coverage (fewer misses), and more efficient disk transfers.
- **Cons:** more internal fragmentation (on average half a page wasted per segment), and more unused data loaded into RAM, which wastes memory with many small processes.
</details>

**Q61.** A program calls `mmap` to reserve 1 GB, but `top` shows that its physical memory use hardly grows. Why?
<details><summary>Svar</summary>

**Demand paging:** `mmap` only reserves *virtual* address space. Physical frames are assigned only when a page is touched for the first time (page fault → zero-filled page). Reserving is not the same as populating.
</details>

**Q62. (K)** Why do hard real-time systems (e.g. an airbag controller) often avoid virtual memory and paging?
<details><summary>Svar</summary>

A page fault takes milliseconds of disk I/O at an **unpredictable** moment, which makes the worst-case response time impossible to guarantee. Real-time systems need deterministic timing, so all memory is locked in RAM, or the system has no MMU/paging at all (as in many embedded systems).
</details>

---

## 1.6 Multiprocessorsystemer og distribuerede systemer (W7)

**Q63.** What is the difference between a multiprocessor, a multicomputer and a distributed system?
<details><summary>Svar</summary>

- **Multiprocessor:** several CPUs share the same memory and a single OS. Communication via shared memory takes nanoseconds.
- **Multicomputer (cluster):** each node has its own memory, connected by a fast local network with message passing. Microseconds; often the same OS on all nodes.
- **Distributed system:** independent computers, possibly geographically spread and with different OSes, communicating over the Internet. Milliseconds.
</details>

**Q64.** What is the cache coherence problem in shared-memory multiprocessors?
<details><summary>Svar</summary>

Each CPU has its own cache. If CPU 1 and CPU 2 both have `x = 10` in cache and CPU 1 writes `x = 20`, CPU 2 still sees the stale value 10. Hardware coherence protocols (e.g. snooping and invalidation) must ensure that other caches are updated or invalidated. That costs bus traffic.
</details>

**Q65.** Compare master–slave and symmetric multiprocessing (SMP).
<details><summary>Svar</summary>

- **Master–slave:** the OS runs on only one CPU; the others run user processes. Simple, with no races inside the kernel, but the master becomes a **bottleneck**, because all system calls go to it.
- **SMP:** every CPU can run the kernel. Flexible and scalable, but kernel data structures need mutual exclusion (locks).
</details>

**Q66.** What is a "big kernel lock", and why did modern OSes move to fine-grained locking?
<details><summary>Svar</summary>

One lock around the entire kernel: only one CPU can be in the kernel at a time. It is safe and simple, but not efficient, because CPUs wait for each other even when they touch unrelated data. With fine-grained locks (e.g. one for the process table and one for the file system), independent operations can run in parallel, at the cost of complexity and deadlock risk (solved with fixed lock ordering).
</details>

**Q67.** Why is test-and-test-and-set (TTAS) better than spinning directly on TSL on a multiprocessor?
<details><summary>Svar</summary>

TSL is a **write** that locks the bus and invalidates the cache line in all other CPUs on every attempt, so the spinning CPUs flood the bus and slow everyone down. TTAS first spins on an ordinary **read** of the lock, which is served from the CPU's own cache without bus traffic. Only when the lock looks free does it try TSL. Exponential backoff reduces contention further.
</details>

**Q68.** A lock wait is 0.5 ms in 90% of cases and 50 ms in 10% of cases. A context switch costs 5 ms (sleep and wakeup cost 2 switches). Compute the expected cost of (a) always spinning, (b) always sleeping, (c) a hybrid mutex that spins for 0.5 ms and then sleeps.
<details><summary>Svar</summary>

- **(a) Spin:** 0.9·0.5 + 0.1·50 = 0.45 + 5 = **5.45 ms**.
- **(b) Sleep:** always 2·5 = **10 ms**.
- **(c) Hybrid:** 0.9·0.5 + 0.1·(0.5 + 10) = 0.45 + 1.05 = **1.5 ms**.

The hybrid wins because most waits are short, while it cuts off the long ones.
</details>

**Q69.** What is affinity scheduling? Give one advantage and one disadvantage.
<details><summary>Svar</summary>

The scheduler tries to keep a thread on the **same CPU** that it ran on last.
- **Advantage:** its data is probably still in that CPU's cache (and TLB), giving fewer cache misses.
- **Disadvantage:** less flexibility for load balancing; one CPU can be overloaded while another is idle.
</details>

**Q70.** What is gang scheduling, and why is it useful?
<details><summary>Svar</summary>

All threads belonging to the same parallel job are scheduled **simultaneously** on different CPUs, in the same time slot. This is useful when threads communicate or synchronize frequently (e.g. at barriers). If one thread is descheduled, the others wait at the barrier and waste their time slices.
</details>

**Q71. (K)** Would you use TCP or UDP for: (a) downloading a large file, (b) a multiplayer game, (c) email, (d) voice calls, (e) DNS lookups? Motivate briefly.
<details><summary>Svar</summary>

- **(a) TCP:** every byte must arrive correctly and in order.
- **(b) UDP:** low latency matters most, and old position updates are useless if they arrive late.
- **(c) TCP:** reliability.
- **(d) UDP:** a lost packet is better than delay, and retransmission arrives too late.
- **(e) UDP:** one small request and one small response; a TCP handshake would double the latency. Retries are handled by the application.
</details>

**Q72.** What is the difference between blocking (synchronous) and non-blocking (asynchronous) send/receive?
<details><summary>Svar</summary>

- **Blocking:** the call returns only when the message has been sent/received; the process waits (e.g. `recv` on a socket). Simple to program, but the thread cannot do anything else meanwhile.
- **Non-blocking:** the call returns immediately. The result is signalled later (interrupt/signal or polling, e.g. `EAGAIN`). More efficient, but more complex code (e.g. the epoll loop in the OS Challenge).
</details>

**Q73.** What is the difference between sender-initiated and receiver-initiated load balancing? When is each best?
<details><summary>Svar</summary>

- **Sender-initiated:** an overloaded node looks for an idle node to hand work to. Good at low system load (idle nodes are easy to find), but it creates a lot of probing traffic under high load.
- **Receiver-initiated:** an idle node asks for work. Good at high load (an idle node quickly finds work), and the probing costs only happen when nodes are idle anyway.
</details>

**Q74.** Why are communication protocols necessary for distributed applications over the Internet?
<details><summary>Svar</summary>

The machines have different hardware, OSes, languages and byte orders, and share no memory. They must agree on the **format** (syntax, byte order), the **meaning** (semantics) and the **order** of messages. The network is unreliable (loss, reordering, duplication), so protocols such as TCP provide reliability. Layering (TCP/IP) separates responsibilities. Example: the 49-byte big-endian request in the OS Challenge.
</details>

**Q75.** Describe what happens when you type `www.dtu.dk` in a browser, at the level of the protocols involved.
<details><summary>Svar</summary>

1. A **DNS** lookup translates the name to an IP address.
2. The browser opens a **TCP** (or QUIC) connection to IP:443 (or 80).
3. For HTTPS, a TLS handshake follows.
4. An **HTTP** request is sent and the response is received.
5. The browser renders the page.

At each layer, the data is encapsulated: segment → IP datagram → frame.
</details>

---

## 1.7 I/O, drivere og ure (W8)

**Q76.** What is memory-mapped I/O? Give one advantage and one disadvantage.
<details><summary>Svar</summary>

Device registers are given addresses in the normal memory space, so ordinary load/store instructions access them.
- **Advantages:** drivers can be written in C without assembly (registers act like variables); protection comes from the page table (whether or not the address is mapped into a process's address space); all memory instructions work on registers.
- **Disadvantage:** device registers must not be **cached**, so caching must be selectively disabled for those pages. It is also harder with multiple buses.
</details>

**Q77.** Why would it be a "disaster" if a device's status register were cached?
<details><summary>Svar</summary>

A driver polling a status register (e.g. "is the device ready?") would read the **cached old value** forever, and would never see that the device has changed state. It would loop forever, or act on stale information.
</details>

**Q78.** What is the difference between block devices and character devices? Give an example of each.
<details><summary>Svar</summary>

- **Block devices** store data in fixed-size, addressable blocks, and each block can be read independently (seek). Examples: SSD, hard disk, USB stick.
- **Character devices** deliver or accept a stream of characters without addressing or seek. Examples: keyboard, mouse, printer, serial port.

Some devices fit neither category, e.g. clocks.
</details>

**Q79.** Compare cycle stealing and burst mode for DMA.
<details><summary>Svar</summary>

- **Cycle stealing:** the DMA controller takes the bus for one word at a time, so the CPU is only slowed slightly.
- **Burst mode:** the DMA controller holds the bus for a whole block. It is more efficient (fewer bus acquisitions), but can block the CPU from memory for a long time.
</details>

**Q80.** Describe how a text is printed with (a) programmed I/O, (b) interrupt-driven I/O, (c) DMA.
<details><summary>Svar</summary>

- **(a) Programmed I/O:** the CPU writes one character to the printer's data register, then polls the status register in a loop until the printer is ready, and repeats. The CPU is busy all the time.
- **(b) Interrupt-driven I/O:** the CPU writes the first character and blocks/does other work. The printer raises an interrupt when it is ready, and the handler writes the next character. One interrupt per character.
- **(c) DMA:** the CPU programs the DMA controller (address, count) and does other work. The DMA controller sends the characters; **one** interrupt arrives when everything is done.
</details>

**Q81.** What is the purpose of the device-independent I/O software layer?
<details><summary>Svar</summary>

To give a **uniform interface** to all devices (same `read`/`write` calls, uniform naming such as `/dev/...`), plus common functions:
- buffering;
- error reporting;
- allocating and releasing dedicated devices;
- protection;
- a device-independent block size.

Drivers then only need to implement the device-specific part.
</details>

**Q82.** What is spooling and why is it used, e.g. for printers?
<details><summary>Svar</summary>

Instead of letting processes open the printer directly (one process could hold it forever), jobs are written to a **spool directory**. A single privileged **daemon** is the only one that accesses the printer, and it prints the jobs one at a time. This gives fair sharing of a dedicated device, and users don't wait for the slow printer.
</details>

**Q83.** What is a watchdog timer?
<details><summary>Svar</summary>

A hardware timer that the software must "kick" (reset) regularly. If the system hangs and stops kicking it, the timer expires and resets the system automatically. It is used in embedded systems with no human to restart them.
</details>

**Q84.** A crystal has an accuracy of ±50 ppm. What is the maximum drift after one day?
<details><summary>Svar</summary>

86400 s × 50·10⁻⁶ = **4.32 seconds** per day. (1 ppm = 1 µs per second, i.e. 86.4 ms per day.)
</details>

**Q85.** What is the difference between precise and imprecise interrupts?
<details><summary>Svar</summary>

- **Precise:** the machine is in a well-defined state. The PC is saved, all instructions before it are finished, and none after it have started. This is easy for the OS to handle.
- **Imprecise:** with pipelined/superscalar CPUs, several instructions may be partly executed. A lot of internal state must be saved, and the OS must work out what has happened, which makes interrupt handling slow and complex.
</details>

**Q86. (K)** When can polling be better than interrupts?
<details><summary>Svar</summary>

When events arrive **very often** or the expected wait is **very short**. Examples: a 100 Gbit network card with millions of packets per second, where an interrupt per packet causes an "interrupt storm" and the overhead per interrupt (context save, cache pollution) exceeds the cost of polling. Linux NAPI switches to polling under high load. Polling is also fine on a single-purpose embedded system with nothing else to do.
</details>

**Q87. (K)** Should a battery-powered smartwatch have a DMA controller? Discuss.
<details><summary>Svar</summary>

There are arguments both ways. **For:** DMA lets the CPU sleep in a low-power mode while sensor data is transferred to memory, and gives one interrupt per buffer instead of per sample. That saves a lot of energy, which matters most on battery. **Against:** extra chip area and cost, and the controller itself uses power. Conclusion: for a device that samples sensors continuously, energy matters most, so yes.
</details>

**Q88. (K)** Describe an OS function where interrupt-based I/O is important for the user experience, and justify.
<details><summary>Svar</summary>

**Keyboard and mouse input.** A key press immediately generates an interrupt, and the OS responds right away. That gives low latency without wasting CPU on polling. User input is rare and unpredictable from the CPU's perspective, so polling would either waste CPU (busy waiting) or add noticeable delay (periodic polling).
</details>

---

## 1.8 Blandede kritisk tænkning-spørgsmål

**Q89. (K)** You are designing an image-processing program that applies a filter to a 10 GB photo on an 8-core machine. Processes or threads?
<details><summary>Svar</summary>

**Threads.** The image is in shared memory, so each thread can process its own region without copying data or using IPC. Thread creation is cheap. The regions do not overlap, so there are almost no race conditions; only joining at the end is needed. Isolation brings little benefit here. Use a fixed number of threads equal to the number of cores, since the work is CPU-bound.
</details>

**Q90. (K)** You are designing a password manager that runs plugins written by third parties. Processes or threads for the plugins?
<details><summary>Svar</summary>

**Processes.** A plugin must not be able to read the password vault from memory, or crash the main program. Process isolation (separate address spaces, possibly a sandbox) provides that. Communication goes through a narrow IPC interface. The higher overhead is irrelevant, because plugins are called rarely.
</details>

**Q91. (K)** Which scheduling algorithm would you choose for (a) a batch system computing payroll overnight, (b) an interactive desktop, (c) a pacemaker?
<details><summary>Svar</summary>

- **(a)** Non-preemptive SJF or FCFS: throughput and turnaround matter, nobody is waiting interactively, and there is less switching overhead.
- **(b)** Preemptive (RR or priority with dynamic priority): responsiveness matters, and I/O-bound/interactive processes should come first.
- **(c)** Real-time scheduling (fixed priority, e.g. rate-monotonic, or EDF): deadlines *must* be met, and timing must be deterministic.
</details>

**Q92. (K)** A server is thrashing. Should you buy a faster CPU or more RAM? Why?
<details><summary>Svar</summary>

**More RAM.** In thrashing, the CPU is mostly idle waiting for disk I/O from page faults, so a faster CPU would just wait faster. More RAM lets the working sets fit, so page faults fall. Alternatively, reduce the number of concurrent processes.
</details>

**Q93. (K)** A web server gets 10,000 simultaneous connections that are mostly idle. Thread per connection, or a single thread with `epoll`?
<details><summary>Svar</summary>

**epoll** (event-driven, possibly with a small thread pool for work). 10,000 threads use a lot of memory (one stack each) and give scheduling overhead and context switches, even though most connections do nothing. With epoll, one thread sleeps until the kernel reports which sockets are ready. `select`/`poll` would scale poorly here, because the full list of file descriptors is handed to the kernel and scanned on every call.
</details>

**Q94. (K)** Give an own example where FIFO page replacement performs poorly (not from the textbook).
<details><summary>Svar</summary>

A text editor with a large document open. The editor's core code and the document's data structure are loaded first (oldest), while spell-check and autosave pages come later. FIFO evicts the oldest pages, which are exactly the editor's core, used constantly. They are reloaded immediately, giving many unnecessary page faults. FIFO ignores how often or how recently a page is used.
</details>

---

# DEL 2 – Kodeopgaver ("What will this print?", "What is the problem?", "Fix this code")

Alle "what will this print"-svar er **kompileret og kørt** på macOS (samme POSIX-semantik som Linux). Antag output til en terminal (linjebufferet stdout), medmindre andet står. `#include`-linjer er udeladt. **Tip til eksamen:** du må bruge terminalen, så kompilér og kør koden for at tjekke dig selv. Kør flere gange, når resultatet kan variere.

**C1.** How many times is `x` printed?
```c
int main(void) {
  for (int i = 0; i < 3; i++)
    fork();
  printf("x\n");
  return 0;
}
```
<details><summary>Svar</summary>

**8 times.** Every existing process forks in each iteration, so the number of processes doubles three times: 2³ = 8 processes, and each prints once.
</details>

**C2.** What does this print, and why might it surprise you?
```c
int main(void) {
  printf("A");
  fork();
  printf("B\n");
  return 0;
}
```
<details><summary>Svar</summary>

```
AB
AB
```
`"A"` has no newline, so it is still in the **stdio buffer in user space** when `fork()` is called. The buffer is part of the address space and is copied to the child. Both processes then append `"B\n"` and flush, so `A` appears twice even though `printf("A")` ran only once. Fix: `fflush(stdout)` before `fork()`, or end with `\n`.
</details>

**C3.** How many times is `x` printed?
```c
int main(void) {
  fork();
  if (fork() == 0)
    fork();
  printf("x\n");
  return 0;
}
```
<details><summary>Svar</summary>

**6 times.** After the first `fork` there are 2 processes. Each forks again. Only the child (`== 0`) forks a third time, so each of the 2 becomes parent + child + grandchild = 3 processes, giving 2·3 = 6.
</details>

**C4.** What does this print?
```c
int counter = 0;
int main(void) {
  for (int i = 0; i < 2; i++) {
    fork();
    counter++;
  }
  printf("%d\n", counter);
  return 0;
}
```
<details><summary>Svar</summary>

Four lines, all **`2`**. Four processes in total. A child created in iteration i inherits `counter = i` (the value before the increment), then increments it itself and continues the loop. Every process therefore goes through `counter++` exactly twice. Each has its own copy, so nobody sees the others' increments.
</details>

**C5.** What does this print? Can the order change between runs?
```c
int main(void) {
  if (fork() == 0) { sleep(2); exit(2); }
  if (fork() == 0) { sleep(1); exit(1); }
  int s;
  waitpid(-1, &s, 0); printf("first: %d\n", WEXITSTATUS(s));
  waitpid(-1, &s, 0); printf("second: %d\n", WEXITSTATUS(s));
  return 0;
}
```
<details><summary>Svar</summary>

```
first: 1
second: 2
```
`waitpid(-1, ...)` waits for **any** child and returns the one that terminates first. The second child sleeps for only 1 s, so it finishes first even though it was created last. In practice the order is stable, because the sleep times differ by a whole second.
</details>

**C6.** What does this print?
```c
int main(void) {
  printf("start\n");
  execl("/bin/echo", "echo", "hello", (char *)0);
  printf("end\n");
  return 0;
}
```
<details><summary>Svar</summary>

```
start
hello
```
`execl` **replaces** the process's program with `echo`. On success it never returns, so `printf("end")` never runs. (Bonus: if stdout is redirected to a pipe or file, `start` can be lost, because stdout is then fully buffered and the buffer is discarded by `exec` without being flushed.)
</details>

**C7.** What does this print? (Lecture code variant)
```c
int *A;
int main(void) {
  A = mmap(NULL, sizeof(int), PROT_READ | PROT_WRITE,
           MAP_SHARED | MAP_ANONYMOUS, -1, 0);
  *A = 50;
  fork();
  *A = *A + 1;
  printf("[%d] A = %d\n", getpid(), *A);
  return 0;
}
```
<details><summary>Svar</summary>

Usually `A = 51` from one process and `A = 52` from the other (the order of the PIDs varies). `MAP_SHARED` memory is **shared** after `fork`, so both increment the same integer. Unlike `malloc`, which would give 51 in both. Since `*A = *A + 1` is not atomic, there is a race, and both can (rarely) print 51.
</details>

**C8.** What does this print? What is the problem, and how do you fix it?
```c
void* f(void *a) { printf("%d\n", *(int*)a); return NULL; }
int main(void) {
  pthread_t t[5];
  int i;
  for (i = 0; i < 5; i++) pthread_create(&t[i], NULL, f, &i);
  for (i = 0; i < 5; i++) pthread_join(t[i], NULL);
  return 0;
}
```
<details><summary>Svar</summary>

**Unpredictable.** All threads get a pointer to the **same** variable `i`, and they read it at some arbitrary later time. On my run it often printed `0 0 0 0 0`, because the threads only ran once the *second* loop had reset `i` to 0; another run gave `3 0 3 4 4`.

**Fix:** give each thread its own value, e.g. an array `int args[5]; args[i] = i; pthread_create(..., &args[i])`, or pass the value directly: `(void*)(long)i` and read it with `(int)(long)a`.
</details>

**C9.** What does this print?
```c
int g = 0;
void* f(void *a) { int c = 0; c++; g++; printf("c=%d\n", c); return NULL; }
int main(void) {
  pthread_t t[3];
  for (int i = 0; i < 3; i++) pthread_create(&t[i], NULL, f, NULL);
  for (int i = 0; i < 3; i++) pthread_join(t[i], NULL);
  printf("g=%d\n", g);
  return 0;
}
```
<details><summary>Svar</summary>

`c=1` three times, then `g=3`. `c` is a **local variable on each thread's own stack**, so each thread has its own copy. `g` is global and shared. (`g++` is a race in theory, but with 3 increments in practice you get 3.)
</details>

**C10.** What is the problem with this lock, and how would you fix it?
```c
int busy = 0;
void enter(void) { while (busy) ; busy = 1; }
void leave(void) { busy = 0; }
```
<details><summary>Svar</summary>

**Test and set are not atomic.** Thread A sees `busy == 0`, is preempted *before* `busy = 1`; thread B also sees 0 and sets `busy = 1`; both are now in the critical region. It is also busy waiting, wasting CPU. Fix: `pthread_mutex_lock`/`unlock` (the thread sleeps instead of spinning), or an atomic test-and-set, e.g. `while (atomic_exchange(&busy, 1)) ;`.
</details>

**C11.** What is the problem? Fix it.
```c
pthread_mutex_t m[N];   // one mutex per account
void transfer(int from, int to, int amount) {
  pthread_mutex_lock(&m[from]);
  pthread_mutex_lock(&m[to]);
  balance[from] -= amount; balance[to] += amount;
  pthread_mutex_unlock(&m[to]);
  pthread_mutex_unlock(&m[from]);
}
```
<details><summary>Svar</summary>

**Deadlock.** `transfer(0,1,..)` and `transfer(1,0,..)` in parallel: the first takes m[0], the second takes m[1], and both wait forever for the other (circular wait). Fix: **always lock in a fixed global order**, e.g. the lowest account number first:
```c
int a = from < to ? from : to, b = from < to ? to : from;
pthread_mutex_lock(&m[a]); pthread_mutex_lock(&m[b]);
```
</details>

**C12.** What is the problem?
```c
int withdraw(int amount) {
  pthread_mutex_lock(&lock);
  if (balance < amount)
    return -1;               // insufficient funds
  balance -= amount;
  pthread_mutex_unlock(&lock);
  return 0;
}
```
<details><summary>Svar</summary>

The early `return -1` **never unlocks the mutex**. The next thread calling `withdraw`/`deposit` blocks forever (deadlock). Fix: `pthread_mutex_unlock(&lock);` before `return -1`, or a single exit point.
</details>

**C13.** What is the problem with this program?
```c
int main(void) {
  for (int i = 0; i < 100; i++) {
    if (fork() == 0) { do_work(); exit(0); }
  }
  while (1) { serve_forever(); }
}
```
<details><summary>Svar</summary>

The parent never calls `wait`/`waitpid`, so all 100 terminated children become **zombies** and occupy entries in the process table. In a long-running server, the table can eventually fill up so that `fork` fails. Fix: call `waitpid(-1, NULL, WNOHANG)` periodically, or a `SIGCHLD` handler that reaps children (or set SIGCHLD to `SIG_IGN`).
</details>

**C14.** What does the child print in its last line?
```c
int main(void) {
  if (fork() == 0) {
    sleep(2);
    printf("my parent is %d\n", getppid());
  } else {
    sleep(1);   // parent terminates first
  }
  return 0;
}
```
<details><summary>Svar</summary>

Not the original parent's PID. The parent has terminated, so the child is an **orphan** and has been adopted by `init` (PID **1**), or on some systems a subreaper such as `systemd --user` or launchd with a different PID.
</details>

**C15.** The parent hangs forever. Why? Fix it.
```c
int fd[2]; pipe(fd);
if (fork() == 0) {
  close(fd[0]);
  write(fd[1], "hello", 5);
  exit(0);
}
char buf[100]; int n;
while ((n = read(fd[0], buf, sizeof buf)) > 0)
  write(1, buf, n);
wait(NULL);
```
<details><summary>Svar</summary>

`read` only returns 0 (EOF) when **all** write ends of the pipe are closed. The parent itself still has `fd[1]` open, so after "hello", `read` blocks forever. Fix: `close(fd[1]);` in the parent right after `fork()`.
</details>

**C16.** Compiled with `-O2`, this program may never print "Done". Why?
```c
int flag = 1;
void handler(int sig) { flag = 0; }
int main(void) {
  signal(SIGALRM, handler);
  alarm(2);
  while (flag) ;          // busy wait
  printf("Done\n");
}
```
<details><summary>Svar</summary>

The compiler cannot see that `flag` changes in the loop (the handler is called asynchronously by the OS), so it can read `flag` once into a register and turn the loop into `while(1)`. Fix: `volatile sig_atomic_t flag = 1;`. Better still, avoid busy waiting: use `pause()` or `sleep()` in the loop, as in the lecture example.
</details>

**C17.** A program has installed a handler for SIGINT and SIGTERM that just prints "I ignore you!" (lecture code). How do you stop it anyway? Why does it work?
<details><summary>Svar</summary>

`kill -9 <pid>` (SIGKILL), or from C: `kill(pid, SIGKILL)`. SIGKILL can **neither be caught nor ignored**. The kernel terminates the process directly without calling a handler.
</details>

**C18.** Which version is faster, and why?
```c
int a[1000][1000]; long c = 0;
// Version 1                         // Version 2
for (i=0;i<1000;i++)                  for (i=0;i<1000;i++)
  for (j=0;j<1000;j++)                  for (j=0;j<1000;j++)
    c += a[i][j];                         c += a[j][i];
```
<details><summary>Svar</summary>

**Version 1.** C stores arrays **row-major**, so `a[i][j]` and `a[i][j+1]` are neighbours in memory. Version 1 reads sequentially (spatial locality), so each cache line and page is fully used. Version 2 jumps 4000 bytes per access (one row), so almost every access is a cache miss, and the access pattern spreads over many pages (TLB misses, possibly page faults).
</details>

**C19.** This producer sometimes deadlocks together with the consumer. Why? (`mutex=1, empty=N, full=0`)
```c
void producer(void) {
  while (1) {
    item = produce();
    down(&mutex);
    down(&empty);
    insert(item);
    up(&mutex);
    up(&full);
  }
}
```
<details><summary>Svar</summary>

When the buffer is full, the producer takes `mutex` and then blocks on `down(&empty)` **while holding mutex**. The consumer can never get `mutex` to take an item out and do `up(&empty)`, so both wait forever. Fix: swap the order to `down(&empty); down(&mutex);`.
</details>

**C20.** What can the final balance be (start: 0)? Why? (Lecture code variant)
```c
void deposit(void)  { int b = read_balance(); b += 100; write_balance(b); exit(0); }
void withdraw(void) { int b = read_balance(); b -= 100; write_balance(b); exit(0); }
int main(void) {
  if (fork() == 0) deposit();
  if (fork() == 0) withdraw();
  wait(NULL); wait(NULL);
  printf("Balance: %d\n", read_balance());   // balance stored in a file
}
```
<details><summary>Svar</summary>

**0, 100 or −100.** It is a race condition: both children can read 0 before either has written back. Whoever writes last "wins", and the other update is lost. Fix: a file lock around read–modify–write, e.g. `lockf(fd, F_LOCK, 0)` … `lockf(fd, F_ULOCK, 0)`. A normal pthread mutex does not work, because they are separate processes.
</details>

**C21.** What is the performance problem with this server? How would you fix it?
```c
while (1) {
  int c = accept(s, NULL, NULL);
  recv(c, &req, sizeof req, 0);
  result = reverse_hash(req);      // takes ~1 second of CPU
  send(c, &result, sizeof result, 0);
  close(c);
}
```
<details><summary>Svar</summary>

It handles **one client at a time**. All other connections wait in the listen queue while one request is computed (latency grows linearly with the queue), and only one core is used. Fixes:
- thread per connection, or better, a **thread pool** with one worker per core and a (priority) queue;
- non-blocking I/O with `epoll`, so accepting and reading never blocks the workers;
- a large `listen()` backlog so bursts are not rejected.
</details>

**C22.** How many lines are printed? What was probably intended, and how do you fix it?
```c
int main(void) {
  for (int i = 0; i < 3; i++) {
    if (fork() == 0)
      printf("child %d\n", i);
  }
  while (wait(NULL) > 0) ;
  return 0;
}
```
<details><summary>Svar</summary>

**7 lines:** `child 0` ×1, `child 1` ×2, `child 2` ×4. Each child **keeps running the loop** and forks more children itself. The intention was probably 3 children: add `exit(0);` after the `printf` in the child.
</details>

**C23.** What does this print?
```c
void* f(void *a) { printf("hello from thread\n"); return NULL; }
int main(void) {
  pthread_t t;
  pthread_create(&t, NULL, f, NULL);
  printf("main done\n");
  return 0;
}
```
<details><summary>Svar</summary>

Most likely only `main done` (that is what happened in 5 out of 5 runs). `return` from `main` calls `exit()`, which **terminates the whole process, including all threads**, often before the new thread is scheduled. Sometimes `hello from thread` comes too. Fix: `pthread_join(t, NULL);` before `return`.
</details>

**C24.** Both processes print the same address but each sees its own value. How is that possible?
```c
int *A;
int main(void) {
  A = malloc(sizeof(int)); *A = 50;
  fork();
  *A = *A + 1;
  printf("[%d] A = %d at %p\n", getpid(), *A, (void*)A);
}
```
<details><summary>Svar</summary>

Both print `A = 51` with the **same address**. The address is **virtual**. After `fork`, the child has a copy of the parent's address space, so the same virtual address exists in both, but their page tables point to **different physical frames** (after copy-on-write, when they write). Each increments its own copy.
</details>

---

# DEL 3 – OS Challenge

Eksamen forventer global forståelse af challengen, af **begge** eksperimenter i vores rapport (Smith's rule: Ludvig, cache/dedup: Frederik) og af de andre gruppers eksperimenter fra workshoppen.

**O1.** Why is the OS Challenge server CPU-bound, and what does that imply for the design of the I/O handling?
<details><summary>Svar</summary>

Each request requires on average ~15 million SHA-256 computations (difficulty 30M), while the I/O is only 49 bytes in and 8 bytes out. Almost all the time is computation. The I/O part must therefore use as little CPU as possible, so as not to take cores from the workers. In our design that is a single epoll thread that sleeps in `epoll_wait` and does not need its own core.
</details>

**O2.** Why use one worker thread per core and not more, e.g. one thread per request?
<details><summary>Svar</summary>

The work is purely CPU-bound. More threads than cores do not give more computing power, only more context switches, cache pollution and scheduling overhead. During a burst, one thread per request would create hundreds of threads competing for the same cores, and with fair time-sharing every request would finish late.
</details>

**O3.** Explain why letting all workers cooperate on one request at a time lowers the average latency compared to one request per worker.
<details><summary>Svar</summary>

Total throughput is the same, but the latencies are distributed differently. Example: 4 requests that each take 1 s when all 4 cores work on them (= 4 s on a single core).
- One per worker: each core spends 4 s on its own request, so all finish after 4 s, average **4 s**.
- Cooperating: they finish at 1, 2, 3, 4 s, average **2.5 s**.

This is the same principle as SJF: finishing some jobs early lowers the average. The score is average (weighted) latency.
</details>

**O4.** How does the score formula `score = (1/total) Σ lᵢ·pᵢ` influence the design of the scheduler?
<details><summary>Svar</summary>

Latency is weighted linearly by priority: 1 s of waiting for p=16 costs as much as 16 s for p=1. So high-priority requests should be served first (strict priority was 29% better than FIFO in our experiment). The server is overloaded (ρ ≈ 1.5), so the queue grows and the execution order largely determines the score. Optimal for Σ wᵢCᵢ is Smith's rule: sort by p/T.
</details>

**O5.** What is Smith's rule (WSPT), and why did it give almost no improvement over strict priority with w = p in our experiment?
<details><summary>Svar</summary>

Smith's rule: run the job with the largest **wᵢ/Tᵢ** (weight / processing time); this minimizes Σ wᵢCᵢ on one machine. In the final configuration, **all requests have the same difficulty** (30M), so T is the same for all new tasks, and the order becomes the same as strict priority. It only differs when a p=1 task is more than half searched and a p=2 task arrives (−0.3%, not significant). With variable difficulty, Smith's rule would make a much bigger difference.
</details>

**O6.** Why did "summed weight" (w = p_client + Σ p_waiters) give an improvement of ~3%?
<details><summary>Svar</summary>

With deduplication, several clients wait on the same task. When it finishes, **all k requests** get their latency reduced at once, so the task's real weight in Σ pᵢCᵢ is the sum of their priorities. A p=1 task with two waiters (w = 3) is now scheduled before a new p=2 task. The improvement (p ≈ 0.045, 5 seeds) is comparable to the variation between seeds, so it is only borderline significant.
</details>

**O7.** Explain why caching helps when `rep > 0`, and why the NoCache version's score also falls when rep rises (Frederik's experiment).
<details><summary>Svar</summary>

With the cache, an already-solved hash is answered immediately without hashing, giving up to 96% better score at rep=100. NoCache also improves with rep, because **in-flight deduplication** was still enabled: duplicates that arrive while the original task is running attach as waiters. Repeated inputs can also be found faster. The cache adds negligible overhead at rep=0 (1.7% difference, which is noise).
</details>

**O8.** Why is the cache protected by a reader-writer lock instead of a mutex?
<details><summary>Svar</summary>

Cache access is **read-heavy**: every request does a lookup, but only solved tasks insert. A rwlock lets many lookups (from the I/O thread and queue_submit) run at the same time, while only inserts need exclusive access. A mutex would serialize all lookups unnecessarily.
</details>

**O9.** What race does the "cache re-check under the queue lock" close in our design?
<details><summary>Svar</summary>

Between the I/O thread's first cache lookup (miss) and taking `q->lock`, a worker can solve the same hash, insert it into the cache and remove the task from the active table. Without the re-check, the request would see *neither* the active task *nor* the cache entry, and the hash would be searched again. The worker does insert + removal in the same critical section under `q->lock`, so the re-check under the same lock always sees one of them.
</details>

**O10.** Why does the I/O thread call `EPOLL_CTL_DEL` *before* the task is placed in the queue?
<details><summary>Svar</summary>

As soon as the task is in the queue, a worker can find the answer, send it and `close()` the socket. The kernel reuses the lowest free fd number, so the next `accept` can get the **same fd number**. If the I/O thread removed the fd from epoll *after* this, it would deregister the *new* connection, which would never be read, and the client would time out. Removing it before submission gives an unambiguous handoff of ownership.
</details>

**O11.** Why is `TCP_NODELAY` set on client sockets?
<details><summary>Svar</summary>

It disables **Nagle's algorithm**, which holds back small packets to combine them with later data. The response is only 8 bytes and there is no more data, so Nagle could delay the response (up to ~40 ms with delayed ACK). The score measures latency directly.
</details>

**O12.** Why pin worker threads to cores (`pthread_setaffinity_np`)? Relate it to the lecture on multiprocessor scheduling.
<details><summary>Svar</summary>

This is **affinity scheduling** (W7): a thread that stays on the same core keeps its data hot in that core's cache and TLB, and avoids migrations. The disadvantage is less load-balancing flexibility. That doesn't matter here, because there is exactly one worker per core and all of them are equally busy.
</details>

**O13.** What is false sharing, and why is each worker's context aligned to 64 bytes?
<details><summary>Svar</summary>

Two independent variables used by different cores, but located in the **same cache line** (64 bytes). Every write from one core invalidates the line in the other core's cache (cache coherence, W7), so they "fight" over the line even though they don't share data. `__attribute__((aligned(64)))` puts each worker's data in its own cache line.
</details>

**O14.** What is the trade-off when choosing the chunk size (the amount of numbers a worker claims at a time)?
<details><summary>Svar</summary>

- **Small chunks:** fast preemption (a new high-priority task takes over within a few ms), but more lock acquisitions on the shared queue, giving lock contention.
- **Large chunks:** little lock overhead, but a new high-priority task must wait until the current chunks finish, and there is load imbalance at the tail of a task.

We chose 16,384 numbers ≈ 5 ms per chunk, which is short compared to ~1 s of latency, while the lock is held only for microseconds.
</details>

**O15.** Why did the milestone's fixed-size ring buffer cause problems, and what was the trade-off of switching to an unbounded linked list?
<details><summary>Svar</summary>

Under overload (ρ ≈ 1.5), the queue grows continuously. A fixed ring buffer overflows, so requests are dropped or rejected, and reliability falls below 100%. An unbounded linked list always has room. The trade-off is unbounded memory use, and a malloc/free per task. That is acceptable because the total number of requests is finite and each task is small.
</details>

**O16.** Why use a level-triggered epoll for the listening socket but edge-triggered (`EPOLLET`) for client sockets?
<details><summary>Svar</summary>

- **Listening socket (level-triggered):** epoll keeps reporting it as long as connections are waiting, so we can safely `accept` one per event without losing connections.
- **Client sockets (edge-triggered):** a notification arrives only when *new* data arrives. Fewer wakeups, but you must read in a loop until `EAGAIN` (hence non-blocking sockets), otherwise data is left without a new notification.
</details>

**O17.** Why do workers sleep on a condition variable instead of spinning when the queue is empty?
<details><summary>Svar</summary>

There can be a long time between requests (e.g. 600 ms delay), so spinning would burn CPU, and possibly take time from the I/O thread. A condition variable puts the thread to sleep without using CPU until the I/O thread calls `pthread_cond_broadcast` on a new task. The extra wakeup latency (microseconds) is negligible compared to ~1 s of hashing. This matches W7: spin only when waits are short.
</details>

**O18.** Why should experiments be run with several seeds and compared pairwise?
<details><summary>Svar</summary>

The result varies a lot with the request sequence (priorities, repetitions, arrival times). One seed can give a random advantage. With the **same seeds** for both variants, the comparison is paired: both get exactly the same workload, and the difference per seed isolates the effect of the change. Several seeds plus a standard deviation or t-test show whether the effect is larger than the noise. The final ranking also uses an unknown seed, so the solution must not overfit to one seed.
</details>

**O19. (K)** Our measurements were made on a 4-vCPU VM on Apple Silicon, while the final machine has 16 CPUs (Xeon). Which conclusions might change?
<details><summary>Svar</summary>

- With 4× more cores, each request is solved faster, so the system may no longer be overloaded, and the queue (and therefore scheduling policy) matters less.
- More cores contend for the shared queue lock, so lock contention grows, and the optimal chunk size can change.
- Cache, memory architecture and SHA-256 speed per core differ (ARM vs x86).
- The experiments should ideally be repeated on comparable hardware.
</details>

**O20. (K)** Propose a new experiment that our group has not tested. Motivate it and describe how you would test it.
<details><summary>Svar</summary>

Any of these works, as long as it has a hypothesis, a mechanism, a test method and a metric:
- **SHA-256 midstate reuse:** the input is only 8 bytes, but parts of the padding/state computation are constant. Precompute them once per task. Hypothesis: X% more hashes/s.
- **Chunk size sweep** (2¹⁰–2¹⁸): trade-off between preemption latency and lock contention.
- **Per-worker queues with work stealing** vs one shared queue: less contention on 16 cores.
- **Multiprocess vs multithreaded** workers.
- **Spin vs condvar** for idle workers.

Method for all of them:
1. Change only the one variable.
2. Use `run-client-final.sh` with 5+ seeds, paired.
3. Measure the score (and 100% reliability) plus latency per priority.
4. Report mean ± SD with a paired t-test.
5. Preferably run on hardware similar to the final machine.
</details>

**O21. (K)** Would a multi-process server (e.g. one process per core) be better or worse than our multithreaded server?
<details><summary>Svar</summary>

Probably **worse** for our design. The workers share the queue, the cache and the active table for deduplication, which would require shared memory (`mmap`) and process-shared mutexes. They cooperate on one task in chunks, which needs fine-grained shared state. Advantage: isolation (a crash only kills one worker), but that brings little benefit here. Processes would have the same computing power, but higher IPC overhead.
</details>

**O22.** How does the server handle a burst of hundreds of simultaneous connections without losing any?
<details><summary>Svar</summary>

`listen()` with backlog `SOMAXCONN`, so the kernel queues many established connections. A non-blocking epoll loop accepts and reads quickly without blocking. An unbounded task queue means no request is dropped, and they are served in priority order.
</details>

---

# DEL 4 – Længere spørgsmål (2025-stil, cirka en halv side)

W12 nævner kun korte spørgsmål for 2026, men disse er gode til at træne argumentation. Modelsvarene er **stikord** til, hvad et fuldt svar skal dække.

**L1.** You are designing a web server that serves static files and runs on a 16-core machine. It must handle thousands of concurrent clients. Describe the architecture (processes/threads, I/O model, caching) and motivate your choices, including disadvantages and how to mitigate them.
<details><summary>Stikord</summary>

- An event-driven epoll loop (one per core, or a few) instead of thread per connection: memory, context switches, many idle connections.
- A thread pool for disk I/O and CPU work.
- A page cache in shared memory between threads, protected by a rwlock (read-heavy).
- Disadvantages: one bug kills the whole process; mitigate with a few processes each with threads, plus a supervisor (like nginx's master/worker design).
- Affinity/pinning, a large listen backlog, `sendfile` / DMA for zero-copy.
</details>

**L2.** Compare the page replacement algorithms FIFO, Clock, LRU and aging. For each, discuss implementation cost and replacement quality. Which would you choose for (a) a smartphone OS, (b) a microcontroller with very little RAM and no MMU support for R bits?
<details><summary>Stikord</summary>

- **FIFO:** cheap, but ignores usage and suffers from Belady's anomaly.
- **Clock:** cheap with the R bit, and a big improvement over FIFO.
- **LRU:** close to optimal, but requires updates on every access (special hardware).
- **Aging:** a cheap approximation of LRU using R bits and shifts.
- **(a)** Clock or aging (in practice WSClock-like): good quality at low overhead.
- **(b)** FIFO (or random), because there are no R bits; or avoid paging altogether.
- Conclusion: it is a trade-off between overhead and accuracy.
</details>

**L3.** A program with 8 threads updates a shared hash table. Discuss the synchronization alternatives: one global mutex, one mutex per bucket, a reader-writer lock, and spinlocks. Which would you choose and why?
<details><summary>Stikord</summary>

- **Global mutex:** simple and safe, but serializes everything (coarse-grained).
- **Per-bucket mutex:** parallelism across buckets, but more memory, and operations spanning several buckets need lock ordering to avoid deadlock.
- **Rwlock:** good for read-heavy access, but overhead with many writes.
- **Spinlocks:** good when the lock is held very briefly on a multiprocessor (a hash operation is short), but they waste CPU if a holder is preempted.
- Choice depends on the read/write ratio. Mention a hybrid mutex and atomics for counters.
</details>

**L4.** In the OS Challenge, assume requests now also have a **deadline**, and a response after the deadline counts as wrong (reliability). How would you change the scheduler?
<details><summary>Stikord</summary>

- Earliest Deadline First (EDF) is optimal for meeting deadlines on one machine when feasible.
- Combine with priority (EDF within priority classes, or a cost function).
- **Admission control / triage:** drop or deprioritize tasks that cannot finish anyway (estimate the remaining work from `end − next` and the hash rate), so they don't take time from others.
- Preemption at chunk boundaries.
- Risk of a domino effect under overload with EDF.
- Test with paired seeds.
</details>

**L5.** Explain the full path of a single OS Challenge request through your server, from the client calling `connect()` until it receives the 8-byte answer. Mention every OS mechanism involved (system calls, kernel queues, scheduling, synchronization, memory).
<details><summary>Stikord</summary>

1. TCP 3-way handshake; the kernel puts the connection in the accept queue (backlog).
2. `epoll_wait` wakes the I/O thread → `accept` → non-blocking + `TCP_NODELAY` → `EPOLL_CTL_ADD` (edge-triggered).
3. Data arrives → `recv` loop until 49 bytes/`EAGAIN` → convert from big-endian.
4. Cache lookup (read lock) → hit: `send` and `close`.
5. Miss: `EPOLL_CTL_DEL` → `queue_submit` under `q->lock` (dedup → cache re-check → append to `queues[p]`) → `pthread_cond_broadcast`.
6. Workers wake (the scheduler puts them in ready → running on pinned cores) → `claim_chunk` under the lock → hash without the lock, checking `found` atomically every 1024 iterations.
7. The winner: `finish_chunk` under the lock (sets found, cache insert with the write lock, removes the task from the active table).
8. After unlocking: `send(MSG_NOSIGNAL)` → `close` → waiters receive the answer.
</details>

**L6.** Summarise the advantages and disadvantages of microkernels, monolithic kernels and hybrid kernels. Which would you choose for (a) a car's brake-control computer, (b) a gaming PC? Motivate.
<details><summary>Stikord</summary>

- **Monolithic:** efficient (function calls), but one driver bug crashes everything, and it is less flexible.
- **Microkernel:** stable and modular (restartable drivers, small trusted code base), but IPC overhead.
- **Hybrid:** a compromise.
- **(a)** Microkernel (e.g. QNX): reliability and certifiability matter more than throughput, and a small kernel is easier to verify.
- **(b)** Monolithic or hybrid (Windows): performance (graphics, I/O) matters most, and crashes are annoying but not dangerous.
</details>

**L7.** (i) Explain how virtual memory with paging works, including the role of the MMU, page tables and the TLB. (ii) A process scans through an array of 8 GB on a machine with 4 GB RAM. Describe what happens, and suggest how the programmer or OS could improve performance.
<details><summary>Stikord</summary>

- **(i)** Virtual address → page number + offset → MMU (TLB hit, or a page-table walk) → frame; present bit = 0 → page fault → load from disk.
- **(ii)** A sequential scan gives many page faults. With LRU or FIFO, every page is evicted before it is used again (in repeated scans), possibly causing thrashing if other processes need memory.
- **Improvements:** process the data in blocks that fit in RAM; use `madvise(MADV_SEQUENTIAL)` / prefetching / readahead; larger pages; drop pages after use; buy more RAM.
</details>
