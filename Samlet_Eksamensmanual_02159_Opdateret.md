# Samlet Eksamensmanual til 02159 Operating Systems (Modul 1–6 & Tillæg)

Dette samlede opslagsværk forener alle seks moduler i kurset *02159 Operating Systems* i ét samlet dokument til brug under den 4-timers skriftlige eksamen. Manualen dækker både teoretiske begreber, hardware-arkitektur, C-kodeeksempler med POSIX-systemkald, regneformler samt færdige mønsterbesvarelser og dispositioner til 2025-eksamenssættet.

## Overblik over moduler og eksamensopgaver

Nedenstående oversigt hjælper med at navigere hurtigt mellem kursets seks hovedområder og finde de tilhørende opgavetyper fra 2025-eksamenssættet (`2025-a.pdf`).

| Del | Hovedemne | Centrale begreber & mekanismer | Tilhørende 2025-opgaver |
| :--- | :--- | :--- | :--- |
| **Modul 1** | Fundament, Hardware & OS-strukturer | Kernel/user mode, `trap`, systemkald (`0644`), busser, mikrokerne vs. monolitisk | A.1, A.14 |
| **Modul 2** | Processer, Systemkald, Scheduling & Tråde | `fork()`, `waitpid()`, `execl()`, `mmap()`, preemptive scheduling, `pthread_create/join` | A.5, A.6, A.7, A.8 |
| **Modul 3** | Hukommelseshåndtering | Base/limit, paging, offset-regning, TLB, page faults, FIFO, Clock, NFU, Aging, thrashing | A.3, A.4 |
| **Modul 4** | IPC, Synkronisering & Multiprocessorer | Signaler (`kill`), pipes, race conditions, mutex, semaphores, deadlocks, TSL, spinlocks | A.2, A.9, A.12, A.13, A.15 |
| **Modul 5** | I/O-systemer, DMA & Indlejret Hardware | Programmed I/O, interrupts, DMA, I/O-softwarens 4 lag, ADXL362 (SPI, FIFO, `INT1`/`INT2`) | A.10, A.11 |
| **Modul 6** | Distribuerede Systemer, Protokoller & Del B | Protokolstakke, encapsulation, TCP vs. UDP, sockets, *network byte order* | A.16, B.1, B.2, B.3 |
| **Tillæg A** | Klassiske Eksamensfælder & Skarpe Definitioner | `fork()`/`execve()`/`waitpid()`, zombie vs. orphan, `pthread_yield()`, Working Set, cirkulær venten, I/O-lag, `htonl()` vs. `INADDR_ANY` | Alle Del A-fælder |
| **Tillæg B** | Del B-Opskrift & Ekstra Mønsterbesvarelser | 4-trins opskrift, Kode-sandkasse (processer + `pipe` + `SIGKILL`), Højhastigheds-datalogger (DMA + Producer-Consumer) | Del B (12 point) |
| **Tillæg C** | C-Kodeappendix: 4 Eksamensnære Øvelser | Komplette skabeloner med løsninger: `fork`/`waitpid`, `pthread_mutex`, `pipe`/`dup2`, `alarm`/`kill` | C-kodeopgaver |

---

## Modul 1: Eksamensnoter til Fundament, Hardware & OS-strukturer

Dette notat samler alt eksamensrelevant stof fra Modul 1 (uge 1 og uge 2) baseret på kursusslides (`W1-Intro`, `W1-OS-Challenge`, `W2-Computers-OS-Structures`), Tanenbaums *Modern Operating Systems* (5. udgave, kapitel 1), kodeeksemplet `12-fd.txt` samt eksamenssættet fra december 2025 (`2025-a.pdf`). Fokus ligger på de begreber, afvejninger og mekanismer, der danner grundlag for resten af kurset og testes direkte til eksamen.

### 1. Eksamensformat og hvad Modul 1 tester

Den skriftlige eksamen i *02159 Operating Systems* varer 4 timer med alle hjælpemidler tilladt og giver maksimalt 100 point i alt, som beskrevet i 2025-eksamenssættet.

*   **Del A (Korte spørgsmål á 4 point):** Kræver et præcist svar samt en kort, skarp begrundelse på cirka 2–3 linjer.
*   **Del B (Lange spørgsmål á 12 point):** Kræver en dybere design- og analysebesvarelse på cirka en halv side, hvor eventuelle antagelser skal forklares kort.

Fra Modul 1 er det særligt **afvejningen mellem stabilitet og effektivitet i OS-strukturer** (især mikrokerner vs. monolitiske systemer), **user mode vs. kernel mode** og **systemkald (*trap*)**, der går igen i eksamensspørgsmålene.

---

### 2. Operativsystemets to kerneroller og Bare Metal

Ifølge Tanenbaum og forelæsningsslides fra uge 1 kan et operativsystem (OS) betragtes fra to forskellige vinkler: oppefra som en abstraktionsmaskine og nedefra som en ressourcestyrer. Begge roller er nødvendige, fordi fysisk hardware er besværlig at programmere direkte.

*   **Den udvidede maskine (Abstraktion — set oppefra):** Rå hardware præsenterer komplekse, inkonsistente grænseflader for programmøren. Operativsystemets opgave er at skjule denne kompleksitet og i stedet levere rene, ensartede abstraktioner — som Tanenbaum formulerer det, at omdanne *"awful hardware"* til *"beautiful abstractions"*. Den vigtigste abstraktion er **filen**, som skjuler fysiske diskblokke og controllere.
*   **Ressourcestyreren (Resource Manager — set nedefra):** OS'et fordeler computerens fysiske ressourcer (CPU, RAM, diske, I/O-enheder) sikkert og effektivt mellem konkurrerende programmer. Fordelingen (multiplexing) sker enten som **tidsmultiplexing** (programmer skiftes til at bruge en ressource, f.eks. CPU'en) eller **pladsmultiplexing** (ressourcen opdeles, f.eks. når flere programmer ligger i RAM samtidig).

> **Vigtig skelnen:** Brugergrænsefladen — hvad enten det er en tekstbaseret **shell** eller en grafisk brugergrænseflade (**GUI**) — er *ikke* en del af selve operativsystemet. Det er applikationer, der kører oven på OS'et og benytter dets systemkald. Hvis en computer kører direkte på hardwaren uden noget operativsystem, kaldes det **bare metal** eller **bare machine**.

---

### 3. Beskyttelse i CPU'en: Kernel Mode, User Mode og Systemkald

For at forhindre at almindelige programmer ødelægger systemet eller tilgår andres data, opdeler CPU'en (styret af et bit i *Program Status Word*, PSW) sin udførelse i to adskilte tilstande.

Nedenstående tabel opsummerer forskellen mellem de to tilstande og de afvejninger, der ligger bag opdelingen.

| Egenskab | Kernel Mode (Supervisor Mode) | User Mode |
| :--- | :--- | :--- |
| **Hvad kører her?** | Operativsystemets kerne (typisk). | Alle almindelige brugerprogrammer (inkl. shell og GUI). |
| **Hardware- og instruktionsadgang** | Fuld adgang til *alle* CPU-instruktioner og *al* hardware. | Begrænset delmængde af instruktioner; I/O og kontrol over hukommelsesbeskyttelse er forbudt. |
| **Formål** | At styre hardwaren, håndhæve regler og betjene systemkald. | **Stabilitet** (isolation mod fejl), **sikkerhed** i flerbrugersystemer og **håndhævelse af regler** (*management policies*). |
| **Omkostning** | Ingen ekstra skift, når koden allerede er i kernen. | Overgangen mellem user mode og kernel mode (via et systemkald) er omkostningsfuld i ydeevne. |

#### Hvordan fungerer et systemkald (`trap`)?
Når et program i user mode har brug for en beskyttet tjeneste — f.eks. at læse eller skrive til en fil — kan det ikke gøre det selv. I stedet kalder det en standardbiblioteksfunktion (f.eks. `read` eller `open`), som lægger argumenterne på stakken eller i registre og udfører en særlig **`trap`-instruktion** (f.eks. `syscall` på x86-64).

1.  **Pause og modeskift:** `trap`-instruktionen sætter brugerprogrammet på pause og skifter CPU'en fra user mode til **kernel mode**.
2.  **Dispatch i kernen:** Operativsystemet inspicerer parametrene, slår systemkaldsnummeret op i en intern tabel og kører den tilhørende serviceprocedure i kernen.
3.  **Retur til user mode:** Når arbejdet er udført, skifter CPU'en tilbage til user mode og genoptager brugerprogrammet ved instruktionen lige efter systemkaldet.

#### Praktisk kodeeksempel: Systemkald og `0644` (`12-fd.txt`)
I kursets kodeeksempel `12-fd.txt` ses det direkte, hvordan et C-program i user mode bruger POSIX-systemkald til at skrive både til terminalen og til en ny fil på disken:

```c
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>

int main(void) {

  dprintf(STDOUT_FILENO, "[%d] I print this in STDOUT (fd = %d) \n", getpid(), STDOUT_FILENO);

  dprintf(STDERR_FILENO, "[%d] I print this in STDERR (fd = %d) \n", getpid(), STDERR_FILENO);

  int fd = open("./temp.txt", O_WRONLY | O_CREAT, 0644);

  dprintf(fd, "[%d] I print this in file (fd = %d) \n", getpid(), fd);

  close(fd);

  return 0;
}
```

Eksemplet illustrerer flere centrale OS-principper. Først skriver programmet til de to forudåbnede standard-abstraktioner `STDOUT_FILENO` (file descriptor 1) og `STDERR_FILENO` (file descriptor 2). Derefter kaldes `open("./temp.txt", O_WRONLY | O_CREAT, 0644)`: fordi flaget `O_CREAT` er angivet, kan OS'et blive nødt til at oprette filen, hvis den ikke findes i forvejen.

Det tredje argument, `0644`, angiver filens beskyttelsesrettigheder (*file permissions*) i **oktal** notation (8-talssystemet, markeret med det foranstillede `0` i C). Som vist i uge 4-slides består UNIX-filrettigheder af 9 bit opdelt i tre grupper á 3 bit — én gruppe for **ejeren (User)**, én for **gruppen (Group)** og én for **alle andre (Other)** — hvor hver gruppe består af `r` (læs = 4), `w` (skriv = 2) og `x` (kør = 1):

*   **`6` (`110` binært = `4 + 2`):** Ejeren får læse- og skriverettigheder (`rw-`).
*   **`4` (`100` binært = `4`):** Gruppen får kun læserettigheder (`r--`).
*   **`4` (`100` binært = `4`):** Alle andre får kun læserettigheder (`r--`).

Grunden til at bruge `0644` er altså, at ejeren skal kunne både læse og skrive i den nyoprettede tekstfil, mens andre brugere kun må læse den — og ingen har brug for at køre filen som et program (`x`).

---

### 4. Hardware-fundamentet: Cache, Busser, I/O og Interrupts

Uge 2-slides (`W2-Computers-OS-Structures`) og Tanenbaums kapitel 1.3 gennemgår den hardwareforståelse, som er nødvendig for at designe og optimere et operativsystem.

#### CPU, Cache og Busser
Moderne flerkernede processorer (f.eks. quad-core) har hver deres private **L1-cache** på kernen, mens **L2-cachen** enten kan være delt mellem kernerne eller privat pr. kerne. CPU'en rummer desuden en **MMU (Memory Management Unit)** til adresseoversættelse. På Linux kan den konkrete cachestruktur inspiceres med kommandoer som `lscpu` eller `getconf -a | grep -i cache`.

Komponenterne i computeren forbindes via **busser** (kommunikationslinjer), som klassificeres efter to akser:
*   **Serielle vs. parallelle busser:** En seriel bus overfører én bit ad gangen, mens en parallel bus overfører ét helt ord (f.eks. 32 bit) ad gangen.
*   **Dedikerede vs. delte (*shared*) busser:** En dedikeret bus forbinder kun to specifikke komponenter, mens en delt bus deles af flere enheder.

#### x86-PC vs. Indlejret Sensorsystem
Forelæsningsslides kontrasterer en klassisk x86-computer med et strømbesparende sensorsystem (**SPHERE wearable sensor**):
*   **x86-system:** CPU-kerner med privat og delt cache, GPU-kerner og hukommelsescontrollere til DDR3-RAM sidder i centrum. Via PCIe forbindes grafikkort, og via **DMI** forbindes CPU'en til en *Platform Controller Hub*, der samler SATA, USB 2.0/3.0, Gigabit Ethernet og PCIe/PCI-enheder.
*   **Sensorsystem (SPHERE):** Består af en **CC2650 System-on-Chip** og et **ADXL362-accelerometer**. Her er en **ARM Cortex-M3** (hoved-CPU), en **ARM Cortex-M0** (radiokerne), ROM, 128 KB Flash, 8 KB cache, 20 KB SRAM, timere, 32-kanals µDMA og en dedikeret sensor-controller samlet på én enkelt chip.

#### I/O-enheder, Controllere og de tre I/O-metoder
En I/O-enhed styres fysisk af en **controller** (en minichip med egne registre og evt. intern hukommelse), som modtager kommandoer fra OS'ets **enhedsdriver (*device driver*)**. Historisk måtte man genkompilere og relinke hele kernen for at tilføje en driver; senere indlæste OS'et drivere ved opstart, og i dag indlæses de dynamisk *on the fly* (**plug and play**).

OS'et kan tilgå controllerens registre enten via **memory-mapped I/O** (registrene mappes ind i systemets almindelige adressefelt) eller via specielle **`in/out`-instruktioner**. Selve dataoverførslen kan foregå på tre måder:

1.  **Busy Waiting (Programmeret I/O):** CPU'en sender en kommando til controlleren og tjekker derefter i et tæt loop, om enheden er færdig. Det spilder CPU-tid.
2.  **Interrupt-drevet I/O:** CPU'en sender kommandoen og lader den ventende proces sove, så andre programmer kan køre. Når enheden er færdig, sender controlleren et **interrupt**, som afbryder CPU'en.
3.  **Direct Memory Access (DMA):** En speciel DMA-chip flytter hele blokke af data direkte mellem I/O-controlleren og RAM uden at involvere hoved-CPU'en for hver byte, og udløser først et interrupt, når hele blokken er overført.

#### Interrupt-forløbet trin for trin
Når et interrupt indtræffer, samarbejder hardware og software i en fast rækkefølge:

1.  **Hardware-signalering:** Disk- eller I/O-controlleren sender et signal til **interrupt-controlleren**, som aktiverer CPU'ens interrupt-linje og lægger enhedsnummeret på bussen.
2.  **Hardware-reaktion i CPU'en:** CPU'en gemmer den aktuelle programtæller (PC) og PSW på stakken, skifter til **kernel mode** og bruger enhedsnummeret som indeks i **interrupt-vektortabellen** for at finde adressen på den rette *interrupt handler*.
3.  **Interrupt handler & retur:** Handleren gemmer de øvrige registre (typisk i procestabellen), aflæser enhedens status og håndterer data. Til sidst gendannes konteksten, og CPU'en returnerer til den første ikke-udførte instruktion i det afbrudte program.

---

### 5. OS-strukturer: Afvejningen mellem stabilitet og effektivitet

Et centralt designspørgsmål i uge 2 og Tanenbaum kapitel 1.7 er, hvor grænsen mellem kernel mode og user mode skal trækkes for OS'ets egne tjenester. Valget indebærer et direkte **trade-off mellem stabilitet og effektivitet**.

Tabellen herunder sammenligner de centrale OS-strukturer fra pensum.

| OS-struktur | Opbygning | Fordele | Ulemper |
| :--- | :--- | :--- | :--- |
| **Monolitisk system** | Hele OS'et kører som ét stort program i kernel mode; tjenester kalder hinanden direkte. | **Meget effektivt** (ingen overhead fra modeskift eller beskedudveksling internt i OS'et). | **Lav stabilitet** (én fejlbehæftet driver kan vælte hele systemet); ufleksibelt (udvidelser kræver genopbygning af kernen, dog med mulighed for dynamisk indlæste moduler/DLL'er). |
| **Lagdelt system (Layered)** | Organiseret i et hierarki af lag/ringe (f.eks. Ring 0 for kerne til Ring 3 for applikationer). | **Høj fleksibilitet** og nemt at udvide, så længe grænsefladerne overholdes. | **Lav effektivitet** (ydre lag skal gennem flere lag/kald for at nå indre ressourcer); svært at definere lagene skarpt. |
| **Mikrokerne (Microkernel)** | Minimal kerne i kernel mode (basal proces-/hukommelsesstyring og message passing); øvrige tjenester og drivere kører som separate processer i user mode. | **Høj stabilitet** (en fejl i en driver crasher kun driveren, ikke hele OS'et) og **høj fleksibilitet** (ingen genopbygning af kernen). | **Højt overhead** fra konstant beskedudveksling (IPC) og kontekstskift mellem user mode og kernel mode. |
| **Hybrid-systemer** | Kombinerer træk fra monolitiske systemer og mikrokerner i praksis. | Balancerer ydeevne og modularitet til kommercielle systemer. | Kompleks arkitektur (eksempler: **NT-kernen** i Windows/Xbox og **XNU-kernen** i macOS/iOS/watchOS). |

#### Dybdeeksempel: MINIX 3 som mikrokerne
Tanenbaum bruger **MINIX 3** som skoleeksempel på en mikrokerne. Selve kernen i kernel mode udgør kun omkring 15.000 linjer C-kode og 1.400 linjer assembler, som udelukkende håndterer interrupts, processer, scheduling og beskedudveksling. Alle enhedsdrivere og servere (filserver, procesmanager og en *reincarnation server*, der overvåger og genstarter fejlbehæftede drivere) kører i **user mode**. Da driverne ikke har direkte adgang til I/O-porte, må de bede kernen om at skrive til portene, så kernen kan kontrollere rettighederne — en fejlbehæftet lyddriver kan derfor aldrig ved et uheld overskrive disken.

*(Derudover nævner Tanenbaum i kapitel 1.7 også klient-server-modellen, virtuelle maskiner med hypervisors samt exokernels/unikernels, hvor en minimal LibOS kompileres direkte med én applikation).*

---

### 6. OS Challenge og eksamenstræning (Opgave A.1)

#### OS Challenge (Uge 1)
I kursets obligatoriske gruppeprojekt skal I skrive en hurtig serverapplikation i **C** på **Linux**, som kommunikerer over TCP-sockets (med *little-endian* lokalt og *big-endian* på netværket). Førsteprioritet er **pålidelighed** (korrekte svar), og andenprioritet er lav svartid målt som et vægtet gennemsnit af svartid ($l_i$) ganget med opgavens prioritet ($p_i$):

$$\text{score} = \frac{1}{\text{total}} \sum_{i=1}^{\text{total}} l_i p_i$$

#### Eksamensspørgsmål A.1 fra 2025-sættet (4 point)
> *"What is the key advantage of microkernel operating systems compared to monolithic operating systems? Explain briefly your answer."*

**Modelbesvarelse (2–3 linjer, 4 point):**
Hovedfordelen ved en mikrokerne er **højere stabilitet (pålidelighed)** og fleksibilitet. Fordi ikke-kritiske OS-tjenester som enhedsdrivere og filsystemer kører som isolerede processer i **user mode** i stedet for **kernel mode**, vil en fejl i en driver kun få den pågældende komponent til at gå ned og ikke crashe hele operativsystemet — i modsætning til et monolitisk system, hvor alt kører i kernel mode.

#### Eksamenstjekliste til Modul 1
Før du går videre til Modul 2, bør du kunne svare sikkert på følgende uden at slå op:
1.  Hvad er forskellen på **user mode** og **kernel mode**, og hvorfor betaler vi prisen for at skifte mellem dem?
2.  Hvad sker der trin for trin, når et program laver et **systemkald (`trap`)**, og når hardwaren udløser et **interrupt**?
3.  Hvad betyder de tre cifre i oktale filrettigheder som **`0644`**?
4.  Hvordan adskiller **busy waiting**, **interrupt-drevet I/O** og **DMA** sig fra hinanden i CPU-forbrug?
5.  Hvad er det centrale **trade-off** mellem et **monolitisk** OS og en **mikrokerne**?

---

## Modul 2: Eksamensnoter til Processer, Systemkald, Scheduling og Tråde

Dette opslagsværk dækker det centrale stof fra kursets uge 4 samt de tilhørende C-kodeeksempler og opgavetyper fra 2025-eksamen. Dokumentet er struktureret til hurtig orientering under en skriftlig prøve, hvor oversigtstabeller, kodeanalyse-regler og mønsterbesvarelser gør det let at afkode både teoretiske spørgsmål og C-programmer med `fork()` og `pthread`.

---

### 1. Hurtig-opslag: Processer vs. Tråde og Centrale Systemkald

Når en eksamensopgave spørger til forskellen mellem processer og tråde, eller beder om at vælge arkitektur til en server, er den afgørende skillelinje **hukommelsesdeling og isolation**. Processer er parallelle enheder i adskilte adresserum, mens tråde er parallelle enheder i det samme adresserum.

Nedenstående tabel giver et samlet overblik over, hvad der er privat, og hvad der deles, samt hvilke konsekvenser det har for ydeevne og stabilitet i henhold til forelæsningsslides og Tanenbaum.

| Egenskab | Processer (`fork()`) | Tråde (`pthread_create()`) |
| :--- | :--- | :--- |
| **Adresserum & variabler** | Separat adresserum; ingen skrivbar hukommelse deles som standard (globale variabler og heap kopieres via *copy-on-write*). | Deler hele adresserummet, inklusive globale variabler, heap (`malloc`), åbne filer og child-processer. |
| **Privat kontekst** | Alt i procestabellen (registre, programtæller, stack, PID, åbne file descriptors). | Egen programtæller (PC), registre, stack og trådtilstand. |
| **Isolation & stabilitet** | Høj isolation; en fejl i én proces vælter ikke andre processer. | Ingen OS-beskyttelse mellem tråde; én tråds fejl (f.eks. overskrivning af stack eller crash) kan lægge hele processen ned. |
| **Oprettelse & kontekstskift** | Tungt; kræver oprettelse/skift af hukommelseskortlægning (memory map) og invalidering af cache. | Letvægt; markant hurtigere at oprette, afslutte og skifte imellem (især ved user-level tråde). |
| **Kommunikation (IPC)** | Kræver eksplicitte OS-mekanismer som `mmap(..., MAP_SHARED, ...)`, pipes eller signaler. | Direkte via delte variabler i hukommelsen, men kræver synkronisering (f.eks. `pthread_mutex_t`) mod *race conditions*. |

For at koble koden til styresystemets grænseflade er de vigtigste POSIX-systemkald og Pthreads-kald samlet i tabellen nedenfor.

| Kald | Kategori | Formål og returværdi |
| :--- | :--- | :--- |
| `fork()` | Processtyring | Kloner den kaldende proces. Returnerer `0` til barnet, barnets PID til forælderen og `-1` ved fejl. |
| `waitpid(pid, &status, opts)` | Processtyring | Blokerer forælderen, til barnet afslutter, henter exit-koden (`WEXITSTATUS(status)`) og fjerner barnet fra procestabellen. |
| `execl(...)` / `execve(...)` | Processtyring | Erstatter hele den nuværende proces' programbillede (*core image*) med en ny eksekverbar fil. Returnerer kun ved fejl. |
| `exit(status)` | Processtyring | Afslutter processen frivilligt og afleverer en statuskode (0–255) til forælderen. |
| `mmap(..., MAP_SHARED, ...)` | Hukommelse / IPC | Beder OS'et om et stykke ægte delt hukommelse på tværs af processer efter `fork()`. |
| `pthread_create(...)` | POSIX Tråde | Starter en ny tråd i samme adresserum, som udfører en angivet funktion. |
| `pthread_join(tid, ...)` | POSIX Tråde | Blokerer den kaldende tråd, indtil den angivne tråd afslutter (svarende til `waitpid` for processer). |
| `pthread_exit(NULL)` | POSIX Tråde | Afslutter den kaldende tråd og frigiver dens stack. |

---

### 2. Procesmodellen, Tilstande og POSIX-systemkald

En **proces** er et program under udførelse og fungerer som en beholder for al den information, der skal til for at køre programmet. På et system med én CPU afvikles processer *pseudo-parallelt*: scheduleren skifter hurtigt mellem dem via **kontekstskift**, hvor hver proces har sin egen logiske programtæller (PC), som indlæses i den fysiske PC under kørsel og gemmes i procestabellen ved skift.

#### Hukommelseslayout og Procestilstande
Hver UNIX-proces har sit eget virtuelle adresserum opdelt i tre segmenter med et ubrugt mellemrum (*gap*) imellem:
1. **Text-segment:** Selve programkoden (kan deles *read-only* mellem forælder og barn efter `fork()`, da den ikke ændres).
2. **Data-segment:** Globale og statiske variabler samt heapen, som vokser opad.
3. **Stack-segment:** Funktionskald og lokale variabler, som vokser nedad mod data-segmentet.

En aktiv proces befinder sig altid i én af tre tilstande i operativsystemets **procestabel**:
* **Running:** Processen bruger aktivt CPU'en i dette øjeblik.
* **Ready:** Processen er klar til at køre, men er midlertidigt sat på pause, mens en anden proces har CPU'en.
* **Blocked:** Processen kan ikke køre, før en ekstern hændelse indtræffer (f.eks. at input fra tastatur eller disk bliver klar).

#### Copy-on-Write, Zombie-processer og Orphan-processer
Når `fork()` kaldes i UNIX, skabes en eksakt kopi af forældreprocessen med identiske variabler, registre og åbne *file descriptors*, men i et **adskilt adresserum**. For at undgå at kopiere hele hukommelsen unødigt benytter moderne operativsystemer **copy-on-write**: forælder og barn deler de samme fysiske hukommelsessider, indtil en af dem forsøger at skrive til en side, hvorefter OS'et straks laver en privat kopi af netop den side.

Livscyklussen efter `fork()` afhænger af, hvem der afslutter først, og om forælderen rydder op:
* **Zombie-proces:** Et barn, der har afsluttet sin kørsel (`exit` eller `return`), men som stadig står i procestabellen, fordi forælderen endnu ikke har kaldt `waitpid()` for at aflæse dets exit-status.
* **Orphan-proces:** Et barn, hvis forælder er afsluttet før barnet selv. Operativsystemet (via `init`-processen eller systemets rodproces) overtager forældrerollen, så `getppid()` ændrer sig.

> **Huskeregel til shell-mønsteret (`fork` + `exec`):** Da `fork()` er den eneste måde at skabe en ny proces på i UNIX, og `exec()` overskriver kalderens egen kode, starter en shell nye programmer i to trin: først kloner den sig selv med `fork()`, hvorefter barnet kalder `execl()`/`execve()` for at indlæse det nye program, mens forælderen typisk kalder `waitpid()`. Hvis `exec()` lykkes, bliver kode efter `exec()`-linjen aldrig udført.

---

### 3. Kodeanalyse-opskrift: Sådan afkodes `fork()`-opgaver til eksamen

Ved kodeopgaver med `fork()` testes typisk antallet af processer, hvilke værdier variabler får i henholdsvis forælder og barn, samt om outputtets rækkefølge er deterministisk. Følgende fremgangsmåde sikrer mod de klassiske faldgruber:

1. **Tæl `fork()`-kald:** Husk at *alle* aktive processer på linjen udfører det næste `fork()`-kald. $N$ `fork()`-kald lige efter hinanden skaber $2^N$ processer i alt. Vær opmærksom på, at `fork()` også køres, selvom det står inde i en `if`-betingelse som `if (fork() == 0)`.
2. **Adskil grenene via returværdien:** I barnet er `fork() == 0`; i forælderen er `fork() > 0` (barnets PID). Kode efter `if/else` udføres af *begge* processer, medmindre en gren kalder `exit()`, `return` eller `exec()`.
3. **Tjek hukommelsestypen:** Lokale variabler, globale variabler og `malloc`-allokeret hukommelse er **private** efter `fork()`. Kun hukommelse allokeret med `mmap(..., MAP_SHARED, ...)` deles mellem forælder og barn.
4. **Tjek synkronisering for rækkefølge:** Hvis forælderen ikke kalder `waitpid()` før sin `printf`, kører forælder og barn (pseudo-)parallelt, og rækkefølgen af deres udskrifter er **ikke** garanteret.

Kursets gennemgåede kodeeksempler illustrerer hver sin variant af disse regler:

| Kodeeksempel | Mekanisme i fokus | Adfærd og eksamenspointe |
| :--- | :--- | :--- |
| `3-fork.txt` | Lokale variabler (`counter`) | Både forælder og barn starter med `counter = 100` og tæller uafhængigt op fra `101` til `105`. Udskriftsrækkefølgen mellem dem er ikke deterministisk. |
| `4-fork-global.txt` | Global pointer + `malloc` | Selvom `int *A` er global og allokeret på heapen med `malloc` før `fork()`, har processerne adskilte adresserum; begge ændrer `*A` fra `50` til `51` og printer `A = 51`. |
| `5-fork-shared.txt` | `mmap(..., MAP_SHARED, ...)` | OS'et opretter ægte delt hukommelse. Den ene proces lægger `1` til (`51`), og den næste lægger `1` til (`52`) — dog med risiko for *race condition* uden lås. |
| `6-fork-orph.txt` | Orphan-proces (`getppid()`) | Forælderen sover 1 sek. og dør; barnet sover 2 sek. Når barnet vågner, er det blevet *orphan*, og `getppid()` returnerer en ny forælder-PID. |
| `7-wait.txt` | `waitpid()` & `WEXITSTATUS` | Forælderen blokerer i `waitpid(pid, &child_status, 0)`, indtil barnet returnerer `58`, og henter exit-koden ud med `WEXITSTATUS(child_status)`. |
| `10-exetxt.txt` | `fork()` + `execl()` | Barnet erstatter sin kode med `/bin/ls`. Linjen `printf("execl fail");` lige efter `execl()` køres aldrig, fordi programbilledet er overskrevet. |

---

### 4. Process Scheduling og Quantum Trade-offs

Scheduleren bestemmer, hvilken *Ready*-proces der får CPU'en næste gang (typisk efter `fork`, `exit`, når en proces blokerer på I/O, eller når en blokeret proces bliver klar igen).

#### Preemptive vs. Non-preemptive Scheduling
Den grundlæggende forskel på scheduling-modeller handler om, hvorvidt operativsystemet kan tvinge en kørende proces til at give slip på CPU'en:
* **Non-preemptive scheduling:** En kørende proces beholder CPU'en, indtil den selv afslutter, blokerer på I/O eller frivilligt giver slip. Risikoen er, at én CPU-tung eller fejlbehæftet proces kan monopolisere CPU'en og sulte andre processer.
* **Preemptive scheduling:** OS'et bruger hardwarens **clock interrupt** til at afbryde en kørende proces efter et fast tidsinterval (*time quantum*). Hovedfordelen er, at ingen enkelt proces kan blokere systemet, hvilket sikrer retfærdig CPU-deling og hurtig responstid for interaktive og I/O-tunge opgaver.

#### Centrale Scheduling-algoritmer
Forelæsningsslides og Tanenbaum gennemgår følgende algoritmer:
* **First-Come, First-Served (FCFS – non-preemptive):** Processer køres i den rækkefølge, de ankommer i en FIFO-kø. Simpelt, men lange CPU-tunge jobs blokerer for korte jobs.
* **Shortest Job First (SJF – non-preemptive):** Vælger det job med kortest forventet køretid først, hvilket minimerer den gennemsnitlige *turnaround time*, men kræver at man kender jobbenes varighed på forhånd.
* **Round-Robin (preemptive):** Alle *Ready*-processer står i en FIFO-kø, og hver proces får et fast *time quantum* $q$. Hvis processen ikke er færdig efter $q$, afbrydes den og sættes bagerst i køen; blokerer den før tid, skiftes der straks. Eksempel fra slides med `A = 8 ms`, `B = 4 ms`, `C = 2 ms` og `quantum = 2 ms` giver afviklingsrækkefølgen `A | B | C | A | B | A | A`.
* **Priority Scheduling:** Processer tildeles et prioritetsnummer, og scheduleren vælger altid den højeste prioritet (ofte organiseret som *priority groups* med Round-Robin inden for hver gruppe). I Linux kan brugere frivilligt sænke prioriteten med `nice` (f.eks. `nice -n 10`), og dynamisk prioritet kan sættes til $1/f$, hvor $f$ er andelen af det brugte quantum. I Linux findes 140 interne prioritetsniveauer (0–99 til *real-time* klasser som FIFO/Round-Robin, 100–139 til almindelige *timesharing*-opgaver).
* **Lottery & Fair-share Scheduling:** Ved *lottery scheduling* får processer lodsedler, og næste proces trækkes tilfældigt (kooperative processer kan udveksle lodder). Ved *fair-share scheduling* tages der højde for, hvilken bruger der ejer processerne, så én bruger med mange processer ikke udkonkurrerer andre brugere.

#### Quantum Trade-off (Vigtigt regneeksempel)
Valget af *time quantum* er en klassisk balancegang mellem CPU-effektivitet og responstid:
* **For kort quantum:** Giver for mange kontekstskift og højt administrativt overhead. Hvis et kontekstskift tager 1 ms (lagring af registre, skift af memory map, cache-invalidering) og quantum er 4 ms, spildes $1 / (4 + 1) = 20\%$ af CPU-tiden på administration.
* **For langt quantum:** Giver dårlig svartid for korte, interaktive forespørgsler (systemet opfører sig næsten som FCFS).
* **Kompromis:** Tanenbaum angiver et *quantum* på omkring **20–50 ms** som et fornuftigt kompromis i interaktive systemer.

---

### 5. Tråde, Pthreads og Kritiske Regioner

Multithreading introducerer et andet lag af (pseudo-)parallelisme inde i den enkelte proces. Alle tråde i samme proces deler hukommelse, men afvikler hver sin strøm af instruktioner. Det udnyttes typisk i en webserver med én *dispatcher*-tråd, der tager imod netværksforbindelser og fordeler arbejdet til *worker*-tråde, som alle har hurtig adgang til den samme side-cache.

#### User-level vs. Kernel-level Tråde
Hvor trådene administreres, har direkte betydning for både fart og blokering:
* **User-level tråde:** Kernen kender ikke til trådene, men giver hele processen ét *quantum*. Processens eget *run-time*-bibliotek styrer trådene *non-preemptivt* inden for dette quantum. Skift mellem user-level tråde tager kun en håndfuld maskininstruktioner (ekstremt hurtigt), men hvis én tråd blokerer på et I/O-systemkald, blokerer kernen **hele processen**.
* **Kernel-level tråde:** Kernen vedligeholder en tråd-tabel og scheduler hver enkelt tråd direkte. Hvis én tråd blokerer på I/O, kan kernen straks køre en anden tråd fra samme proces. Ulempen er, at oprettelse og skift mellem kernel-level tråde kræver systemkald og er væsentligt langsommere.

#### Pthreads-kodeeksempler: Fra `malloc` til Race Conditions og Mutex
Kursets `pthread`-eksempler demonstrerer både fordelen ved delt hukommelse og nødvendigheden af synkronisering:

* **`threads.txt` (Delt heap):** `main` allokerer `*A = 50` med `malloc` og starter en tråd med `pthread_create`. Både `main` og den nye tråd udfører `*A = *A + 1`. Fordi tråde deler adresserum, peger `A` på den samme fysiske variabel, så udskrifterne bliver `A = 51` og `A = 52` (i modsætning til `4-fork-global.txt`, hvor begge processer printede `51`). Til sidst venter `main` med `pthread_join(tid, NULL)`.
* **`2-threads_plain.txt` (Race condition):** To tråde (`deposit` og `withdraw`) ændrer den delte globale variabel `balance` 100.000 gange hver med `+1` og `-1`. Uden lås ender `balance` ofte **ikke** på `0`, fordi `balance = balance + 1` består af flere CPU-instruktioner (læs, læg til, skriv). Når scheduleren skifter tråd midt i operationen, overskriver trådene hinandens opdateringer (*race condition*).
* **`3-threads_lotxtk.txt` (Defekt software-lås):** Koden forsøger at beskytte den kritiske region med `while(lock == LOCKED); lock = LOCKED;`. Det fejler stadig, fordi der er et tidsvindue mellem at aflæse `lock == UNLOCKED` og sætte `lock = LOCKED` — hvis begge tråde tjekker `lock` samtidig før nogen når at sætte den, går begge ind i den kritiske region.
* **`4-threads_mutex.txt` (Korrekt løsning med mutex):** Ved at bruge `pthread_mutex_init(&lock, NULL)`, `pthread_mutex_lock(&lock)` og `pthread_mutex_unlock(&lock)` sikres atomisk adgang til den kritiske region. Kun én tråd kan holde låsen ad gangen, så `Balance` bliver garanteret `0`.

---

### 6. Eksamenstræning: Mønsterbesvarelser fra 2025-sættet

Her er strukturerede mønstersvar og dispositioner til de opgaver fra 2025-eksamen, der tester Modul 2. I Del A skal svarene holdes korte og præcise på 2–3 linjer.

#### Del A: Korte spørgsmål (4 point pr. opgave)

**Opgave A.5 (`fork()` inde i `if`):**
Kode med global `int counter = 1;`, hvor `if (fork() == 0) { child(); }` lægger 1 til i barnet og kalder `exit(0)`, mens forælderen kalder `waitpid(-1, NULL, 0); counter++; printf("%d\n", counter);`.
> **Mønstersvar:** Koden printer **`2`**. `fork()` køres inde i `if`-betingelsen og opretter en child-proces med sit eget adresserum. Barnet tæller sin egen kopi af `counter` op til `2` og afslutter med `exit(0)` uden at printe; forælderens `counter` er upåvirket (`1`), så efter `waitpid()` lægger forælderen `1` til og printer `2`.

**Opgave A.6 (`pthread_join` inde i `for`-løkke):**
En `for`-løkke fra `i = 1` til `5` kalder `pthread_create(..., &i)` efterfulgt af `pthread_join(...)` inde i samme løkke.
> **Mønstersvar:** Koden printer **`1, 2, 3, 4, 5`** (ét tal pr. linje), og rækkefølgen er **altid den samme**. Da `pthread_join` står inde i `for`-løkken, blokerer `main`-tråden og venter på, at hver tråd afslutter, før løkken går videre og opretter den næste tråd. Trådene kører derfor sekventielt én ad gangen.

**Opgave A.7 (`pthread_join` i separat løkke):**
1000 tråde oprettes i én `for`-løkke, som hver kører `A++` 1000 gange på den globale variabel `int A = 0`, hvorefter en separat `for`-løkke kalder `pthread_join`.
> **Mønstersvar:** Koden vil højst sandsynligt printe et tal **mindre end 1.000.000**. Fordi `pthread_join` først kaldes i en separat løkke efter alle 1000 tråde er oprettet, kører trådene samtidigt uden synkronisering (ingen mutex) på den delte globale variabel `A`. Det fører til *race conditions*, hvor tråde overskriver hinandens opdateringer, så optællinger går tabt.

**Opgave A.8 (To `fork()`-kald efter hinanden):**
`main` kalder `fork(); fork(); printf("a\n"); exit(0);`.
> **Mønstersvar:** Bogstavet **`a`** bliver printet **4 gange**. Det første `fork()`-kald opretter ét barn (2 processer i alt), og begge disse processer udfører det andet `fork()`-kald, hvilket skaber i alt $2^2 = 4$ processer, der alle når `printf("a\n")`.

**Opgave A.14 (Preemptive vs. non-preemptive scheduling):**
> **Mønstersvar:** Hovedfordelen ved *preemptive* scheduling er, at én CPU-tung eller hængende proces ikke kan monopolisere CPU'en og sulte andre processer. Ved at bruge periodiske *clock interrupts* til at afbryde processer efter et *time quantum* sikrer OS'et retfærdig CPU-deling og bedre responstid for interaktive og I/O-tunge opgaver.

#### Del B: Dispositioner til lange designspørgsmål (12 point pr. opgave)

**Opgave B.1 – Scheduler-design til OS Challenge med variabel sværhedsgrad:**
Når indkommende forespørgsler har variabel sværhedsgrad (forskellen mellem start og slut er ikke konstant), og målet i OS Challenge er at minimere den vægtede gennemsnitlige svartid ($l_i \cdot p_i$), bør svaret argumentere ud fra kursets scheduling-teori:
* **Undgå ren FCFS:** I ren FCFS vil tunge forespørgsler blokere for korte, hurtige forespørgsler og øge den samlede ventetid markant.
* **Prioritering og Shortest Job First / Priority Groups:** Hvis opgavens sværhedsgrad (intervalstørrelsen) og prioritet ($p_i$) kendes ved modtagelse, kan man kombinere **Priority Scheduling** (høj prioritet $p_i$ først) med **SJF** (korte opgaver først inden for samme prioritet) eller **Preemptive Round-Robin / Priority Groups**, så hurtige opgaver ikke venter på tunge beregninger.
* **Flere worker-tråde:** På en flerkernet maskine fordeles indkommende opgaver fra en prioriteret kø til en pool af *worker*-tråde, så tunge opgaver ikke blokerer alle kerner.

**Opgave B.2 – DNS-server: Processer vs. Tråde:**
Besvarelsen struktureres i tre sammenhængende trin, der dækker teori, arkitekturvalg og håndtering af risici:
1. **Opsummering af fordele/ulemper:** Brug punkterne fra afsnit 1 (processer giver isolation/stabilitet men højt oprettelses- og skifteoverhead samt behov for eksplicit IPC; tråde giver delt hukommelse og lavt overhead, men ingen isolation og behov for synkronisering).
2. **Valg til DNS-server:** Vælg **multiple tråde** (typisk en *dispatcher*-tråd + en pool af *worker*-tråde, svarende til webserver-modellen i slides). Begrundelsen er, at hundredvis af samtidige klienter kræver hurtig oprettelse/håndtering, og at alle workers skal slå op i og opdatere den samme **lokale DNS-cache** hurtigt uden dyr IPC eller duplikering af cachen på tværs af processer. Når en tråd blokerer på netværks-I/O mod en højere DNS-server (ved *cache miss*), kan andre kernel-level tråde straks servicere andre klienter.
3. **Håndtering af ulemper:** Trådes to største ulemper er relevante her og skal adresseres:
   * *Race conditions på cachen:* Flere worker-tråde læser og skriver til den delte lokale cache samtidigt. Det løses ved at beskytte cache-opdateringer med **synkronisering** (f.eks. mutex-låse).
   * *Manglende isolation:* En fejl i én tråd kan vælte hele DNS-serveren. Det kan afbødes ved grundig fejlhåndtering/validering af klientinput samt brug af en fast *thread pool* frem for ubegrænset tråd-oprettelse.

---

## Modul 3: Eksamensnoter til Hukommelseshåndtering

Hukommelseshåndtering (uge 6 og Tanenbaum kapitel 3) handler om, hvordan operativsystemet fordeler, beskytter og abstraherer computerens arbejdshukommelse (RAM), så flere programmer kan køre sikkert samtidig. Dette opslagsværk er bygget til hurtigt opslag under den 4-timers skriftlige eksamen: du finder både de præcise regneformler for adresseoversættelse, en samlet oversigt over *page replacement*-algoritmer og færdige mønsterbesvarelser til opgaverne fra 2025-eksamenssættet.

---

### 1. Hukommelseshierarkiet og OS'ets tre hovedmål

I uge 6-slides opstilles computerens lager som en pyramide, hvor hurtig hukommelse er lille og dyr, mens langsom lagring har stor kapacitet. Operativsystemets hukommelsesstyring fokuserer på at administrere **hovedhukommelsen (RAM)** i spændet mellem den lynhurtige CPU-cache og den langsomme disk.

| Lag | Typisk aksesstid | Typisk kapacitet |
| :--- | :--- | :--- |
| **Registre** | 1 nsec | < 1 KB |
| **Cache** | 2 nsec | 4 MB |
| **Hovedhukommelse (RAM)** | 10 nsec | 1–8 GB |
| **Magnetisk disk** | 10 msec | 1–4 TB |

For at styre RAM effektivt skal operativsystemet opfylde tre grundlæggende mål:

*   **Protection (Beskyttelse):** Forhindre én proces i at læse eller overskrive en anden proces' eller selve operativsystemets hukommelse.
*   **Sharing (Deling):** Gøre det muligt for flere programmer at ligge i RAM samtidig og eventuelt dele udvalgte hukommelsesområder kontrolleret.
*   **Abstraction (Abstraktion):** Afkoble de adresser, som programmet bruger, fra den fysiske RAM, så programmer ikke behøver kende deres fysiske placering.

---

### 2. Fysisk hukommelse: Base/Limit, Swapping og Fri plads

Uden hukommelsesabstraktion ville programmer se den fysiske RAM direkte (for eksempel ville instruktionen `MOV REG,0` tilgå fysisk adresse `0`), hvilket gør det let for en programfejl at vælte hele systemet.

#### Base- og Limit-registre
Den simpleste hardwaremekanisme til at adskille processers adresserum er **base-** og **limit-registre**. Når en proces tilgår en logisk adresse, lægger CPU'en automatisk værdien fra `base`-registeret til adressen for at danne den fysiske adresse, og kontrollerer samtidig, at den logiske adresse er mindre end værdien i `limit`-registeret.

*   **Godkendt opslag:** Hvis `logisk adresse < limit`, er den fysiske adresse lig `base + logisk adresse`.
*   **Fejl (trap):** Hvis `logisk adresse >= limit`, udløser CPU'en en fejl og stopper adgangen.
*   **Ulempe:** CPU'en skal udføre både en addition og en sammenligning ved *hvert eneste* hukommelsesopslag.

#### Swapping, Fragmentering og Fri hukommelse
Når RAM ikke kan rumme alle aktive processer på én gang, kan operativsystemet flytte hele processer ud på disken og hente dem ind igen efter behov (**swapping**). Det efterlader frie huller spredt i RAM. Selvom der samlet set er nok fri plads, kan den ligge i for små, adskilte bidder (**fragmentering**). Man kan i princippet skubbe processerne sammen (**memory compaction**), men det undgås normalt, fordi det koster alt for meget CPU-tid.

For at holde styr på, hvilke dele af RAM der er frie eller optagede, deler operativsystemet hukommelsen op i faste allokeringsenheder og vælger mellem to datastrukturer:

| Metode | Opbygning | Fordele | Ulemper |
| :--- | :--- | :--- | :--- |
| **Bitmap** | 1 bit pr. allokeringsenhed (`0` = fri, `1` = optaget). | Simpelt og pladsbesparende med fast størrelse. | Langsomt at søge efter $k$ sammenhængende `0`-bit ved ny allokering. |
| **Linked List** | Kædet liste af processer (`P`) og frie huller (`H`) med startadresse og længde. | Hurtig at søge i via strategier som *first fit*, *next fit*, *best fit* og *worst fit*. | Kræver mere plads pr. segment og opdatering af pointere ved sammenlægning af huller. |

---

### 3. Virtuel hukommelse, Paging og Adresseoversættelse

Løsningen på både fragmentering og programmer, der er større end den fysiske RAM, er **virtuel hukommelse** implementeret med **paging**. Hver proces får sit eget *virtuelle adresserum* delt op i ensartede blokke kaldet **pages**, mens den fysiske RAM deles op i blokke af samme størrelse kaldet **page frames**.

#### MMU og Page Table Entries (PTE)
Når CPU'en sender en virtuel adresse afsted, opfanger **MMU'en (Memory Management Unit)** den. MMU'en splitter adressen op i et **virtual page number** (som bruges som indeks i processens *page table*) og et **offset** (som kopieres uændret over i den fysiske adresse).

Hver indgang i en *page table* indeholder ikke kun det fysiske **page frame number**, men også vigtige statusbits, som hardwaren og operativsystemet bruger sammen:

*   **Present/absent-bit:** Viser om siden aktuelt ligger i fysisk RAM (`1`) eller på disken (`0`).
*   **Protection-bits:** Angiver tilladelser som Read, Write og Execute.
*   **Referenced-bit (`R`):** Sættes automatisk til `1` af hardwaren, hver gang siden læses eller skrives til; nulstilles periodisk af operativsystemet.
*   **Modified-bit (`M` / Dirty):** Sættes til `1` af hardwaren, når der skrives til siden. Afgør, om siden skal skrives tilbage til disken, før den smides ud af RAM.
*   **Caching disabled-bit:** Bruges til at slå CPU-caching fra for siden (vigtigt ved *memory-mapped I/O*).

#### Trin-for-trin: Sådan oversætter du en virtuel adresse til eksamen
Hvis sidestørrelsen er $S$ bytes (typisk $4\text{ KB} = 4096\text{ bytes}$), beregnes oversættelsen fra virtuel adresse $V$ således:

$$
\text{Page number} = \lfloor V / S \rfloor
$$

$$
\text{Offset} = V \bmod S
$$

$$
\text{Fysisk adresse} = (\text{Frame number} \times S) + \text{Offset}
$$

Husk tommelfingerreglen til eksamen: **et offset er altid strengt mindre end sidestørrelsen** ($0 \le \text{Offset} < 4096$).

*   **Eksempel fra uge 6-slides:** Virtuel adresse `10000` med $4096$-bytes sider giver $\text{Page number} = \lfloor 10000 / 4096 \rfloor = 2$ og $\text{Offset} = 10000 \bmod 4096 = 1808$. Hvis side `2` er mappet til fysisk frame `6`, bliver den fysiske adresse $6 \times 4096 + 1808 = 26384$.
*   **Træningseksempel:** Virtuel adresse `20500` med $4096$-bytes sider ligger i side `5` (da $5 \times 4096 = 20480$), så offsettet er $20500 - 20480 = 20$. Hvis side `5` peger på frame `3`, bliver den fysiske adresse $3 \times 4096 + 20 = 12308$.

#### TLB, Multilevel Page Tables og Page Faults
Da sidetabeller ligger i RAM, ville hvert eneste hukommelsesopslag kræve et ekstra RAM-opslag for at finde oversættelsen. Derfor findes der to vigtige hardware- og strukturoptimeringer:

1.  **TLB (Translation Lookaside Buffer):** En lille, lynhurtig hardware-cache inde i MMU'en, der gemmer de senest brugte oversættelser fra virtuel side til fysisk frame.
    *   **TLB hit:** Oversættelsen findes direkte i TLB'en, og RAM tilgås med det samme.
    *   **TLB miss:** Oversættelsen er ikke i TLB'en, så MMU'en slår op i *page table* i RAM og lægger resultatet ind i TLB'en. **Et TLB miss medfører ikke automatisk en page fault.**
2.  **Multilevel Page Tables:** Store adresserum giver enorme sidetabeller (en 32-bit adresse med 4 KB-sider har $2^{20}$ sider). Ved at splitte den virtuelle adresse i f.eks. 10 bit `PT1` (indeks til øverste *page directory*), 10 bit `PT2` (indeks til anden-niveaus sidetabel) og 12 bit `Offset`, behøver operativsystemet kun at have de sidetabeller i RAM, som processen faktisk bruger.

> **Hvad udløser en Page Fault?** En *page fault* opstår, når CPU'en forsøger at tilgå en virtuel adresse, hvor den tilhørende mapping mangler, siden ikke er indlæst i fysisk RAM (`Present/absent = 0`), eller adgangsrettighederne overtrædes. CPU'en udløser en trap til operativsystemet, som henter hele den manglende side fra disken ind i en ledig frame, opdaterer tabellen og genstarter instruktionen.

---

### 4. Page Replacement-algoritmer og Thrashing

Når en *page fault* opstår, og alle fysiske frames i RAM er optaget, skal operativsystemet vælge en side at smide ud. Hvis den valgte side har `Modified = 1` (*dirty*), skal den først skrives tilbage til disken; ellers (*clean*) kan dens frame overskrives direkte.

Nedenstående tabel opsummerer alle algoritmer fra uge 6-slides og Tanenbaum kapitel 3, så du hurtigt kan sammenligne dem til eksamen:

| Algoritme | Mekanisme | Styrker og svagheder |
| :--- | :--- | :--- |
| **Optimal** | Smider den side ud, der først bruges længst ude i fremtiden. | Teoretisk bedst, men umulig at implementere i praksis (bruges som benchmark). |
| **NRU** | Nulstiller `R`-bit periodisk (f.eks. hvert 20. ms); inddeler sider i Klasse 0–3; vælger tilfældigt fra laveste ikke-tomme klasse. | Meget simpel, men grov tilnærmelse til LRU. |
| **FIFO** | Smider den ældste indlæste side i en kø ud. | Nem at implementere, men kan smide hyppigt brugte sider ud. |
| **Second Chance** | Som FIFO, men tjekker `R`-bit: er `R=1`, nulstilles `R` til `0`, og siden rykkes bagest i køen; er `R=0`, smides den ud. | Stor forbedring over FIFO, men dyrt at flytte elementer i en liste. |
| **Clock** | Samme logik som Second Chance, men organiseret som en cirkulær ring med en viser. | Effektiv i praksis uden dyre liste-omrokeringer. |
| **LRU** | Smider den side ud, der har været ubrugt i længst tid. | Fremragende hit-rate, men kræver dyr specialhardware (f.eks. 64-bit tæller pr. instruktion) for eksakt drift. |
| **NFU** | Software-tæller pr. side; lægger `R`-bit (0/1) til tælleren ved hvert clock tick; smider laveste tæller ud. | Grov tilnærmelse til LRU med **kritisk svaghed:** *den glemmer aldrig* gammel brug. |
| **Aging** | Som NFU, men bit-shifter tælleren én plads til højre før `R`-bitten sættes ind forrest (til venstre). | Effektiv software-tilnærmelse til LRU, hvor nyere brug vægter tungest. |
| **Working Set** | Fjerner sider, der ikke er brugt inden for de seneste $\tau$ sekunders virtuel tid. | Udnytter *locality of reference*, men dyr at scanne hele tabellen ved hver fejl. |
| **WSClock** | Kombinerer Clock-ringen med *Time of last use* fra Working Set (`R==1`: nulstil og ryk; `R==0` og `age <= τ`: ryk; `R==0` og `age > τ`: fjern). | Hurtig, simpel og udbredt i moderne operativsystemer. |

#### NRU-klasserne og Thrashing
I **NRU (Not Recently Used)** opdeles sider i fire klasser ud fra `(R, M)`: **Klasse 0** (`R=0, M=0`: ikke brugt nyligt, ren), **Klasse 1** (`R=0, M=1`: ikke brugt nyligt, beskidt – opstår når et clock interrupt nulstiller `R`, men bevarer `M`), **Klasse 2** (`R=1, M=0`: brugt nyligt, ren) og **Klasse 3** (`R=1, M=1`: brugt nyligt, beskidt). Algoritmen fjerner en tilfældig side fra den laveste ikke-tomme klasse.

Hvis et program ikke har nok RAM-frames til at rumme sit **working set** (de sider det aktivt bruger i sin nuværende fase på grund af *locality of reference*), opstår **thrashing**: processen udløser *page faults* næsten hver eneste instruktion og bruger al sin tid på langsom disk-I/O (10 msec) frem for nyttigt CPU-arbejde.

---

### 5. Eksamensstrategi og Mønsterbesvarelser (2025-sættet)

I Del A af eksamenssættet skal svarene være korte, præcise og på 2–3 linjer. Her er de færdige mønsterbesvarelser og tænkemåder fra 2025-eksamen:

#### Opgave A.3: Virkeligt eksempel hvor NFU fejler (4 point)
*Faldgrube:* Brug aldrig bogens eller slides' egne eksempler (som en *multipass compiler*), og vær præcis med, hvilke sider der bliver smidt ud: det er de **nye, aktive sider** med lav tæller, der ryger ud, fordi de **gamle, ubrugte sider** beholder deres høje tæller.

> **Mønsterbesvarelse:** Et videospil bruger mange sider intensivt til initialisering og indlæsning af menuer/assets ved opstart, så disse sider får en meget høj NFU-tæller, men derefter aldrig bruges igen. Fordi NFU aldrig nulstiller eller nedskalerer tællere, vil spillet senere under aktivt gameplay beholde de ubrugte opstartssider i RAM og i stedet smide aktivt brugte spilsider med lavere tæller ud.

#### Opgave A.4: Beregning af Page Faults (4 point)
*Faldgrube:* Når RAM er fuld, og to på hinanden følgende adresser (f.eks. `50000` og `50004`) ligger i den **samme virtuelle side** (f.eks. `48K–52K`, dvs. `48000–52000`), opstår der kun **1 page fault** — ikke 2! Overførsler fra disk til RAM sker nemlig altid i **hele sider**.

> **Mønsterbesvarelse:** Der opstår **1 page fault**. Den første adresse (`50000`) ligger i den virtuelle side `48K–52K`, som ikke er indlæst i fysisk RAM (`X`), hvilket udløser én page fault og får OS'et til at hente hele siden `48K–52K` ind i en fysisk frame. Når den næste instruktion straks efter tilgår `50004`, ligger denne adresse i den samme side, som nu allerede befinder sig i RAM.

#### Hurtig eksamenstjekliste for Modul 3
1.  **Base/Limit:** Tjek altid `logisk < limit` først; kun hvis sand er fysisk adresse `base + logisk`.
2.  **Adresseoversættelse:** Et offset kan aldrig være $\ge$ sidestørrelsen; brug heltalsdivision for sidenummer og modulo for offset.
3.  **TLB miss vs. Page fault:** Et TLB miss slår bare op i *page table* i RAM. Først når `Present/absent = 0` i tabellen, får du en page fault.
4.  **Page faults i sekvens:** Tjek altid, om de efterfølgende adresser falder inden for den *samme* side, der lige er hentet ind fra disken.

---

## Modul 4: Eksamensnoter til IPC, Synkronisering og Multiprocessorer

Dette opslagsværk samler alt det eksamensrelevante stof fra uge 7 om kommunikation mellem processer (IPC), synkronisering i kritiske regioner og udfordringerne ved multiprocessorsystemer. Målet er, at du lynhurtigt kan slå en mekanisme op under eksamen, se præcis hvordan den opfører sig i C-kode, og bruge de færdige mønstersvar fra 2025-eksamenssættet som skabelon.

### 1. Inter-Process Communication (IPC): Delt hukommelse vs. beskeder

Processer har hver deres separate adresserum, og derfor kan de ikke tale sammen gennem almindelige globale variabler på samme måde som tråde i samme proces. Som gennemgået i forelæsningerne om IPC findes der to overordnede tilgange til at udveksle data mellem processer: **delt hukommelse** (hvor flere processer tilgår det samme lager eller den samme fil) og **beskeder eller datastrømme** (hvor data sendes aktivt fra én proces til en anden via kernen eller netværket).

Nedenstående tabel giver et hurtigt overblik over de vigtigste IPC-mekanismer, og hvornår de bruges.

| IPC-metode | Kommunikationstype | Typisk anvendelse | Vigtig egenskab til eksamen |
| :--- | :--- | :--- | :--- |
| **Globale variabler / heap** | Delt hukommelse (kun tråde) | Tråde i samme proces | Hurtigt, men kræver synkronisering (mutex) |
| **Delt hukommelse (`mmap`) / filer** | Delt hukommelse (processer) | Store datamængder mellem processer | Kræver eksplicit låsning (f.eks. `lockf` eller delt mutex) |
| **Signaler (`kill`)** | Asynkrone software-interrupts | Afbryde eller give kort besked til en proces | Modtageren kan fange, ignorere eller blive termineret |
| **Pipes (`pipe`)** | Ensrettet datastrøm | Kommunikation mellem forælder og barn efter `fork()` | Læse- og skriveende (`link[0]` og `link[1]`) |
| **Sockets (UDP, TCP, UNIX)** | Beskeder / datastrømme | Klient-server lokalt eller over netværk | Ingen delt hukommelse, men netværk kan tabe/ombytte pakker |

#### Signaler i praksis (`8-kill.txt`)

Signaler fungerer som software-interrupts til en proces. En proces kan registrere sin egen *signal handler* med `signal()`, så den reagerer på f.eks. `SIGINT` (Ctrl-C) eller `SIGTERM`, som vist i undervisningens kodeeksempel:

```c
void handler(int sig) {
  if (sig == SIGINT) {
    printf("\nLooks like you hit Ctrl-C. I ignore you!\n");
  }
  else if (sig == SIGTERM) {
    printf("Looks like you sent me a termination signal. I still ignore you!\n");
  }
}

int main(void) {
  signal(SIGINT, handler);
  signal(SIGTERM, handler);
  while(1) {
    printf("[%d] Loop\n", getpid());
    sleep(1);
  }
  return 0;
}
```

Når en proces skal sende et signal til en anden proces (f.eks. for at stoppe den), bruges systemkaldet **`kill(pid, sig)`** med et termineringssignal såsom `SIGTERM` eller `SIGKILL`.

#### Pipes i praksis (`14-pipe.txt`)

En *pipe* opretter en ensrettet kanal i kernen med to *file descriptors*: `link[0]` til at læse fra og `link[1]` til at skrive til. I `14-pipe.txt` opretter forælderen pipen *før* `fork()`, så begge processer arver adgang til den:

```c
int link[2];
pipe(link);
if ((pid = fork()) == 0) {
  close(link[0]);
  char msg[] = "hello\n";
  write(link[1], msg, sizeof(msg));
} else {
  close(link[1]);
  int nbytes = read(link[0], buf, sizeof(buf));
  printf("I am the parent and I got the message: %.*s", nbytes, buf);
  waitpid(-1, NULL, 0);
}
```

Fordi kommunikationen er ensrettet, lukker barnet sin læse-ende (`link[0]`) og skriver til `link[1]`, mens forælderen lukker sin skrive-ende (`link[1]`) og blokerer i `read()` på `link[0]`, indtil beskeden ankommer.

### 2. Race Conditions, Låse og Semaphores

Når flere processer eller tråde tilgår og ændrer den samme delte ressource uden koordinering, opstår der en **race condition**: det endelige resultat afhænger af den uforudsigelige timing fra scheduleren. Forelæsningerne illustrerer dette med et print-spooler-eksempel (*Murphy's Law*): Proces A læser den næste ledige plads `in = 7`, men bliver afbrudt af scheduleren, før den når at skrive. Proces B læser også `in = 7`, lægger sin fil på plads 7 og tæller `in` op til 8. Når A genoptages, tror A stadig, at plads 7 er ledig, og overskriver B's fil, så B aldrig får printet.

#### Hvorfor en almindelig `lock`-variabel fejler

Den del af koden, hvor en delt ressource tilgås, kaldes en **critical region**. Løsningen er **mutual exclusion** (gensidig udelukkelse), så kun én proces eller tråd kan være i den kritiske region ad gangen. Man kunne forsøge at lave sin egen lås med en delt variabel `lock`:

```c
while(1) {
  if (lock == 0){
    lock = 1;
    critical_region();
    lock = 0;
    break;
  }
}
```

Dette er **ikke** sikkert mod race conditions. Hvis proces A tjekker `if (lock == 0)` og bliver afbrudt af scheduleren lige før `lock = 1;`, vil proces B også se `lock == 0`, sætte `lock = 1` og gå ind i `critical_region()`. Når A vågner, sætter A også `lock = 1`, og så er begge inde i den kritiske region samtidig.

#### Mutex vs. Semaphore vs. File Locks

For at undgå tidsgabet mellem at tjekke og sætte låsen bruger man synkroniseringsprimitiver, der bygger på atomiske operationer i hardware eller kerne. I Pthreads bruges kaldene `pthread_mutex_init`, `pthread_mutex_destroy`, `pthread_mutex_lock` (blokerer hvis optaget), `pthread_mutex_trylock` (fejler uden at blokere hvis optaget) og `pthread_mutex_unlock`.

| Mekanisme | Formål | Ejerskab | Typisk brug |
| :--- | :--- | :--- | :--- |
| **Mutex (`pthread_mutex_*`)** | Mutual exclusion (lås om kritisk region) | Har en ejer (kun ejeren må låse op) | Beskytte delte variabler mellem tråde (eller processer via delt hukommelse) |
| **Semaphore (`down` / `up`)** | Både mutual exclusion og synkronisering/signaling | Ingen fast ejer | Vække/sove i Producer-Consumer og tælle ledige ressourcer |
| **Monitor** | Højniveau sprogkonstruktion med indbygget mutual exclusion | Kun én aktiv procedure ad gangen | Bruger `wait` og `signal` på condition variables uden tabte wakeups |
| **File lock (`lockf`)** | Mutual exclusion på en fil | Procesbaseret via file descriptor | Beskytte delte filer mellem adskilte processer |

I undervisningens filbaserede bankkonto-eksempel (`5-atxttxtount_filelotxtk.txt`) bruges `lockf` til at sikre, at indbetaling og hævning fra to adskilte `fork()`-processer ikke ødelægger `bank_account.txt`:

```c
lockf(fileno(lock), F_LOCK, 0);          // Lock
FILE *f = fopen("bank_account.txt","r"); // Open Bank Account
fscanf(f, "%d\n", &balance);             // Read Balance
fclose(f);                               // Close Bank Account

balance = balance - amount;              // Withdraw Amount

f = fopen("bank_account.txt","w");       // Open Bank Account
fprintf(f, "%d\n", balance);             // Write Balance
fclose(f);                               // Close Account
lockf(fileno(lock), F_ULOCK, 0);         // Unlock
```

#### Producer-Consumer-problemet

I *Producer-Consumer*-problemet deler to processer en buffer af fast størrelse. Hvis bufferen er fuld, skal produceren vente; hvis den er tom, skal forbrugeren vente. Hvis man blot bruger `sleep()` og `wakeup()` uden synkronisering, kan et wakeup-signal gå tabt midt i et kontekstskift, så begge processer ender med at sove for evigt. Som beskrevet i lærebogen løses dette med semaphores: en `mutex`-semaphore beskytter selve bufferen, mens tællesemaphorerne `full` og `empty` sørger for synkronisering (signalering), så produceren sover, når `empty` er 0, og forbrugeren sover, når `full` er 0.

### 3. Deadlocks og Låse-granularitet

Når et system bruger flere låse, opstår der risiko for **deadlock**: en situation hvor processer eller tråde venter på hinanden i en cirkel, så ingen kan komme videre.

#### Bankkonto-eksemplet og fast låserækkefølge

I forelæsningens eksempel med pengeoverførsel (`send_money(int a, int b, int amount)`) låser funktionen først konto `a` og derefter konto `b`:

```c
mutex_lock(&mutex[a]);
mutex_lock(&mutex[b]);
account[a] = account[a] - amount;
account[b] = account[b] + amount;
mutex_unlock(&mutex[b]);
mutex_unlock(&mutex[a]);
```

Hvis `send_money(0, 1, 100)` og `send_money(1, 0, 200)` kører parallelt, kan den første låse konto 0, og den anden låse konto 1. Nu venter begge på den anden konto, og programmet fryser i et **deadlock**. Løsningen er altid at låse ressourcer i en **fast, stigende rækkefølge** (f.eks. altid låse det laveste kontonummer først).

#### One Big Lock vs. Multiple Locks

En anden måde helt at undgå deadlocks på er at bruge **én stor lås** (*coarse-grained locking*) omkring alle ressourcer i stedet for én lås pr. ressource (*fine-grained locking*). Det skaber et centralt design-trade-off:

| Strategi | Fordele | Ulemper |
| :--- | :--- | :--- |
| **One Big Lock (én fælles mutex)** | Simpel at implementere; ingen risiko for deadlocks mellem flere låse | Dræber parallelisme: uafhængige operationer (f.eks. overførsler på helt forskellige konti) må vente i kø efter hinanden |
| **Multiple Locks (én mutex pr. ressource)** | Høj parallelisme og gennemstrømning, da uafhængige operationer kører samtidigt | Øget kompleksitet og risiko for deadlocks, hvis låserækkefølgen ikke styres |

Moderne operativsystemer bruger *multiple locks* (f.eks. én mutex til procestabellen og én til filsystemet), hvor ressourcer nummereres og altid låses i stigende rækkefølge for at undgå deadlocks.

### 4. Multiprocessorer, TSL og Spinlocks

Hovedfordelen ved multiprocessorsystemer sammenlignet med single-processor systemer er **ægte parallel udførelse**, som øger systemets **beregningskapacitet (throughput)** og forbedrer **responstiden**, fordi uafhængige opgaver kan køre samtidigt på hver sin CPU.

#### Hvorfor interrupts og almindelige låse ikke rækker

På en single-core CPU kan kernen midlertidigt slå interrupts fra for at beskytte en kritisk region. På et multiprocessorsystem slår det kun interrupts fra på *den ene CPU*, så andre CPU'er kan stadig tilgå den delte hukommelse samtidig.

Hardwaren løser dette med atomiske instruktioner som **TSL (Test and Set Lock)**, der i én udelelig operation læser en låseværdi til et register og sætter den til `1` i hukommelsen. For at garantere atomicitet skal TSL **låse hukommelsesbussen** kortvarigt, så ingen anden CPU kan læse imens.

```c
do {
    lock_bus();
    lock = TSL();
    unlock_bus();
} while (lock==1);
critical_region();
```

Hvis mange CPU'er kører denne TSL-løkke konstant (*busy waiting*), er det dog meget ineffektivt:
1. Hver TSL låser bussen og bremser de andre CPU'er.
2. Fordi TSL skriver til hukommelsen, **invaliderer den cachen** hos de andre CPU'er ved hvert forsøg.

For at reducere bus-låsningen bruger man to optimeringer:
*   **Test-and-test-and-set:** CPU'en læser først låsen med en almindelig *read* (som ikke låser bussen) og kører kun den dyre TSL-instruktion, når låsen ser ud til at være fri (`0`).
*   **Exponential backoff:** CPU'en venter en kort forsinkelse mellem TSL-forsøg; hvis låsen stadig er optaget, fordobles ventetiden op til et maksimum.

#### Spin eller Switch?

Når en tråd ikke kan få en lås, skal OS'et vælge mellem at lade tråden **spinne** (vente aktivt i et loop) eller **switche** (lave et kontekstskift til en anden tråd og lægge tråden til at sove):

*   **På en single-core CPU** giver spinning *aldrig* mening, fordi den eneste måde låsen kan blive frigivet på, er ved at skifte væk fra den ventende tråd, så ejeren kan få CPU'en og frigive låsen.
*   **På et multiprocessorsystem** kan en anden CPU frigive låsen, mens tråden venter. Valget er et trade-off mellem de CPU-cyklusser, der spildes ved spinning, og det store overhead ved et kontekstskift (inklusive tab af cache-data).
*   **Tommelfingerregel:** Spinlocks er effektive, **når låsen i gennemsnit kun holdes i kort tid**, så det er billigere at spinne end at betale prisen for et kontekstskift og cache-invalidering. Hvis låsen holdes længe, er det bedre at switche. Moderne OS'er bruger typisk en **hybrid**: tråden spinner kortvarigt og laver et kontekstskift, hvis låsen stadig er optaget efter en tærskelværdi.

### 5. Eksamensopgaver fra 2025-sættet

Her er alle de fem opgaver fra Del A i 2025-eksamenssættet, som hører til Modul 4, med færdige 2–3 linjers mønstersvar.

#### Opgave A.2 — Race conditions i tråde (4 point)
> *Flere tråde opdaterer den samme globale variabel. Hvordan undgår du race conditions?*

**Mønstersvar:** Jeg vil beskytte opdateringen af den globale variabel med en **mutex** (f.eks. `pthread_mutex_lock` og `pthread_mutex_unlock`). En mutex sikrer *mutual exclusion* omkring den kritiske region, så kun én tråd ad gangen kan ændre variablen, og ingen opdateringer går tabt.

#### Opgave A.9 — Én fælles mutex over alle bankkonti (4 point)
> *Hvad er ulempen ved at beskytte alle konti med én enkelt fælles mutex for at undgå deadlocks?*

**Mønstersvar:** Ulempen er et **stort tab af parallelisme (dårlig ydeevne/throughput)**. Når alle konti deler én lås, kan kun én transaktion køre ad gangen — selv helt uafhængige overførsler mellem forskellige konti bliver tvunget til at vente i kø efter hinanden.

#### Opgave A.12 — Stoppe tre søgende børn (4 point)
> *En forælder spawner fire børn til at søge i et array. Ét barn finder svaret og melder tilbage. Hvilken IPC-metode og hvilket systemkald bruger forælderen til at stoppe de tre andre børn?*

**Mønstersvar:** Jeg vil bruge **signaler** som IPC-metode og systemkaldet **`kill(pid, sig)`** (med f.eks. `SIGKILL` eller `SIGTERM`). Når forælderen modtager resultatet fra det første barn, kalder den `kill()` med de tre andre børns PID'er for at sende et termineringssignal og afbryde deres søgning med det samme.

#### Opgave A.13 — Hvornår er spinlocks effektive? (4 point)
> *Under hvilke omstændigheder er mutual exclusion med en spinlock god for effektiviteten?*

**Mønstersvar:** En spinlock er effektiv på et **multiprocessorsystem**, når **låsen kun holdes i kort tid**, så omkostningen ved at spinne er mindre end overheadet ved et kontekstskift og efterfølgende cache-invalidering. På en single-processor giver spinlocks derimod aldrig mening, da låsen ikke kan frigives, mens tråden spinner.

#### Opgave A.15 — Hovedfordelen ved multiprocessorer (4 point)
> *Hvad er hovedfordelen ved multiprocessorsystemer sammenlignet med single-processor systemer?*

**Mønstersvar:** Hovedfordelen er **ægte parallel udførelse**, som øger systemets **beregningskapacitet (throughput)**. Derudover forbedrer det **responstiden**, fordi flere uafhængige processer eller tråde kan afvikles samtidigt på hver sin processor.

---

## Modul 5: Eksamensnoter til I/O-systemer, DMA & Indlejret Hardware

Dette opslagsværk samler pensum fra uge 8 om operativsystemets I/O-arkitektur, de tre fundamentale dataoverførselsmetoder (*Programmed I/O*, *Interrupt-driven I/O* og *DMA*) samt den praktiske hardware-case med **ADXL362-accelerometret**. Stoffet er struktureret til hurtigt opslag under eksamen og afsluttes med færdige mønsterbesvarelser til opgaverne fra 2025-eksamenssættet.

---

### 1. Hurtigt overblik: De tre måder at udføre I/O på

Operativsystemet kan flytte data mellem I/O-enheders controllere og hovedhukommelsen (RAM) på tre fundamentalt forskellige måder. Forskellen ligger i, hvor meget hoved-CPU'en selv skal arbejde, og hvor mange gange den bliver afbrudt undervejs.

| Metode | Hvem flytter data? | Antal interrupts | CPU-belastning og ventetid | Hvornår bruges den bedst? |
| :--- | :--- | :--- | :--- | :--- |
| **Programmed I/O** (Busy waiting / Polling) | Hoved-CPU'en | 0 | Høj: CPU'en poller statusregistret i et stramt loop, til enheden er klar. | Meget korte ventetider eller små indlejrede systemer uden andre opgaver. |
| **Interrupt-driven I/O** | Hoved-CPU'en | 1 pr. tegn/ord | Mellem: Processen sover mellem tegn, men CPU'en kopierer hvert tegn og håndterer mange interrupts. | Hurtig reaktion på uforudsigelige hændelser (f.eks. tastatur og mus) eller mellemstore strømme. |
| **DMA** (Direct Memory Access) | DMA-controller | 1 pr. hel buffer | Lav: CPU'en programmerer DMA én gang og laver andet arbejde, mens hele blokken flyttes. | Store blokoverførsler når CPU'en har travlt (f.eks. mange CPU-bound processer) eller for at spare strøm. |

Kernen i sammenligningen er, at **Programmed I/O** binder CPU'en i spildt ventetid, mens **Interrupt-driven I/O** lader andre processer køre, men stadig koster et interrupt og en CPU-kopiering for hvert enkelt tegn. **DMA** reducerer afbrydelserne fra én pr. tegn til én pr. færdig buffer.

---

### 2. Adgang til hardware & DMA i dybden

For at kunne skrive en device driver eller vurdere ydeevnen af et I/O-system skal du kende både måden, CPU'en adresserer controllerens registre på, og de præcise mekanismer bag DMA.

#### 2.1 Memory-mapped I/O vs. specialinstruktioner
Enhedscontrollere har registre og eventuelt egen hukommelse, som driveren skal læse og skrive til. Operativsystemet kan tilgå disse registre på to måder:

*   **Memory-mapped I/O:** Controllerens registre mappes ind i systemets almindelige adresserum. Fordelen er, at driveren kan læse og skrive dem som helt almindelige hukommelsesadresser i C, og OS'et kan håndhæve adgangsbeskyttelse via virtuel hukommelse. Ulempen er, at **caching af et statusregister ville give forældede værdier** (så caching skal slås selektivt fra for disse adresser), og at det kan være besværligt i systemer med flere busser.
*   **Specielle I/O-instruktioner (`in`/`out`):** CPU'en bruger dedikerede I/O-instruktioner uden om det normale adresserum, hvilket kræver brug af assembly i stedet for almindelige hukommelsesoperationer.

#### 2.2 Hvordan DMA fungerer — og det afgørende eksamens-trade-off
Ved en DMA-overførsel fra f.eks. en diskcontroller til RAM sker følgende trin:

1.  **Programmering:** Hoved-CPU'en sætter DMA-controllerens registre op med mål-adresse i RAM, antal bytes der skal overføres, samt retning/kontrol, og beder enhedscontrolleren læse data ind i sin interne buffer og tjekke checksum.
2.  **Overførsel:** Når gyldige data ligger i controllerens buffer, overtager DMA-controlleren flytningen af hele datablokken direkte til RAM uden involvering fra hoved-CPU'en.
3.  **Afslutning:** Først når hele bufferen er overført, sender DMA-controlleren **ét samlet interrupt** til CPU'en, så den blokerede proces kan vækkes.

DMA-controlleren kan bruge bussen i enten **cycle stealing** (DMA overtager bussen ét ord ad gangen og forsinker CPU'en minimalt), **burst mode** (DMA låser bussen og flytter en hel blok på én gang — mere effektivt, men kan blokere CPU'en længere) eller **fly-by mode** (data går direkte fra enhed til RAM udenom DMA-controllerens mellemled).

> **Vigtigt eksamens-trade-off om DMA:** DMA-controlleren er **langsommere end hoved-CPU'en**. Hvis hoved-CPU'en alligevel er ledig (*idle*), giver det derfor ikke mening at bruge DMA. DMA er først en gevinst, når CPU'en har nyttigt arbejde at udføre imens (f.eks. når systemet betjener mange CPU-bound processer). I indlejrede systemer kan man spare penge på hardware ved at undvære DMA, men i **batteridrevne indlejrede systemer** er DMA værdifuld, fordi den er mere **energieffektiv** end hoved-CPU'en.

---

### 3. I/O-softwarens fire lag

For at applikationer kan arbejde ensartet med vidt forskellige enheder (skærm, disk, printer, sensorer), organiserer operativsystemet I/O-softwaren i fire lag fra hardwaren i bunden op til brugerprogrammerne i toppen.

| Lag (nedefra og op) | Ansvar og kernefunktioner | Konkrete mekanismer fra pensum |
| :--- | :--- | :--- |
| **1. Interrupt handlers** | Skjuler hardware-interrupts dybt i OS'et, så resten af systemet slipper for dem. | Anerkender (*acknowledge*) interruptet og vækker den blokerede driver (f.eks. via `up` på en semaphore, signal på condition variable eller besked). |
| **2. Device drivers** | Enhedsspecifik kode (ofte fra producenten), der taler direkte med controlleren. | Kører typisk i kernel mode; skriver kommandoer til controllerens registre, tjekker status og blokerer under I/O. |
| **3. Device-independent OS software** | Ensartet interface (*Hardware Abstraction Layer*) på tværs af enheder. | Håndterer navngivning, beskyttelse/låsning af dedikerede enheder, fejlhåndtering og **buffering** (user-space, kernel-buffere og *double buffering* for at undgå at vække processer for hvert tegn). |
| **4. User-level I/O software** | Brugervendte biblioteker og sikker kø-håndtering af delte enheder. | Standardbiblioteker (`printf`/`scanf`), systemkald-API samt **spooling** (brugeren lægger filer i et *spooling directory*, og en **daemon**-proces har eneret til at sende jobs til f.eks. printeren). |

Opdelingen sikrer både abstraktion og sikkerhed: en almindelig brugerproces kan f.eks. ikke åbne en dedikeret printer direkte og glemme at frigive den, fordi spooling-daemonen styrer adgangen. Samtidig betaler man en pris for det ensartede HAL-interface i lag 3 ved, at helt enhedsspecifikke nichefunktioner kan være svære at tilgå.

---

### 4. ADXL362-accelerometret: Indlejret I/O i praksis

ADXL362 er et strømbesparende 3-akset MEMS-accelerometer (brugt sammen med CC2650 i SPHERE-sensoren fra Modul 1), som illustrerer, hvordan interrupts, FIFO-buffere og bus-kommunikation bruges til at spare strøm i indlejrede systemer.

#### 4.1 Strømtilstande og SPI-kommunikation
Sensoren understøtter tre strømtilstande: **Measurement mode** (kontinuerlig måling op til 400 Hz med et forbrug under 3 µA ved 2,0 V), **Wake-up mode** (begrænset båndbredde til at detektere aktivitet og vække værtsprocessoren) samt **Standby** (måling stoppet med forbrug helt ned til 10 nA, mens data og ventende interrupts bevares).

Værtsprocessoren kommunikerer med ADXL362 over en 4-wire **SPI-bus** (`CS`, `MOSI`, `MISO`, `SCLK`) med clock-frekvens op til 8 MHz (minimum 2,4 kHz ved brug af FIFO). Der findes kun tre gyldige 1-byte SPI-kommandoer:

*   **`0x0A` (Write register):** Skriver til et eller flere registre efterfulgt af 8-bit registeradresse og data (*burst write* understøttes).
*   **`0x0B` (Read register):** Læser fra et eller flere registre (*burst read* understøttes, så X, Y og Z kan hentes i én samlet transaktion).
*   **`0x0D` (Read FIFO):** Læser samples direkte fra FIFO-bufferen uden ny adresse.

#### 4.2 512-sample FIFO-buffer
For at undgå at vække hoved-CPU'en ved hver eneste måling har ADXL362 en indbygget **512-sample FIFO**, som kan rumme op til **170 3-akse-målesæt** (eller **128 målesæt** hvis temperatur også gemmes) — svarende til over 13 sekunders data. Hver post i FIFO'en er 16 bit (2 bytes, hvor LSB læses først) bestående af 12-bit two's complement data, 2 bit sign extension og 2 bit datatype (`00` = X, `01` = Y, `10` = Z, `11` = Temp). Fordi formatet er 16-bit, skal en multibyte FIFO-læsning altid hente et **lige antal bytes** (2 bytes pr. sample).

Via `FIFO_CONTROL`-registret (`0x28`) vælges mellem fire tilstande: **Disabled** (`00`), **Oldest Saved Mode** (`01` — stopper når FIFO er fuld), **Stream Mode** (`10` — overskriver de ældste data løbende og udløser typisk et *watermark*-interrupt ved det ønskede antal samples i `FIFO_SAMPLES` `0x29`) samt **Triggered Mode** (`11` — gemmer data omkring et aktivitets-event).

#### 4.3 Interrupt-pins (`INT1` & `INT2`) og clearing
ADXL362 har to dedikerede interrupt-pins, der konfigureres via `INTMAP1` (`0x2A`) og `INTMAP2` (`0x2B`). Flere hændelser (som `DATA_READY`, `FIFO_READY`, `FIFO_WATERMARK`, `FIFO_OVERRUN`, `ACT`, `INACT` og `AWAKE`) kan mappes til samme pin og bliver da **OR'et** sammen. Som standard er pins *active-high*, men bit 7 (`INT_LOW`) kan sætte dem til *active-low*. Hvis ingen interrupts er mappet til en pin, går den i high-Z (holdt af en intern bus keeper).

Når CPU'en modtager et interrupt, rydder den det afhængigt af typen:
*   **Aktivitets- og inaktivitets-interrupts (`ACT`/`INACT`):** Ryddes ved at læse **`STATUS`-registret (`0x0B`)**, som også afslører hvilken hændelse der udløste interruptet.
*   **`DATA_READY`:** Ryddes ved at læse dataregistrene (`0x08`–`0x0A` eller `0x0E`–`0x15`), med op til 80 µs forsinkelse.
*   **FIFO-interrupts (`FIFO_READY`, `FIFO_WATERMARK`, `FIFO_OVERRUN`):** Ryddes ved at læse tilstrækkeligt mange data ud af FIFO'en, så betingelsen ikke længere er opfyldt.

Begge pins har desuden en alternativ input-funktion: **`INT1`** kan bruges som ekstern clock-indgang (`EXT_CLK` i `POWER_CTL` `0x2D`), og **`INT2`** kan bruges som ekstern sampling-trigger (`EXT_SAMPLE` i `FILTER_CTL` `0x2C`).

---

### 5. Eksamensopslag: 2025-opgaver og klassiske fælder

Nedenfor finder du mønstersvar til de to Modul 5-opgaver fra `2025-a.pdf` efterfulgt af de tre vigtigste faldgruber at undgå til prøven.

#### Opgave A.10 (4 point) — DMA ved I/O-bound vs. CPU-bound processer
> **Spørgsmål:** Er DMA bedst at bruge, når operativsystemet betjener mange *I/O-bound* processer eller mange *CPU-bound* processer?

**Mønstersvar:** DMA er bedst, når OS'et betjener mange **CPU-bound** processer (eller generelt når CPU'en har andet tungt arbejde at lave). Fordi DMA-controlleren er langsommere end hoved-CPU'en, giver det ikke mening at bruge DMA, hvis CPU'en alligevel er ledig og venter på I/O. Når systemet derimod har travlt med CPU-bound processer, frigør DMA hoved-CPU'en fra både at kopiere data og håndtere hyppige interrupts, så CPU'en kan fortsætte med beregningerne imens.

#### Opgave A.11 (4 point) — Brugeroplevelse med interrupt-baseret I/O
> **Spørgsmål:** Beskriv en OS-funktionalitet vigtig for brugeroplevelsen, som bør implementeres med *interrupt-baseret I/O*, og begrund hvorfor.

**Mønstersvar:** Håndtering af **tastatur- og museinput** er et oplagt eksempel. Med interrupt-baseret I/O undgår CPU'en at spilde ressourcer på *busy waiting* / polling, mens den venter på, at brugeren trykker på en tast, og samtidig giver interrupts **lav latency**, så systemet reagerer øjeblikkeligt på hvert input og giver en flydende brugeroplevelse.

#### Tre klassiske eksamensfælder i Modul 5
*   **Fælde 1 — "DMA er hurtigere end CPU'en":** Forkert. DMA er typisk *langsommere* end hoved-CPU'en til selve kopieringen; gevinsten er, at CPU'en bliver frigjort til andet arbejde, at antallet af interrupts falder fra én pr. tegn til én pr. buffer, og at DMA bruger mindre strøm i indlejrede systemer.
*   **Fælde 2 — At blande busy waiting og interrupts sammen:** Ved *interrupt-baseret I/O* (som tastatur) bruger man netop *ikke* busy waiting — processen sover, indtil hardwaren sender et interrupt.
*   **Fælde 3 — ADXL362 interrupt clearing:** Man rydder *ikke* alle ADXL362-interrupts på samme måde; `STATUS` (`0x0B`) rydder `ACT`/`INACT`, mens `DATA_READY` og FIFO-interrupts først forsvinder, når data eller FIFO'en læses.

---

## Modul 6: Eksamensnoter til Distribuerede Systemer, Protokoller & Del B

Dette opslagsværk dækker det sidste modul i kurset *02159 Operating Systems*: distribuerede systemer, protokolstakke, beskedudveksling og netværkssockets (TCP/UDP). Da dette modul ligger i forlængelse af de store designspørgsmål i eksamenssættet, samler dokumentet også færdige dispositioner og mønsterbesvarelser til opgave A.16 samt hele Del B (B.1, B.2 og B.3) fra 2025-eksamenssættet.

---

### 1. Distribuerede Systemer, Protokolstakke & Encapsulation

Et distribueret system består af et netværk af løst koblede, komplette computersystemer (CPU og hukommelse på hver node), som koordinerer deres arbejde gennem netværkskommunikation. I modsætning til et delt-hukommelses-multiprocessorsystem har maskinerne separate adresserum og kan køre vidt forskellige operativsystemer (som Windows, Linux, Solaris eller Mac OS) på forskellig hardware (som Pentium, SPARC eller Macintosh).

For at applikationer på tværs af disse heterogene systemer kan forstå hinanden, er fælles **kommunikationsprotokoller** nødvendige. Protokoller definerer et fælles sæt regler for beskedudveksling, dataformatering og fejlhåndtering. Moderne netværk organiserer disse regler i en lagdelt **protokolstak**, hvor hvert lag løser sit eget afgrænsede problem:

*   **Application Layer:** Håndterer applikationens egne beskeder og formater (for eksempel HTTP eller DNS).
*   **Transport Layer:** Står for end-to-end-kommunikation mellem processer identificeret ved IP-adresse og portnummer, samt eventuel pålidelighed og rækkefølge (TCP eller UDP).
*   **Internet / Network Layer:** Står for adressering og routing gennem komplekse netværk fra afsender til modtager via IP (IPv4 bruger 32-bit adresser og en 40-byte header; IPv6 bruger 128-bit adresser). IP sender datagrammer på op til 64 KB uden leveringsgaranti og kan fragmentere dem undervejs.
*   **Link & Physical Layer:** Definerer hvor rammer starter og slutter i bitstrømmen på det fysiske netværk (for eksempel Ethernet).

Når en proces sender en besked gennem stakken, sker der **encapsulation**: hvert lag tilføjer sin egen header (og på link-laget også en footer) uden om det foregående lags data. En applikationsbesked ($M$) pakkes således ind som et transportsegment ($H_t + M$), derefter et netværksdatagram ($H_n + H_t + M$), og til sidst en link-frame ($H_l + H_n + H_t + M$), som pakkes ud lag for lag hos modtageren.

> **Vigtigt om Byte Order (fra OS Challenge-protokollen):** Fordi forskellige processorer lagrer tal forskelligt i hukommelsen, skal netværksprotokoller aftale en fast byte-rækkefølge under transport. I OS Challenge behandles data som **little-endian** lokalt på klient og server, men konverteres til **big-endian (network byte order)** under transport over netværket.

#### Synkronisering i netværkskald og RPC

Når processer udveksler beskeder med `send` og `receive`, kan kaldene enten være **blocking (synkrone)**, hvor processen blokeres indtil afsendelsen eller modtagelsen er gennemført, eller **non-blocking (asynkrone)**, hvor kontrollen straks returneres til processen, som så får besked via et interrupt, når overførslen er færdig. For at få fjernkommunikation til at ligne et almindeligt funktionskald kan man bruge **RPC (Remote Procedure Call)**: her kalder klienten en lokal *client stub*, som pakker parametrene ind i en besked (**marshaling**) og sender dem over netværket til en *server stub*, der pakker dem ud og kalder selve serverproceduren.

---

### 2. Sockets: TCP vs. UDP og C-implementering

En **socket** er det interface, som operativsystemet stiller til rådighed mellem applikationslaget (i *user space*) og transportlaget (i *kernel space*). Når en socket oprettes, returnerer kernen en *file descriptor*, som processen bruger til at sende og modtage data over netværket, analogt til læsning og skrivning på filer eller pipes.

Valget af transportprotokol afgør balancen mellem pålidelighed, forsinkelse og overhead, hvilket opsummeres i sammenligningen nedenfor.

| Egenskab | TCP (Transmission Control Protocol) | UDP (User Datagram Protocol) |
| :--- | :--- | :--- |
| **Forbindelse** | Forbindelsesorienteret (forbindelse etableres før data sendes) | Forbindelsesløs (kommunikerer via enkeltstående beskeder) |
| **Pålidelighed** | Pålidelig: garanterer via sekvensnumre, checksums og retransmissioner, at alle bytes ankommer ubeskadiget og i rækkefølge | *Best-effort*: ingen garanti; pakker kan gå tabt eller ankomme i forkert rækkefølge |
| **Datamodel** | Kontinuerlig bytestrøm (som en UNIX-pipe) | Afgrænsede datagrammer/pakker |
| **Overhead** | Højere overhead pga. forbindelsesstyring og fejlkontrol | Lavt overhead og letvægtskommunikation |
| **Typiske anvendelser** | Filoverførsel, e-mail, web (HTTP), OS Challenge-protokollen | Video-/lydstreaming, realtidsspil, traditionel DNS-forespørgsel |

#### Sådan ser UDP-sockets ud i C (kursets `server.txt` & `txtlient.txt`)

Kursets netværkseksempler demonstrerer en simpel UDP-echo-server og -klient i C. Serveren og klienten illustrerer de grundlæggende systemkald og hjælpefunktioner til netværksprogrammering:

```c
// Server: Opret UDP-socket, bind til port 9876 og besvar indkommende beskeder
server_address.sin_family = AF_INET;                // IPv4
server_address.sin_port = htons(PORT);              // Konverter port til network byte order
server_address.sin_addr.s_addr = htonl(INADDR_ANY); // Accepter beskeder fra alle adresser

sock = socket(PF_INET, SOCK_DGRAM, 0);              // SOCK_DGRAM vælger UDP
bind(sock, (struct sockaddr *)&server_address, sizeof(server_address));

len = recvfrom(sock, buf, sizeof(buf), 0, (struct sockaddr *)&client_address, &client_address_len);
sendto(sock, buf, len, 0, (struct sockaddr *)&client_address, sizeof(client_address));
```

På klientsiden bruges `inet_pton(AF_INET, ADDRESS, &server_address.sin_addr)` til at oversætte IP-adressen, hvorefter klienten sender direkte med `sendto()` og venter på svar med `recvfrom()` uden først at etablere en forbindelse.

---

### 3. Eksamensopslag: Mønsterbesvarelser til A.16 og Del B

Nedenstående dispositioner og mønsterbesvarelser samler de centrale eksamenspointer fra 2025-eksamenssættet (`2025-a.pdf`), så de hurtigt kan tilpasses under eksamen.

#### Opgave A.16 (4 point) — Hvorfor er kommunikationsprotokoller nødvendige?

**Kort eksamenssvar:**
> *Kommunikationsprotokoller er nødvendige, fordi distribuerede applikationer over internettet består af løst koblede systemer, der kan køre forskellige operativsystemer på forskellig hardware. Protokoller definerer et fælles kommunikationssprog og faste regler (for eksempel dataformater, adressering, byte-rækkefølge og fejlkontrol), så noderne kan fortolke hinandens beskeder korrekt og håndtere netværksproblemer som tabte pakker og beskeder i forkert rækkefølge.*

#### Opgave B.1 (12 point) — Scheduler-design til OS Challenge med varierende sværhedsgrad

Når indkommende forespørgsler i OS Challenge har varierende sværhedsgrad (forskellen mellem `start` og `end` er ikke konstant), bør scheduleren designes til at minimere den vægtede svartid (latens ganget med prioritet):

1. **Kombination af Priority Scheduling og Shortest Job First (SJF):** Hver forespørgsel har både en prioritet og en kendt maksimal arbejdsbyrde (`end - start` antal hashes). Ved at kombinere prioritetskøer med **SJF** (eller **Shortest Remaining Time First** ved preemption) sikrer man, at vigtige og korte forespørgsler bliver færdige hurtigt i stedet for at sidde fast bag lange, tunge søgninger.
2. **Hvorfor SJF er praktisk mulig her:** I generelle OS'er kender man sjældent et jobs køretid på forhånd. I OS Challenge står `start` og `end` direkte i forespørgselspakken, så scheduleren kan beregne den maksimale sværhedsgrad straks ved ankomst.
3. **Preemption:** Hvis en ny forespørgsel med højere prioritet (eller markant kortere beregning inden for samme prioritetsniveau) ankommer, bør den kunne afbryde (*preempt*) en kørende tung opgave, så højprioritets-opgaver ikke lider under høj ventetid.
4. **Undgå starvation med Aging:** Hvis der konstant ankommer korte eller højt prioriterede forespørgsler, risikerer tunge eller lavt prioriterede forespørgsler aldrig at få CPU-tid (*starvation*). Dette løses ved gradvist at øge deres prioritet over tid (**aging**).

#### Opgave B.2 (12 point) — Processer vs. Tråde & DNS-server

Første del af opgaven kræver en klar afvejning af processer over for tråde, før valget begrundes for en parallel DNS-server med lokal cache:

1. **Sammenligning af processer og tråde:**
   *   *Processer* har hver deres isolerede adresserum, hvilket beskytter mod at én proces ødelægger en andens data, men gør oprettelse, kontekstskift og datadeling mellem processer langsommere og mere hukommelseskrævende (samt kræver oprydning af zombie-processer).
   *   *Tråde* deler adresserum (kode, globale variabler og heap), er langt hurtigere at oprette og skifte imellem og gør det let at overlappe I/O og beregning. Ulempen er risikoen for *race conditions*, *deadlocks* samt manglende isolation (en fejl i én tråd kan vælte hele processen).
2. **Valg til DNS-server: Flere tråde (én tråd pr. forespørgsel eller en thread pool):**
   *   *Hovedbegrundelse (delt cache):* DNS-serveren skal først slå op i en **lokal cache**. Fordi tråde deler adresserum, kan alle tråde læse og opdatere den samme lokale cache direkte i RAM uden dyr IPC. Samtidig giver tråde lavere overhead ved hundredvis af parallelle forespørgsler og kan nemt overlappe netværks-I/O (når der spørges en højere DNS-server) med andre klienters opslag.
   *   *Relevante ulemper og løsninger:* Race conditions ved samtidig læsning og skrivning i den delte cache er stærkt relevante og løses med **mutual exclusion** (for eksempel en `pthread_mutex`, så adgangen til at opdatere og læse cachen synkroniseres sikkert uden tabte eller korrupte data). Manglende beskyttelse mellem tråde er mindre kritisk her end i for eksempel en browser, fordi alle tråde kører serverens egen kode (ikke vilkårlig tredjepartskode), og risikoen minimeres gennem streng inputvalidering og fejlhåndtering.

#### Opgave B.3 (12 point) — Forslag til nyt OS Challenge-eksperiment

Et stærkt eksperiment tager udgangspunkt i én konkret mekanisme, formulerer en klar hypotese og opstiller en kontrolleret test mod kursets benchmarks:

1. **Hypotese (for eksempel Thread Pool vs. Single-threaded eller Caching af tidligere hashes):** Ved at indføre en **thread pool** med et fast antal `pthread`-worker-tråde svarende til antallet af CPU-kerner vil serveren opnå lavere gennemsnitlig vægtet svartid (bedre score). Begrundelsen er, at hash-beregningerne kan afvikles parallelt på tværs af flere CPU-kerner (*throughput*), så én tung forespørgsel ikke blokerer efterfølgende forespørgsler. *(Alternativ hypotese: En delt hash-cache med hurtigt opslag reducerer latensen markant, når klienten genudsender tidligere forespørgsler.)*
2. **Testdesign og kontrolvariabler:** Udfør en kontrolleret A/B-test mellem den eksisterende baseline-server og den nye version under **identiske klient-parametre** (samme sværhedsgrad, ankomstinterval, gentagelsessandsynlighed og prioritetsfordeling) over flere gentagne kørsler.
3. **Evaluering:** Kontrollér først at **reliability** forbliver 100 % (alle svar er korrekte og overholder protokollen), og mål derefter om den vægtede gennemsnitlige svartid falder tydeligt og konsistent over gentagne kørsler i forhold til baseline.

---

## Tillæg A: Klassiske Eksamensfælder & Skarpe Definitioner

Dette tillæg samler de mest typiske eksamensfælder og præcise fagtermer fra øvelser, quizzer og 2025-eksamenssættet, så du undgår at miste lette point på upræcise formuleringer.

| Emne | Typisk fejl / upræcis formulering | Præcis eksamensformulering (fuld score) |
| :--- | :--- | :--- |
| **`fork()` vs. `execve()`** | At `exec()` stopper barnet efter endt kørsel | `fork()` kloner forælderen til et nyt adresserum (`0` til barn, PID til forælder). `execve()` **erstatter** barnets programkode med et nyt program. Først når det nye program kalder `exit()`, stopper det. |
| **Zombie vs. Orphan** | At barnets `exit()` fjerner zombien, eller at barnet straks bliver en orphan | Når barnet kalder `exit()`, bliver det en **zombie** i procestabellen, indtil **forælderen** kalder `waitpid()` og henter exit-koden. En **orphan** opstår kun, hvis *forælderen* dør først (så adopteres barnet af `init`). |
| **`pthread_yield()`** | At glemme hvorfor den er vigtig for user-level tråde | `pthread_exit()` afslutter tråden og frigiver dens stack; `pthread_yield()` afgiver frivilligt CPU'en. Det er **afgørende for user-level tråde**, fordi der ikke findes et clock-interrupt mellem dem — uden `yield` ville en ventende tråd *busy waite* for evigt. |
| **Working Set** | *"Hvor meget RAM processen skal bruge"* | **Working Set** er præcist **mængden af sider (*pages*), som processen har refereret til inden for de seneste $\tau$ sekunders virtuel køretid** (eller de seneste $k$ hukommelsesreferencer). **Thrashing** opstår, når RAM ikke kan rumme de aktive processers working sets. |
| **Cirkulær venten** | At foreslå *One Big Lock* eller *spinlocks/TSL* som deadlock-løsning | **Forebyggelse mod cirkulær venten:** Tildel alle ressourcer et **unikt nummer** (global nummerering), og kræv at alle processer altid anmoder om ressourcer i **strengt stigende numerisk rækkefølge**. (`TSL`/spinlocks forhindrer *ikke* deadlocks — de får bare tråde til at spinne i al evighed). |
| **I/O-softwarelag** | At blande *Device-independent OS software* og *Device drivers* sammen | **Device-independent OS software** leverer det ensartede API (`read`/`write`), buffering, navngivning (major/minor) og fejlrapportering. **Device drivers** er *enhedsspecifikke* og kommunikerer direkte med hardwarens *device controller* via registre. |
| **`htonl()` vs. `INADDR_ANY`** | At tro `htonl()` betyder *"accepter alle adresser"* | **`INADDR_ANY`** er konstanten, der accepterer forbindelser på alle lokale netkort. **`htonl()`** (*Host TO Network Long*) konverterer et 32-bit heltal (f.eks. en IP-adresse) til *big-endian* (network byte order), ligesom **`htons()`** gør for 16-bit portnumre. |
| **UDP `recvfrom()`** | At glemme hvad processen gør, mens den venter | I `SOCK_DGRAM` (UDP) droppes `listen()` og `accept()`, fordi der ikke er noget handshake. Når serveren når `recvfrom()`, **blokerer** processen (sættes på pause af OS'et), indtil et datagram ankommer. |

---

## Tillæg B: Del B-Opskrift & Ekstra Mønsterbesvarelser (12 point)

Til **Del B** (12 point) forventes et struktureret svar på ca. en halv side. Brug altid denne 4-trins opskrift, så du ikke glemmer delspørgsmål:

1. **Tag et klart valg** fra start (f.eks. tråde vs. processer, DMA vs. polling/interrupts, eller SJF/Priority).
2. **Kobl valget til scenariets kernekrav** (f.eks. delt RAM-cache, isolation mod crash fra usikker kode, eller 100 MB/s blokoverførsler).
3. **Adresser alle ulemper ved dit valg** — både dem du *løser* (f.eks. race conditions med `mutex`/read-write lock, eller zombier med `waitpid()`), og dem der er *mindre kritiske* i scenariet.
4. **Skriv dine antagelser eksplicit** (f.eks. antal kerner, eller at opgavens køretid kan estimeres fra `start`/`end`).

### Ekstra Del B-scenarie 1: Online Kode-sandkasse / Autograder (Processer som bedste valg)

**Scenarie:** En backend-server modtager C-programmer fra hundredvis af studerende samtidig, oversætter dem og kører dem med test-input. Programmerne kan indeholde *segmentation faults*, uendelige løkker eller forsøg på at læse andre brugeres hukommelse.

1. **Arkitekturvalg — Separate processer (`fork()` + `exec()`):**
   * *Begrundelse (isolation):* Fordi hvert program får sit eget **adskilte adresserum**, kan en studerendes *segfault* eller ulovlige hukommelsesadgang hverken læse andre brugeres data eller vælte selve serverprocessen.
   * *Hentning af resultat:* Før `fork()` opretter serveren en **`pipe()`**, og barnet omdirigerer sin `stdout` ind i pipen med **`dup2()`**, inden det kalder `exec()`. Exit-status hentes af forælderen via **`waitpid()`**.
2. **Ulemper og konkrete løsninger:**
   * *Tung oprettelse og høj belastning:* Processer er tungere at oprette og kontekstskifte end tråde (nyt adresserum og cache-invalidering). Dette styres ved at lægge indsendelser i en kø og højst køre $N$ processer parallelt.
   * *Uendelige løkker:* Et barn i en uendelig løkke når aldrig `exit()`. Derfor sætter **forælderen** en timeout (f.eks. via `alarm()`) og dræber barnet udefra med **`kill(pid, SIGKILL)`** (da `SIGKILL` ikke kan fanges eller ignoreres).
   * *Zombie-processer:* Når barnet afslutter (eller bliver dræbt), bliver det stående som en **zombie** i procestabellen, indtil forælderen kalder **`waitpid()`** for at rydde op.

### Ekstra Del B-scenarie 2: Højhastigheds-datalogger til overvågningskamera (I/O + Synkronisering)

**Scenarie:** En indlejret computer modtager **100 MB/s** videodata fra et kamera, flytter det i blokke til en delt buffer i RAM og analyserer det med **4 arbejdertråde**, som også deler to låse (`buffer_lock` og `gpu_lock`).

1. **Valg af I/O-metode — Direct Memory Access (DMA):**
   * *Begrundelse:* CPU'en konfigurerer DMA-controlleren én gang pr. videoblok (startadresse og antal bytes), hvorefter DMA selv flytter de 100 MB/s direkte ind i RAM og først sender **ét enkelt interrupt**, når hele blokken er klar. Det frigør CPU'en til den tunge videoanalyse.
   * *Hvorfor ikke de andre:* **Programmed I/O (polling)** binder CPU'en i en *busy-wait*-løkke, og **Interrupt-driven I/O** med ét interrupt pr. byte/ord ved 100 MB/s ville fuldstændig drukne CPU'en i afbrydelser.
2. **Synkronisering og Deadlock-forebyggelse:**
   * *Producer-Consumer uden busy waiting:* Beskyt selve bufferen med en **mutex-semaphore** (`mutex = 1`) for gensidig udelukkelse, og brug to tællesemaphorer — **`empty`** (initialiseret til bufferstørrelsen) og **`full`** (initialiseret til `0`) — så produceren sover ved fuld buffer og forbrugeren sover ved tom buffer.
   * *Undgå deadlock mellem `buffer_lock` og `gpu_lock`:* Indfør en **fast global låserækkefølge** (alle tråde tager *altid* `buffer_lock` før `gpu_lock`) for at bryde *cirkulær venten* — eller endnu bedre: kopiér videoblokken ud og slip `buffer_lock`, før `gpu_lock` tages. *(Bemærk: `TSL`/spinlocks forhindrer ikke deadlocks — de vil bare få trådene til at spinne i al evighed).*

> **Ekstra finpudsning til Opgave B.1 & B.2 (2025-eksamen):**
> *   I **B.1 (OS Challenge-scheduler)** kan du styrke dit svar ved at koble SJF/SRTF til en **thread pool**, så flere CPU-kerner udnyttes parallelt uden at lange opgaver blokerer korte.
> *   I **B.2 (DNS-server)** kan du nævne, at **read-write locks** giver højere parallelisme i den lokale cache end en almindelig mutex, fordi mange tråde må læse cachen samtidig, så længe ingen skriver.

---

## Tillæg C: C-Kodeappendix — 4 Eksamensnære Øvelser med Løsninger

Her er de fire centrale C-mønstre fra kursets kodeeksempler (`7-wait.txt`, `4-threads_mutex.txt`, `14-pipe.txt`, `15-pipe-dup.txt`, `8-kill.txt` og `9-alarm.txt`) samlet som hurtige opslagsskabeloner.

### Øvelse 1: `fork()`, `exit()` og `waitpid()` — Undgå zombier

**Opgave:** Opret en børneproces, lad den returnere statuskoden `42`, og sørg for at forælderen venter på den specifikke PID, udskriver exit-koden og rydder zombien op.

```c
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>

int main(void) {
    pid_t pid = fork();
    if (pid < 0) { perror("fork"); exit(1); }

    if (pid == 0) {
        printf("[Barn %d] Arbejder og afslutter med 42.\n", getpid());
        exit(42); // Bliver zombie indtil forælderen kalder waitpid()
    } else {
        int status;
        waitpid(pid, &status, 0); // Henter status og fjerner zombien
        if (WIFEXITED(status)) {
            printf("[Forælder %d] Barn %d sluttede med kode: %d\n",
                   getpid(), pid, WEXITSTATUS(status));
        }
    }
    return 0;
}
```

### Øvelse 2: `Pthreads` og `pthread_mutex_t` — Beskyt delt tilstand

**Opgave:** To tråde opdaterer den samme globale variabel `balance` 100.000 gange hver (én lægger til, én trækker fra). Beskyt den kritiske region mod *race conditions*.

```c
#include <stdio.h>
#include <pthread.h>

#define REPEAT 100000
pthread_mutex_t lock;
int balance = 0;

void* deposit(void *arg) {
    for (int i = 0; i < REPEAT; i++) {
        pthread_mutex_lock(&lock);
        balance += 1;
        pthread_mutex_unlock(&lock);
    }
    pthread_exit(NULL);
}

void* withdraw(void *arg) {
    for (int i = 0; i < REPEAT; i++) {
        pthread_mutex_lock(&lock);
        balance -= 1;
        pthread_mutex_unlock(&lock);
    }
    pthread_exit(NULL);
}

int main(void) {
    pthread_t t1, t2;
    pthread_mutex_init(&lock, NULL);
    pthread_create(&t1, NULL, deposit, NULL);
    pthread_create(&t2, NULL, withdraw, NULL);
    pthread_join(t1, NULL);
    pthread_join(t2, NULL);
    printf("Balance: %d\n", balance); // Altid 0 pga. mutex
    return 0;
}
```

### Øvelse 3: `pipe()` og `dup2()` — Send data fra barn til forælder

**Opgave:** Opret en pipe, lad barnet skrive en besked (eller omdirigere `stdout` før `execl`), og lad forælderen læse beskeden sikkert.

```c
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>

int main(void) {
    int link[2];
    char buf[256];
    if (pipe(link) == -1) { exit(1); }

    pid_t pid = fork();
    if (pid == 0) {
        close(link[0]);                      // Luk ubrugt læse-ende
        dup2(link[1], STDOUT_FILENO);        // Omdiriger stdout til pipe
        close(link[1]);
        execl("/bin/echo", "echo", "Hej fra barnet!", (char *)NULL);
        exit(1);
    } else {
        close(link[1]);                      // Luk ubrugt skrive-ende
        int n = read(link[0], buf, sizeof(buf) - 1);
        buf[n] = '\0';
        printf("Forælder modtog: %s", buf);
        close(link[0]);
        waitpid(pid, NULL, 0);
    }
    return 0;
}
```

### Øvelse 4: POSIX-signaler, `alarm()` og `kill()` — Timeout-kontrol

**Opgave:** Lad en forælder sætte en 2-sekunders alarm og tvangsstoppe et barn, der sidder fast i en uendelig løkke, med `SIGKILL`.

```c
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>

pid_t child_pid = -1;

void timeout_handler(int sig) {
    if (sig == SIGALRM && child_pid > 0) {
        printf("Timeout! Dræber barn %d med SIGKILL.\n", child_pid);
        kill(child_pid, SIGKILL); // Kan ikke fanges eller ignoreres
    }
}

int main(void) {
    signal(SIGALRM, timeout_handler);
    child_pid = fork();
    if (child_pid == 0) {
        while (1) { sleep(1); } // Simulerer uendelig løkke
    } else {
        alarm(2);
        waitpid(child_pid, NULL, 0); // Fjerner zombien efter SIGKILL
        printf("Barnet er afsluttet og ryddet op.\n");
    }
    return 0;
}
```
