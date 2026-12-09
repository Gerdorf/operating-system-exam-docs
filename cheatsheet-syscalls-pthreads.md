# Cheatsheet: syscalls, pthreads, mutex, semaforer og mere (02159)

**Hurtig navigation:**
[Kompilering](#0-kompilering-og-man-pages) ·
[Processer](#1-processer-fork-exec-wait-exit) ·
[Signaler](#2-signaler) ·
[Fil-I/O](#3-fil-io-og-file-descriptors) ·
[Pipes](#4-pipes) ·
[Delt hukommelse](#5-delt-hukommelse-mellem-processer-mmap) ·
[Fillåse](#6-fillåse-mellem-processer) ·
[Pthreads](#7-pthreads) ·
[Mutex](#8-mutex) ·
[Condition variables](#9-condition-variables) ·
[RW-lock](#10-reader-writer-lock) ·
[Semaforer](#11-semaforer) ·
[Atomics/spinlock](#12-atomics-og-spinlocks) ·
[Sockets](#13-sockets-tcp) ·
[epoll](#14-epoll-linux) ·
[Diverse](#15-diverse-tid-cpu-er-sleep) ·
[Mønstre](#16-færdige-mønstre) ·
[Fælder](#17-typiske-fælder-tjekliste)

---

## 0. Kompilering og man pages

```bash
gcc -Wall -O2 prog.c -o prog            # almindeligt program
gcc -Wall -pthread prog.c -o prog       # med tråde/mutex/semaforer
./prog
```

| Kommando | Viser |
|---|---|
| `man 2 fork` | Sektion 2 = **systemkald** (fork, read, write, pipe, kill …) |
| `man 3 pthread_create` | Sektion 3 = **biblioteksfunktioner** (printf, pthread_*, sem_*) |
| `man 7 signal` | Sektion 7 = oversigter (signal-liste, epoll …), på Linux |
| `man -k mutex` | Søg efter alt, der handler om mutex |

**Fejlhåndtering:** de fleste systemkald returnerer **−1** og sætter `errno` ved fejl. **pthread_\*-funktionerne returnerer i stedet fejlkoden** (0 = OK).
```c
#include <errno.h>
if (fork() == -1) { perror("fork"); exit(1); }    // perror printer "fork: <årsag>"
```

**macOS vs. Linux (vigtigt hvis du tester på din Mac under eksamen):**

| Funktion | Linux | macOS |
|---|---|---|
| `sem_init` (unavngiven semafor) | ✅ | ❌ returnerer −1 (forældet). Brug `sem_open` |
| `pthread_spin_lock` | ✅ | ❌ findes ikke. Brug atomics |
| `epoll` | ✅ | ❌ (macOS har kqueue). `poll`/`select` virker begge steder |
| `pthread_setaffinity_np` | ✅ | ❌ |
| `htobe64`/`be64toh` | ✅ `<endian.h>` | ❌ (OS Challenge's `messages.h` definerer dem) |

---

## 1. Processer: fork, exec, wait, exit

```c
#include <unistd.h>      // fork, exec*, getpid, getppid, sleep, pipe, dup2
#include <sys/wait.h>    // wait, waitpid, WEXITSTATUS
#include <stdlib.h>      // exit
```

| Kald | Gør | Returnerer |
|---|---|---|
| `pid_t fork(void)` | Kloner processen. Child får en **kopi** af adresserummet (copy-on-write) | **0 i child**, **childens PID i parent**, −1 ved fejl |
| `pid_t getpid(void)` | Egen PID | |
| `pid_t getppid(void)` | Parentens PID (1, init, hvis man er orphan) | |
| `void exit(int status)` | Afslutter processen og flusher stdio-buffere | returnerer aldrig |
| `void _exit(int status)` | Afslutter **uden** at flushe stdio | returnerer aldrig |
| `pid_t wait(int *status)` | Venter på **et vilkårligt** child | childens PID, −1 hvis der ikke er flere children |
| `pid_t waitpid(pid_t pid, int *status, int options)` | `pid = -1` betyder et vilkårligt child, `pid > 0` et bestemt child. `options = 0` blokerer, `WNOHANG` returnerer med det samme | PID, 0 (WNOHANG og ingen er færdige), −1 |
| `execl(path, arg0, arg1, ..., (char*)0)` | Erstatter programmet. **Returnerer kun ved fejl** | −1 ved fejl |
| `execlp(file, arg0, ..., (char*)0)` | Som execl, men søger i `$PATH` | |
| `execv(path, char *argv[])` / `execvp` | Argumenterne gives som et array (sidste element er NULL) | |

**Statusmakroer** (brug på `status` fra wait/waitpid):
```c
int status;
waitpid(pid, &status, 0);
if (WIFEXITED(status))   printf("exit code %d\n", WEXITSTATUS(status));   // return/exit-værdi
if (WIFSIGNALED(status)) printf("killed by signal %d\n", WTERMSIG(status));
```

**Grundskabelon:**
```c
pid_t pid = fork();
if (pid == -1) { perror("fork"); exit(1); }
if (pid == 0) {                 // CHILD
    /* arbejde */
    exit(0);                    // VIGTIGT: ellers fortsætter child ind i parentens kode
} else {                        // PARENT
    int status;
    waitpid(pid, &status, 0);   // VIGTIGT: ellers bliver child en zombie
}
```

**Begreber:**
- **Zombie:** child er død, men parent har ikke kaldt `wait`.
- **Orphan:** parent er død, og child adopteres af init (PID 1).

---

## 2. Signaler

```c
#include <signal.h>
```

| Kald | Gør |
|---|---|
| `signal(int sig, void (*handler)(int))` | Installerer en handler. `SIG_IGN` ignorerer signalet, `SIG_DFL` gendanner default |
| `sigaction(sig, &sa, NULL)` | Mere robust og portabel end `signal` |
| `int kill(pid_t pid, int sig)` | Sender et signal til en proces (`kill(pid, SIGTERM)`) |
| `unsigned alarm(unsigned sec)` | Sender `SIGALRM` til en selv efter `sec` sekunder |
| `int pause(void)` | Sover, indtil der kommer et signal |
| `raise(int sig)` | Sender et signal til en selv |

| Signal | Nr. | Default | Kan fanges? | Typisk årsag |
|---|---|---|---|---|
| `SIGINT` | 2 | terminate | ✅ | Ctrl-C |
| `SIGKILL` | 9 | terminate | ❌ **aldrig** | `kill -9` |
| `SIGSEGV` | 11 | core dump | ✅ | ugyldig hukommelsesadgang |
| `SIGPIPE` | 13 | terminate | ✅ | skriv til pipe/socket, hvor læseren er lukket |
| `SIGALRM` | 14 | terminate | ✅ | `alarm()` |
| `SIGTERM` | 15 | terminate | ✅ | `kill <pid>` (pæn afslutning) |
| `SIGCHLD` | 17 (Linux) | ignore | ✅ | et child er afsluttet |
| `SIGSTOP` | 19 (Linux) | stop | ❌ | |
| `SIGUSR1/2` | 10/12 (Linux) | terminate | ✅ | frit til eget brug |

```c
volatile sig_atomic_t flag = 1;            // volatile, så compileren ikke cacher den i et register
void handler(int sig) { flag = 0; }        // hold handlers korte (ingen printf i "rigtig" kode)

int main(void) {
    struct sigaction sa = {0};
    sa.sa_handler = handler;
    sigaction(SIGALRM, &sa, NULL);         // alternativt: signal(SIGALRM, handler);
    alarm(5);
    while (flag) pause();                  // sov i stedet for busy waiting
}
```
Kommandolinje: `kill -l` (vis alle signaler), `kill -TERM <pid>`, `kill -9 <pid>`.

---

## 3. Fil-I/O og file descriptors

```c
#include <fcntl.h>      // open, O_* flag
#include <unistd.h>     // read, write, close, lseek, dup2
#include <sys/stat.h>   // stat
```

| Kald | Gør | Returnerer |
|---|---|---|
| `int open(path, flags, mode)` | Åbner en fil. flags: `O_RDONLY`, `O_WRONLY`, `O_RDWR` \| `O_CREAT`, `O_TRUNC`, `O_APPEND`. `mode` fx `0644` | fd (laveste ledige nummer), −1 |
| `ssize_t read(fd, buf, n)` | Læser **op til** n bytes | antal læst, **0 = EOF**, −1 |
| `ssize_t write(fd, buf, n)` | Skriver **op til** n bytes | antal skrevet, −1 |
| `int close(fd)` | Lukker fd'en | |
| `off_t lseek(fd, offset, whence)` | Flytter positionen (`SEEK_SET`/`SEEK_CUR`/`SEEK_END`) | |
| `int dup2(oldfd, newfd)` | Får `newfd` til at pege på samme fil som `oldfd` | |
| `int stat(path, &sb)` | Filinfo: `sb.st_size`, `sb.st_mtime`, `sb.st_mode` | |
| `dprintf(fd, fmt, ...)` | printf direkte til en fd | |

| fd | Navn | Konstant |
|---|---|---|
| 0 | stdin | `STDIN_FILENO` |
| 1 | stdout | `STDOUT_FILENO` |
| 2 | stderr | `STDERR_FILENO` |

**Omdirigering (sådan implementerer shellen `cmd > fil`):**
```c
int fd = open("out.txt", O_WRONLY | O_CREAT | O_TRUNC, 0644);
dup2(fd, STDOUT_FILENO);    // stdout skriver nu til out.txt
close(fd);
execlp("ls", "ls", "-l", (char*)0);
```

**Rettigheder:** `chmod 754` betyder 7 = rwx (ejer), 5 = r-x (gruppe), 4 = r-- (andre). r = 4, w = 2, x = 1.

**`read`/`write` kan returnere færre bytes end bedt om.** Læs derfor i en løkke:
```c
size_t got = 0;
while (got < n) {
    ssize_t r = read(fd, buf + got, n - got);
    if (r <= 0) break;          // 0 = EOF, -1 = fejl
    got += r;
}
```

---

## 4. Pipes

```c
int fd[2];
pipe(fd);        // fd[0] = LÆSE-enden, fd[1] = SKRIVE-enden (husk: 0 = in som stdin, 1 = out)
```
- Envejs, og kun mellem beslægtede processer, fordi pipen skal oprettes **før** `fork`.
- `read` returnerer **0 (EOF)**, først når **alle** skrive-ender er lukket. Luk derfor de ender, du ikke bruger!
- `write` til en pipe uden læsere giver `SIGPIPE`.

```c
int fd[2]; pipe(fd);
if (fork() == 0) {                 // CHILD: skriver
    close(fd[0]);
    char msg[] = "hello";
    write(fd[1], msg, sizeof msg);
    close(fd[1]);
    exit(0);
}
close(fd[1]);                      // PARENT: læser. Luk skrive-enden, ellers kommer EOF aldrig
char buf[100];
int n = read(fd[0], buf, sizeof buf);
printf("got: %.*s\n", n, buf);
close(fd[0]);
wait(NULL);
```

**`ls | wc -l` i C:** child 1 kører `dup2(fd[1], STDOUT_FILENO)` og `exec ls`. Child 2 kører `dup2(fd[0], STDIN_FILENO)` og `exec wc`. Begge lukker begge ender efter `dup2`.

---

## 5. Delt hukommelse mellem processer (mmap)

Efter `fork` deles **globale variable og heap ikke**, fordi child har en kopi. Delt hukommelse kræver `mmap` med `MAP_SHARED`:
```c
#include <sys/mman.h>
int *A = mmap(NULL, sizeof(int), PROT_READ | PROT_WRITE,
              MAP_SHARED | MAP_ANONYMOUS, -1, 0);   // oprettes FØR fork
*A = 50;
fork();
*A = *A + 1;      // begge ser samme heltal. Det er stadig en race, så det skal beskyttes
munmap(A, sizeof(int));
```
| | `malloc` + fork | `mmap(MAP_SHARED)` + fork |
|---|---|---|
| Samme virtuelle adresse? | ja | ja |
| Samme fysiske hukommelse? | **nej** (copy-on-write) | **ja** |
| A efter begge har lavet `+1` (start 50) | 51 og 51 | 51 og 52 (eller 51/51 ved race) |

---

## 6. Fillåse (mellem processer)

```c
#include <unistd.h>
int lockfd = open("lockfile", O_RDWR | O_CREAT, 0644);
lockf(lockfd, F_LOCK, 0);     // blokerer, indtil låsen er fri (0 = hele filen)
/* kritisk region, fx læs-ændr-skriv saldo i fil */
lockf(lockfd, F_ULOCK, 0);    // lås op
// F_TLOCK = prøv uden at blokere. Alternativt: flock(fd, LOCK_EX) / flock(fd, LOCK_UN)
```
Brug dem, når **processer** (ikke tråde) deler en fil. En almindelig global `pthread_mutex_t` virker **ikke** efter `fork`, fordi hver proces har sin egen kopi.

---

## 7. Pthreads

```c
#include <pthread.h>       // kompilér med -pthread
```

| Kald | Gør |
|---|---|
| `pthread_create(&tid, NULL, func, arg)` | Starter `void *func(void *arg)` i en ny tråd. Returnerer 0 = OK |
| `pthread_join(tid, &retval)` | Venter på, at tråden slutter, og henter returværdien (`NULL` hvis du ikke skal bruge den) |
| `pthread_exit(void *retval)` | Afslutter **den aktuelle tråd** (samme som `return retval` fra trådfunktionen) |
| `pthread_self()` | Egen tråd-id |
| `pthread_detach(tid)` | Tråden rydder selv op, når den slutter, og kan ikke joines |
| `sched_yield()` | Giver CPU'en frivilligt fra sig |

**Hvad deles, og hvad er privat:**
- **Deles:** globale variable, heap, åbne filer, signal handlers.
- **Privat:** stack (lokale variable), registre, PC.

**`return` fra `main` (eller `exit`) dræber alle tråde.** Join først!

**Sådan giver du hver tråd sit eget argument (undgå `&i`!):**
```c
// Mulighed A: et array med én plads per tråd
int args[N];
for (int i = 0; i < N; i++) { args[i] = i; pthread_create(&t[i], NULL, worker, &args[i]); }
// i worker: int id = *(int *)arg;

// Mulighed B: send værdien direkte i pointeren
pthread_create(&t[i], NULL, worker, (void *)(long)i);
// i worker: int id = (int)(long)arg;

// Mulighed C: en struct med flere felter (fx et interval)
struct job { int id; long start, end; };
struct job jobs[N];   // én per tråd, og den skal leve, til tråden er færdig
```

**Returværdi fra en tråd:**
```c
void *worker(void *arg) {
    long *res = malloc(sizeof(long));
    *res = 42;
    return res;                    // aldrig adressen på en lokal variabel!
}
void *r; pthread_join(t, &r);
printf("%ld\n", *(long *)r); free(r);
```

---

## 8. Mutex

| Kald | Gør |
|---|---|
| `pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;` | Statisk initialisering (global variabel) |
| `pthread_mutex_init(&m, NULL)` | Dynamisk initialisering |
| `pthread_mutex_lock(&m)` | Låser, eller **sover**, indtil låsen er fri |
| `pthread_mutex_trylock(&m)` | Låser, hvis låsen er fri. Ellers returnerer den straks `EBUSY` |
| `pthread_mutex_unlock(&m)` | Låser op. **Skal ske fra den tråd, der låste** (mutexen har en ejer) |
| `pthread_mutex_destroy(&m)` | Rydder op |

```c
pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
int balance = 0;

void *deposit(void *arg) {
    for (int i = 0; i < 100000; i++) {
        pthread_mutex_lock(&lock);
        balance += 1;                  // kritisk region: kort og uden systemkald
        pthread_mutex_unlock(&lock);
    }
    return NULL;
}
```

**Deadlock-fri låsning af to mutexer:** lås altid i fast rækkefølge, fx efter indeks.
```c
void transfer(int from, int to, int amt) {
    int a = from < to ? from : to, b = from < to ? to : from;
    pthread_mutex_lock(&m[a]); pthread_mutex_lock(&m[b]);
    bal[from] -= amt; bal[to] += amt;
    pthread_mutex_unlock(&m[b]); pthread_mutex_unlock(&m[a]);
}
```

**Mutex delt mellem processer:** læg den i `mmap(MAP_SHARED)`-hukommelse, og sæt attributten:
```c
pthread_mutexattr_t at; pthread_mutexattr_init(&at);
pthread_mutexattr_setpshared(&at, PTHREAD_PROCESS_SHARED);
pthread_mutex_init(shared_mutex_ptr, &at);
```

---

## 9. Condition variables

Bruges til at **vente på en betingelse** uden busy waiting. Bruges altid sammen med en mutex.

| Kald | Gør |
|---|---|
| `pthread_cond_t c = PTHREAD_COND_INITIALIZER;` | Initialisering |
| `pthread_cond_wait(&c, &m)` | **Atomisk:** låser `m` op og sover. Ved opvågning låses `m` igen, før kaldet returnerer |
| `pthread_cond_signal(&c)` | Vækker **én** ventende tråd |
| `pthread_cond_broadcast(&c)` | Vækker **alle** ventende tråde |

```c
// VENTER:
pthread_mutex_lock(&m);
while (!condition)                 // ALTID while, ikke if (spurious wakeups / andre kan nå først)
    pthread_cond_wait(&c, &m);
/* betingelsen er sand, og vi holder m */
pthread_mutex_unlock(&m);

// SIGNALERER:
pthread_mutex_lock(&m);
condition = 1;
pthread_cond_signal(&c);           // eller broadcast, hvis flere kan bruge det
pthread_mutex_unlock(&m);
```
I OS Challenge: workers sover på en condvar, når køen er tom, og I/O-tråden kalder `broadcast` ved en ny task.

---

## 10. Reader-writer lock

Mange læsere samtidig, eller én skriver alene. Godt til **læsetunge** data som en cache eller en DNS-tabel.
```c
pthread_rwlock_t rw = PTHREAD_RWLOCK_INITIALIZER;
pthread_rwlock_rdlock(&rw);   /* læs */   pthread_rwlock_unlock(&rw);
pthread_rwlock_wrlock(&rw);   /* skriv */ pthread_rwlock_unlock(&rw);
```

---

## 11. Semaforer

En semafor er en tæller. `down` (wait) trækker 1 fra og **blokerer, hvis tælleren er 0**. `up` (post) lægger 1 til og vækker en ventende.
- Den har **ingen ejer**: én tråd kan vente, mens en anden poster. Derfor bruges den til **signalering og tælling af ressourcer**.
- En binær semafor (startværdi 1) svarer næsten til en mutex.

```c
#include <semaphore.h>
```

| Bog/slides | POSIX | Gør |
|---|---|---|
| `down(&s)` | `sem_wait(&s)` | −1, eller blokér, hvis værdien er 0 |
| `up(&s)` | `sem_post(&s)` | +1 og væk en ventende |
| | `sem_trywait(&s)` | Som `sem_wait`, men blokerer ikke (−1 med `EAGAIN`) |
| | `sem_getvalue(&s, &v)` | Læs værdien (ikke på macOS) |

**Unavngiven semafor (Linux):**
```c
sem_t s;
sem_init(&s, 0, 1);      // 2. arg: 0 = deles mellem tråde, 1 = mellem processer (skal ligge i delt hukommelse)
sem_wait(&s); /* ... */ sem_post(&s);
sem_destroy(&s);
```
**Navngiven semafor (virker på både Linux og macOS, også mellem processer):**
```c
sem_t *s = sem_open("/mysem", O_CREAT, 0644, 1);   // startværdi 1
sem_wait(s); /* ... */ sem_post(s);
sem_close(s); sem_unlink("/mysem");
```

**Producer–consumer med semaforer (bogens løsning):**
```c
#define N 100
sem_t mutex, empty, full;         // init: mutex = 1, empty = N, full = 0

void producer(void) {
    while (1) {
        int item = produce_item();
        sem_wait(&empty);          // 1. vent på en ledig plads   ← RÆKKEFØLGEN ER VIGTIG
        sem_wait(&mutex);          // 2. derefter eksklusiv adgang
        insert_item(item);
        sem_post(&mutex);
        sem_post(&full);           // én plads mere er fyldt
    }
}
void consumer(void) {
    while (1) {
        sem_wait(&full);
        sem_wait(&mutex);
        int item = remove_item();
        sem_post(&mutex);
        sem_post(&empty);
        consume_item(item);
    }
}
```
Bytter du om, så `mutex` tages **før** `empty`/`full`, får du **deadlock**, når bufferen er fuld eller tom.

**Mutex vs. semafor:**

| | Mutex | Semafor |
|---|---|---|
| Formål | gensidig udelukkelse | signalering og tælling af ressourcer |
| Ejer | ja (kun låseren må låse op) | nej |
| Værdier | låst/ulåst | 0 … N |
| Typisk | beskyt en kritisk region | "der er k ledige pladser", eller "vent, til X er sket" |

---

## 12. Atomics og spinlocks

```c
#include <stdatomic.h>
atomic_int counter = 0;
atomic_fetch_add(&counter, 1);           // atomisk counter++ (ingen lost update)
int v = atomic_load(&counter);
atomic_store(&counter, 0);
int old = atomic_exchange(&flag, 1);     // test-and-set: returnerer den gamle værdi

// Simpel spinlock (TSL):
atomic_int lock = 0;
while (atomic_exchange(&lock, 1) == 1) ; // spin, indtil vi fik den
/* kritisk region */
atomic_store(&lock, 0);

// TTAS (test-and-test-and-set): spin på en læsning, som giver mindre bustrafik
while (1) {
    while (atomic_load(&lock) == 1) ;    // læser fra egen cache
    if (atomic_exchange(&lock, 1) == 0) break;
}
```
Linux har også `pthread_spinlock_t` (`pthread_spin_lock`/`unlock`), men den findes ikke på macOS.

**Brug spin, når** låsen holdes meget kort **og** der er flere kerner. **Brug mutex (sleep), når** låsen holdes længe, eller der kun er én kerne. Atomics er kun nok til **én** operation (fx `counter++` eller et flag). Består opdateringen af flere trin, skal der en mutex til.

---

## 13. Sockets (TCP)

```c
#include <sys/socket.h>
#include <netinet/in.h>      // sockaddr_in, INADDR_ANY, htons
#include <netinet/tcp.h>     // TCP_NODELAY
#include <arpa/inet.h>       // inet_pton
```

| Kald | Side | Gør |
|---|---|---|
| `socket(AF_INET, SOCK_STREAM, 0)` | begge | Opretter en TCP-socket (`SOCK_DGRAM` = UDP) og returnerer en fd |
| `setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one)` | server | Tillader genstart på samme port med det samme |
| `bind(s, (struct sockaddr*)&addr, sizeof addr)` | server | Binder socketen til en port |
| `listen(s, backlog)` | server | Gør socketen lyttende. `backlog` = kø af ventende forbindelser (`SOMAXCONN`) |
| `accept(s, NULL, NULL)` | server | Blokerer, indtil der kommer en klient, og returnerer en **ny** fd til den |
| `connect(s, &addr, sizeof addr)` | klient | Forbinder til serveren |
| `send(fd, buf, n, 0)` / `recv(fd, buf, n, 0)` | begge | Som `write`/`read`. `recv` returnerer 0, når modparten har lukket |
| `send(..., MSG_NOSIGNAL)` | begge | Ingen `SIGPIPE`, hvis klienten er væk (Linux) |
| `close(fd)` | begge | Lukker |

**Byte order:** netværket er **big-endian**.
- `htons`/`htonl` (host → net) og `ntohs`/`ntohl` (net → host) for 16- og 32-bit.
- `htobe64`/`be64toh` for 64-bit (OS Challenge).

**Server-skabelon:**
```c
int s = socket(AF_INET, SOCK_STREAM, 0);
int one = 1; setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
struct sockaddr_in addr = {0};
addr.sin_family = AF_INET;
addr.sin_addr.s_addr = htonl(INADDR_ANY);     // alle interfaces
addr.sin_port = htons(port);
bind(s, (struct sockaddr *)&addr, sizeof addr);
listen(s, SOMAXCONN);
while (1) {
    int c = accept(s, NULL, NULL);
    setsockopt(c, IPPROTO_TCP, TCP_NODELAY, &one, sizeof one);  // send små svar med det samme (ingen Nagle)
    recv(c, buf, sizeof buf, 0);
    /* behandl (helst i en worker-tråd/pool, ikke her) */
    send(c, reply, len, 0);
    close(c);
}
```
**Klient-skabelon:**
```c
int s = socket(AF_INET, SOCK_STREAM, 0);
struct sockaddr_in addr = {0};
addr.sin_family = AF_INET; addr.sin_port = htons(port);
inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);
connect(s, (struct sockaddr *)&addr, sizeof addr);
send(s, msg, len, 0); recv(s, buf, sizeof buf, 0); close(s);
```
**Non-blocking socket:** `fcntl(fd, F_SETFL, fcntl(fd, F_GETFL) | O_NONBLOCK);` Derefter returnerer `recv` −1 med `errno == EAGAIN`, når der ikke er data.

---

## 14. epoll (Linux)

Én tråd venter på mange sockets. Kernen husker, hvilke fd'er der overvåges, og returnerer kun dem, der er klar. Det skalerer bedre end `select`/`poll`, som skal give hele listen til kernen ved hvert kald.
```c
#include <sys/epoll.h>
int ep = epoll_create1(0);
struct epoll_event ev = { .events = EPOLLIN, .data.fd = listen_fd };
epoll_ctl(ep, EPOLL_CTL_ADD, listen_fd, &ev);        // level-triggered (default)

struct epoll_event events[64];
while (1) {
    int n = epoll_wait(ep, events, 64, -1);          // -1 = sov, indtil der sker noget
    for (int i = 0; i < n; i++) {
        int fd = events[i].data.fd;
        if (fd == listen_fd) {
            int c = accept(listen_fd, NULL, NULL);
            /* sæt O_NONBLOCK */
            struct epoll_event cev = { .events = EPOLLIN | EPOLLET, .data.fd = c };  // edge-triggered
            epoll_ctl(ep, EPOLL_CTL_ADD, c, &cev);
        } else {
            /* recv i en løkke, indtil EAGAIN (nødvendigt ved EPOLLET) */
            /* epoll_ctl(ep, EPOLL_CTL_DEL, fd, NULL) før du giver fd'en videre */
        }
    }
}
```
- **Level-triggered:** du får besked, så længe der er data.
- **Edge-triggered (`EPOLLET`):** du får kun besked, når der kommer *nye* data. Læs derfor alt i en løkke.

---

## 15. Diverse: tid, CPU'er, sleep

| Kald | Gør |
|---|---|
| `sleep(sec)` / `usleep(µs)` / `nanosleep(&ts, NULL)` | Sover (processen er blokeret, ikke busy) |
| `clock_gettime(CLOCK_MONOTONIC, &ts)` | Præcis tidsmåling (`ts.tv_sec`, `ts.tv_nsec`) |
| `sysconf(_SC_NPROCESSORS_ONLN)` | Antal online CPU-kerner |
| `pthread_setaffinity_np(tid, sizeof set, &set)` | Pin en tråd til kerner (Linux, `cpu_set_t`, `CPU_ZERO`/`CPU_SET`) |
| `nice(inc)` / `nice -n 10 ./prog` | Lavere prioritet (højere nice-værdi = lavere prioritet) |

```c
#include <time.h>
struct timespec a, b;
clock_gettime(CLOCK_MONOTONIC, &a);
/* arbejde */
clock_gettime(CLOCK_MONOTONIC, &b);
double ms = (b.tv_sec - a.tv_sec) * 1e3 + (b.tv_nsec - a.tv_nsec) / 1e6;
```

Nyttige shell-kommandoer: `ps -ef`, `pstree`, `top`, `lscpu`, `kill -l`, `ls -al`, `chmod`.

---

## 16. Færdige mønstre

### N children, der arbejder parallelt, og parent venter på alle
```c
for (int i = 0; i < N; i++) {
    pid_t pid = fork();
    if (pid == 0) { do_work(i); exit(0); }      // exit, ellers forker child videre i løkken!
}
while (wait(NULL) > 0) ;                         // reap alle children (ingen zombies)
```

### Parent stopper de resterende children, når ét child har fundet svaret
```c
pid_t kids[4];
for (int i = 0; i < 4; i++)
    if ((kids[i] = fork()) == 0) { search(i); exit(found ? 0 : 1); }
int status; pid_t winner;
while ((winner = wait(&status)) > 0)
    if (WIFEXITED(status) && WEXITSTATUS(status) == 0) break;   // fundet
for (int i = 0; i < 4; i++)
    if (kids[i] != winner) kill(kids[i], SIGTERM);           // eller SIGKILL
while (wait(NULL) > 0) ;                                     // reap de dræbte
```

### N tråde, der deler arbejdet (fx summerer et array)
```c
#define T 4
long data[SIZE], partial[T];
void *worker(void *arg) {
    int id = (int)(long)arg;
    long s = 0;
    for (long i = id * (SIZE / T); i < (id + 1) * (SIZE / T); i++) s += data[i];
    partial[id] = s;            // hver tråd skriver til sin egen plads: ingen lås nødvendig
    return NULL;
}
pthread_t t[T];
for (int i = 0; i < T; i++) pthread_create(&t[i], NULL, worker, (void *)(long)i);
long total = 0;
for (int i = 0; i < T; i++) { pthread_join(t[i], NULL); total += partial[i]; }
```

### Producer–consumer med mutex og condition variables (bounded buffer)
```c
#define N 10
int buf[N], count = 0, in = 0, out = 0;
pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t not_full = PTHREAD_COND_INITIALIZER, not_empty = PTHREAD_COND_INITIALIZER;

void put(int x) {
    pthread_mutex_lock(&m);
    while (count == N) pthread_cond_wait(&not_full, &m);
    buf[in] = x; in = (in + 1) % N; count++;
    pthread_cond_signal(&not_empty);
    pthread_mutex_unlock(&m);
}
int get(void) {
    pthread_mutex_lock(&m);
    while (count == 0) pthread_cond_wait(&not_empty, &m);
    int x = buf[out]; out = (out + 1) % N; count--;
    pthread_cond_signal(&not_full);
    pthread_mutex_unlock(&m);
    return x;
}
```

### Trådpulje (worker-tråde, der henter jobs fra en delt kø)
```c
void *worker(void *arg) {
    while (1) {
        pthread_mutex_lock(&q_lock);
        while (queue_empty() && !stop) pthread_cond_wait(&q_cond, &q_lock);
        if (stop) { pthread_mutex_unlock(&q_lock); break; }
        job_t j = dequeue();
        pthread_mutex_unlock(&q_lock);   // lås op, FØR selve arbejdet
        process(j);
    }
    return NULL;
}
// Ny opgave: lock → enqueue → pthread_cond_signal(&q_cond) → unlock
```

### Fork og exec med omdirigering af output til en pipe (parent læser childens output)
```c
int fd[2]; pipe(fd);
if (fork() == 0) {
    dup2(fd[1], STDOUT_FILENO);
    close(fd[0]); close(fd[1]);
    execlp("ls", "ls", "-1", (char*)0);
    perror("exec"); exit(1);             // nås kun, hvis exec fejler
}
close(fd[1]);
char buf[4096]; int n;
while ((n = read(fd[0], buf, sizeof buf)) > 0) write(STDOUT_FILENO, buf, n);
close(fd[0]); wait(NULL);
```

---

## 17. Typiske fælder: tjekliste

| Fælde | Symptom | Løsning |
|---|---|---|
| Child kalder ikke `exit` efter sit arbejde | child kører videre i parentens kode og forker flere | `exit(0)` i child-grenen |
| Parent kalder aldrig `wait` | zombies | `wait`/`waitpid`, eller en `SIGCHLD`-handler |
| Ufflushet stdio-buffer før `fork` (`printf` uden `\n`, eller når stdout er omdirigeret til fil/pipe) | output vises to gange, fordi child arver bufferen og flusher den ved `exit` | `fflush(stdout)` før `fork` |
| Kode efter et vellykket `exec` | køres aldrig | kun fejlhåndtering efter `exec` |
| Global variabel efter `fork` | ændringer ses ikke af den anden proces | `mmap(MAP_SHARED)`, en pipe eller en fil |
| Global `pthread_mutex_t` efter `fork` | beskytter ikke på tværs af processer | `lockf`, navngiven semafor, eller pshared-mutex i delt hukommelse |
| `&i` givet til flere tråde | tilfældige eller gentagne værdier | array med én værdi per tråd, eller `(void*)(long)i` |
| `main` returnerer før join | tråde dræbes, og output mangler | `pthread_join` |
| `x++` på delt variabel uden lås | lost updates (resultatet bliver *mindre*) | mutex eller `atomic_fetch_add` |
| `if` i stedet for `while` om `cond_wait` | tråden fortsætter, selvom betingelsen er falsk | `while (!cond) pthread_cond_wait(...)` |
| Glemt unlock på en tidlig `return` | deadlock ved næste lock | unlock på alle udgange |
| To mutexer låst i forskellig rækkefølge | deadlock | fast global rækkefølge |
| `down(mutex)` før `down(empty)` | deadlock ved fuld buffer | `down(empty)` først |
| Ubrugt pipe-ende er ikke lukket | `read` får aldrig EOF og hænger | luk ubrugte ender med det samme efter `fork` |
| Flag ændret i en signal handler | løkken stopper aldrig med `-O2` | `volatile sig_atomic_t` |
| Selvlavet lock med `while(lock); lock=1;` | ikke atomisk, så to tråde kommer ind | mutex eller atomisk test-and-set |
| `a[j][i]` i inderste løkke | langsom (cache- og TLB-misses) | `a[i][j]` (row-major) |
| Ignorerer returværdien fra `read`/`recv` | delvise beskeder | læs i en løkke, indtil n bytes er modtaget |
