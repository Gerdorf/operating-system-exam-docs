# Threads og scheduling: forklaring

Mappen indeholder to programmer, `processes.c` og `threads.c`. De gør næsten det samme, men det ene bruger en **proces** og det andet en **thread**. Forskellen i deres output er hele pointen med denne uge.

Først kommer threads, med en gennemgang af de to filer. Bagefter kommer scheduling, som er det, der bestemmer, hvem af processerne og threadsene der får lov at køre hvornår.

---

# Del 1: Threads

## Hvad er en thread?

En **proces** er et kørende program med **sin egen hukommelse**: kode, globale variabler, heap og stak. Det kender du fra `fork()` i W05.

En **thread** (tråd) er en **"udførelsesstreng" inde i en proces**. Den er en selvstændig række af instruktioner, der kører for sig. Alle processer har mindst én thread, nemlig den der kører `main`. En proces kan dog have **flere threads, der kører samtidig og deler processens hukommelse**.

Man kan sammenligne det med et køkken:
- En **proces** er et køkken med sit eget udstyr og sine egne råvarer.
- En **thread** er en kok i køkkenet. Flere kokke i samme køkken deler køleskab og gryder.
- `fork()` svarer til at bygge et helt nyt køkken og kopiere alt indhold over. Det er dyrt, og de to køkkener deler intet bagefter.
- Når man laver en ny thread, ansætter man bare en kok mere i samme køkken. Det er billigt, og kokkene deler alt, men de kan også falde over hinanden.

## Hvad deler threads, og hvad har hver thread for sig selv?

| Deles af alle threads i processen | Egen for hver thread |
|---|---|
| Koden (programmet) | **Stak** (lokale variabler, funktionskald) |
| Globale variabler | **Registre** |
| Heap (`malloc`) | **Program counter** (hvor i koden den er nået til) |
| Åbne filer / file descriptors | Thread ID |
| PID | |

Det vigtige er, at **lokale variabler er private, mens globale variabler og heap er fælles.**

## Hvorfor bruge threads frem for processer?

- **Billigere at oprette:** kernen skal ikke kopiere hele hukommelsen.
- **Billigere at skifte imellem (context switch):** hukommelsen er den samme, så kernen skal ikke skifte adresserum.
- **Nem kommunikation:** threads deler hukommelse, så de kan bare læse og skrive de samme variabler. Processer skal bruge pipes eller `mmap` (se W05).
- **Parallelisme:** på en maskine med flere CPU-kerner kan threads i samme proces køre **samtidig** på hver sin kerne.

Ulempen er, at **delt hukommelse giver race conditions**, og en fejl i én thread (fx segfault) vælter hele processen.

---

## processes.c: `fork()` med heap-variabel

```c
A = malloc(sizeof(int));
*A = 50;
pid_t pid = fork();
*A = *A + 1;
printf("[%d] A = %d\n", getpid(), *A);
```

Det er det samme som `4-fork-global.c` fra W05. Begge processer lægger 1 til **deres egen kopi** af `A`. Output ser fx sådan ud:

```
[1000] I fork.
[1000] A = 51
[1001] A = 51
```

- **To forskellige PID'er**, fordi det er to processer.
- **Begge siger 51**, fordi hukommelsen blev kopieret ved `fork()`, og ingen af dem kan se den andens ændring.

## threads.c: samme program med en thread

```c
void* thread(void *input) {
  *A = *A + 1;
  printf("[%d] A = %d\n", getpid(), *A);
  pthread_exit(NULL);
}
```

Denne funktion er det, den nye thread skal køre. En thread-funktion skal altid have formen `void* navn(void*)`: den tager én pointer som input (her ubrugt, `NULL`) og returnerer en pointer.

```c
pthread_t tid;
pthread_create(&tid, NULL, thread, NULL);
```

`pthread_create` starter en ny thread. Argumenterne er:

1. `&tid`: hvor thread-ID'et skal gemmes.
2. `NULL`: attributter (standardindstillinger).
3. `thread`: funktionen, den nye thread skal køre.
4. `NULL`: argumentet, der sendes til funktionen (`input`).

Efter dette kald kører **to threads samtidig**: `main` fortsætter med næste linje, og den nye thread går i gang med `thread()`. Det minder om `fork()`, men der er ingen kopi af hukommelsen, og den nye thread starter i en **bestemt funktion** i stedet for at fortsætte fra samme sted.

```c
*A = *A + 1;          // main-threaden lægger også 1 til
pthread_join(tid, NULL);
```

`pthread_join` er threadens svar på `waitpid`. `main` venter her, indtil den anden thread er færdig. Uden `join` kunne `main` returnere og afslutte **hele processen**, inklusive den anden thread, før den nåede at køre.

`pthread_exit(NULL)` afslutter den nuværende thread (men ikke hele processen, sådan som `exit()` ville gøre).

Output ser typisk sådan ud:

```
[1000] I create a thread.
[1000] A = 51
[1000] A = 52
```

- **Samme PID på alle linjer**, fordi begge threads er i **samme proces**.
- **51 og 52**, fordi de deler `A`, så den ene ser den andens ændring.

## Sammenligning

| | `processes.c` | `threads.c` |
|---|---|---|
| Laver ny | proces (`fork`) | thread (`pthread_create`) |
| PID i output | to forskellige | ens |
| Hukommelse | kopieret | delt |
| Resultat | 51 og 51 | 51 og 52 |
| Vente på den anden | `waitpid` | `pthread_join` |

## Eksamenspointe: race condition

`*A = *A + 1` er i virkeligheden tre trin:

1. læs `A` ind i et register
2. læg 1 til
3. skriv tilbage til `A`

Hvis scheduleren skifter thread midt i det, kan følgende ske:

```
main-thread:   læs A (50)
                                  ny thread:  læs A (50)
                                  ny thread:  skriv 51
main-thread:   skriv 51
```

Så bliver resultatet **51 og 51**, og en opdatering er gået tabt. Det sker sjældent i så lille et program, men det **kan** ske. Den del af koden, hvor delt data ændres, kaldes en **critical section**, og den skal beskyttes med fx en **mutex** (det kommer i `ipc-code`).

## Oversættelse

Threads kræver pthread-biblioteket:

```sh
gcc threads.c -o threads -pthread
```

## User-level vs. kernel-level threads (teori)

- **Kernel-level threads:** kernen kender hver thread og scheduler dem hver for sig. De kan køre parallelt på flere kerner, og hvis én blokerer (fx venter på disk), kan de andre køre videre. Det er det, pthreads giver på Linux og macOS.
- **User-level threads:** et bibliotek i selve programmet håndterer threadsene, og kernen ser kun én proces. Det er meget hurtigt at skifte imellem dem, men de kan ikke køre parallelt, og hvis én laver et blokerende syscall, går hele processen i stå.

---

# Del 2: Scheduling

## Problemet

En computer har måske 8 CPU-kerner, men der kører hundredvis af processer og threads. Hver kerne kan kun køre **én ting ad gangen**. Den del af kernen, der bestemmer **hvem der må køre, på hvilken kerne, og hvor længe**, hedder **scheduleren**.

Det er scheduleren, der gør, at rækkefølgen af outputtet i `3-fork.c` og `threads.c` ikke er fast. Du ved ikke, hvem der kører først.

## Procestilstande

En proces (eller thread) er altid i én af disse tilstande:

```
           admitted                  exit
   NEW ──────────────► READY ◄──┐   ┌──────► TERMINATED
                         │      │   │
              scheduler  │      │ afbrudt (tiden er gået)
              vælger den ▼      │   │
                       RUNNING ─┘───┘
                         │
          venter på I/O, │            ▲
          sleep(), read()▼            │ I/O er færdig
                       BLOCKED ───────┘ (går tilbage til READY)
```

- **New:** ved at blive oprettet.
- **Ready:** klar til at køre og venter kun på at få CPU'en. Står i **ready-køen**.
- **Running:** kører lige nu på en CPU.
- **Blocked / Waiting:** venter på noget andet end CPU'en, fx tastatur (`getchar`), disk, netværk eller `sleep`. Den kan ikke køre, selvom CPU'en er ledig.
- **Terminated:** færdig.

Scheduleren vælger altid blandt processerne i **ready**-køen.

## Context switch

Når CPU'en skifter fra én proces til en anden, skal kernen:

1. gemme den gamle proces' registre og program counter i dens **PCB** (Process Control Block, kernens "kartotekskort" for processen),
2. indlæse den nye proces' registre fra dens PCB,
3. ved processkift også skifte hukommelseskort (adresserum).

Det tager tid, hvor der ikke laves "rigtigt" arbejde, så det er **overhead**. Skift mellem threads i samme proces er billigere, fordi trin 3 kan springes over.

## Preemptive vs. non-preemptive

- **Non-preemptive (kooperativ):** en proces kører, indtil den selv giver slip, dvs. bliver færdig eller blokerer. En uendelig løkke kan derfor låse CPU'en.
- **Preemptive:** kernen kan **tage CPU'en fra** en proces, typisk når en timer-interrupt siger, at dens tid er gået. Alle moderne styresystemer er preemptive.

## CPU-bound vs. I/O-bound

- **CPU-bound:** regner hele tiden og bruger lange CPU-perioder (fx videoencoding).
- **I/O-bound:** bruger kort tid på CPU'en og venter derefter på I/O (fx en teksteditor, der venter på tastetryk).

En god scheduler giver I/O-bound processer hurtig adgang, så systemet føles responsivt.

## Hvordan måler man en god scheduler?

| Mål | Definition | Vil have den |
|---|---|---|
| **Turnaround time** | færdig-tidspunkt − ankomsttid | lav |
| **Waiting time** | tid brugt i ready-køen = turnaround − CPU-tid | lav |
| **Response time** | første gang den kører − ankomsttid | lav (vigtigt for interaktive programmer) |
| **Throughput** | antal færdige jobs pr. tidsenhed | høj |
| **CPU utilization** | andel af tiden CPU'en arbejder | høj |
| **Fairness** | alle får en rimelig andel | ingen sulter |

Målene trækker ofte i hver sin retning. Man kan ikke optimere alt på én gang.

---

## Scheduling-algoritmer

Eksemplet nedenfor bruger tre processer, der **alle ankommer til tid 0**:

| Proces | CPU-tid (burst) |
|---|---|
| P1 | 8 |
| P2 | 4 |
| P3 | 2 |

### FCFS: First-Come, First-Served

Den simpleste algoritme: kør processerne i den rækkefølge, de ankom, hver til den er færdig. Den er **non-preemptive**, ligesom en kø i supermarkedet.

```
| P1                     | P2         | P3   |
0                        8            12     14
```

| | P1 | P2 | P3 | Gennemsnit |
|---|---|---|---|---|
| Turnaround | 8 | 12 | 14 | 11,33 |
| Waiting | 0 | 8 | 12 | 6,67 |
| Response | 0 | 8 | 12 | 6,67 |

**Problem, convoy effect:** én lang proces forrest får alle de korte bag sig til at vente, ligesom når én kunde med en fyldt vogn står foran dig, der kun har en mælk.

### SJF: Shortest Job First

Kør altid den korteste proces først.

```
| P3   | P2         | P1                     |
0      2            6                        14
```

| | P1 | P2 | P3 | Gennemsnit |
|---|---|---|---|---|
| Turnaround | 14 | 6 | 2 | 7,33 |
| Waiting | 6 | 2 | 0 | 2,67 |

- SJF er **beviseligt optimal for gennemsnitlig waiting time** (når alle ankommer samtidig).
- **Problem 1:** man kender sjældent på forhånd, hvor lang tid en proces skal bruge. I praksis gætter man ud fra historikken.
- **Problem 2, starvation:** hvis der hele tiden kommer nye korte jobs, kommer et langt job aldrig til.

**SRTF (Shortest Remaining Time First)** er den preemptive udgave. Hvis der ankommer en ny proces med kortere *resterende* tid end den, der kører, bliver den kørende afbrudt.

### Round Robin (RR)

Hver proces får et lille tidsstykke, et **quantum** (time slice). Når tiden er gået, ryger processen bagerst i køen, og den næste kommer til. RR er **preemptive**.

Med quantum = 2:

```
| P1 | P2 | P3 | P1 | P2 | P1 | P1 |
0    2    4    6    8    10   12   14
```

(P3 er færdig ved 6, P2 ved 10 og P1 ved 14.)

| | P1 | P2 | P3 | Gennemsnit |
|---|---|---|---|---|
| Turnaround | 14 | 10 | 6 | 10 |
| Response | 0 | 2 | 4 | **2** |

- **Fordel:** meget god **response time** og fair, fordi alle hurtigt kommer til. Godt til interaktive systemer.
- **Valg af quantum:**
  - **For stort**, så bliver det til FCFS.
  - **For lille**, så går al tiden med context switches (overhead).

### Priority scheduling

Hver proces har en **prioritet**, og den med højest prioritet kører først. Den kan være preemptive eller ej.

- **Problem, starvation:** processer med lav prioritet kommer måske aldrig til.
- **Løsning, aging:** jo længere en proces har ventet, jo mere stiger dens prioritet.

(SJF er i virkeligheden priority scheduling, hvor prioriteten er "kort burst".)

### MLFQ: Multi-Level Feedback Queue

Der er flere køer med forskellig prioritet, og hver kø kører typisk Round Robin. Reglerne er nogenlunde:

1. En ny proces starter i den **øverste** kø (højest prioritet, kort quantum).
2. Hvis den bruger hele sit quantum (opfører sig CPU-bound), **rykker den ned** en kø.
3. Hvis den giver slip før tid (opfører sig I/O-bound / interaktivt), **bliver den oppe**.
4. Med jævne mellemrum flyttes alle op til toppen igen (**priority boost**), så ingen sulter.

Fordelen er, at MLFQ **lærer** hvilke processer der er interaktive og hvilke der er tunge regnejobs, uden at man skal kende CPU-tiden på forhånd. Den tilnærmer SJF og giver samtidig god response time.

### Linux i praksis

Linux brugte i mange år **CFS (Completely Fair Scheduler)**, og nyere versioner bruger **EEVDF**. Grundidéen i begge er at give hver proces en fair andel af CPU-tiden og prioritere den, der har fået mindst. Prioritet styres med `nice`-værdien (`nice -n 10 ./program` sænker prioriteten).

---

## Opsummering

| Algoritme | Preemptive? | Styrke | Svaghed |
|---|---|---|---|
| FCFS | Nej | Simpel | Convoy effect |
| SJF | Nej | Optimal gns. waiting time | Kræver kendt CPU-tid, starvation |
| SRTF | Ja | Endnu bedre turnaround | Samme som SJF, flere switches |
| Round Robin | Ja | God response time, fair | Dårlig turnaround, afhænger af quantum |
| Priority | Begge | Vigtige jobs først | Starvation (løses med aging) |
| MLFQ | Ja | Lærer adfærd, god balance | Kompleks at tune |

**Begreber, der ofte kommer til eksamen:**

- Proces vs. thread: hvad deles (heap, globale, filer), og hvad er privat (stak, registre, PC).
- Hvorfor `processes.c` giver 51/51 og forskellige PID'er, mens `threads.c` giver 51/52 og samme PID.
- Race condition og critical section.
- Procestilstande (ready / running / blocked) og hvornår man skifter mellem dem.
- Context switch og hvorfor thread-skift er billigere.
- Beregn turnaround, waiting og response time for FCFS, SJF og RR ud fra en tabel, og tegn Gantt-diagrammet.
- Starvation og aging.
- Hvad et for stort eller for lille quantum i RR gør.
