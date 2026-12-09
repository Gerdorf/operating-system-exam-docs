# Syscalls i W05: forklaring

Gennemgang af alle 15 filer i W05 i den rækkefølge, de er nummereret. De bygger videre på hinanden, så det giver mening at læse dem i den rækkefølge.

---

## Først: hvad er et syscall?

Dit program kører i **user mode**. Det må regne, bruge sine egne variabler og kalde sine egne funktioner, men det må **ikke** røre hardwaren direkte. Det må altså ikke selv læse fra disken, skrive til skærmen, starte andre programmer eller tale med andre processer.

Alt det kan kun **kernen** (operativsystemets kerne), som kører i **kernel mode**. Når dit program har brug for den slags, beder det kernen om at gøre det for sig. Den anmodning hedder et **system call (syscall)**.

Man kan sammenligne det med en bank. Du (programmet) må ikke selv gå ind i boksen, så du beder kassedamen (kernen) om at hente pengene. Hun tjekker, at du har lov, og så gør hun det.

I C ser syscalls ud som almindelige funktioner, fx `fork()`, `read()` og `getpid()`. Det er små wrapper-funktioner fra C-biblioteket, som laver selve skiftet over i kernen.

To begreber dukker op hele vejen igennem:
- **Proces**: et program, der kører lige nu. Hver proces har sin egen hukommelse.
- **PID** (Process ID): et nummer, som kernen giver hver proces, så den kan kende dem fra hinanden.

---

## 1-pid.c: `getpid()`

```c
printf("[%d] My PID is %d\n", i++, getpid());
```

`getpid()` spørger kernen "hvad er mit eget ID?". Programmet skriver sit PID hvert sekund. Hvis du starter det i to terminaler på samme tid, får de forskellige PID'er, fordi de er to separate processer, selvom de kører samme program.

**Pointe:** program ≠ proces. Ét program kan køre som mange processer.

## 2-ppid.c: `getppid()`

`getppid()` giver PID'et på **forælderen**, dvs. den proces, der startede dig. Når du kører programmet fra terminalen, er forælderen din **shell** (zsh/bash). Tjek det med `echo $$` i terminalen, som viser shellens PID.

**Pointe:** processer danner et træ. Alle processer (undtagen den allerførste) har en forælder.

---

## 3-fork.c: `fork()`, det vigtigste syscall i ugen

```c
pid_t pid = fork();
```

`fork()` laver en **kopi af den proces, der kalder den**. Efter kaldet findes der to næsten identiske processer, og **begge fortsætter fra linjen lige efter `fork()`**.

Det forvirrende er, at `fork()` **returnerer to gange**, én gang i hver proces, og med forskellig værdi:

| Returværdi | Betydning |
|---|---|
| `0` | "Jeg er **barnet**" |
| `> 0` | "Jeg er **forælderen**, og tallet er mit barns PID" |
| `-1` | Fejl, der blev ikke lavet noget barn |

Derfor er mønstret altid:

```c
if (pid == 0) { /* barnets kode */ }
else          { /* forælderens kode */ }
```

Linjen `"Both parent and child will execute this."` bliver skrevet **to gange**, én gang fra hver proces.

Om `counter`: begge processer starter med `counter = 100`, og **begge** tæller op til 101, 102 … 105. De deler ikke variablen, for barnet fik sin egen kopi.

**Rækkefølgen af outputtet er ikke fast.** Det er **scheduleren** (den del af kernen, der bestemmer hvem der kører hvornår), der afgør, om forælder eller barn kører først. Kør programmet nogle gange, så kan du se det variere.

## 4-fork-global.c: heap-hukommelse bliver også kopieret

`A` peger på hukommelse fra `malloc` (heapen). Man kunne tro, at fordi det er en pointer, så deler de den. Det gør de **ikke**. Begge processer skriver `A = 51`.

Hver proces har sin egen **virtuelle hukommelse**. Pointeren har samme adresse i begge processer, men adressen peger på forskellige fysiske steder i RAM. Kernen bruger **copy-on-write**: siderne deles i starten, og først når en af processerne skriver til en side, laver kernen en rigtig kopi.

## 5-fork-shared.c: `mmap()` med delt hukommelse

```c
A = mmap(NULL, sizeof(int), PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
```

`mmap` beder kernen om et stykke hukommelse. Det vigtige flag er **`MAP_SHARED`**: hukommelsen bliver **ikke** kopieret ved fork, så forælder og barn ser præcis den samme hukommelse.

- `PROT_READ | PROT_WRITE`: man må både læse og skrive.
- `MAP_ANONYMOUS`: hukommelsen er ikke knyttet til en fil (derfor står der `-1` som fil).

Resultatet er, at den ene proces typisk skriver `51` og den anden `52`.

**Eksamenspointe, race condition:** `*A = *A + 1` er ikke ét skridt, men tre: læs, læg 1 til, skriv. Hvis begge processer læser 50, før nogen af dem når at skrive, ender begge med 51. Det er netop det problem, synkronisering (mutex/semaforer) løser senere i kurset.

## 6-fork-orph.c: forældreløse processer (orphans)

Forælderen sover i 1 sekund og afslutter. Barnet sover i 2 sekunder. Når barnet vågner, er dets forælder væk, og barnet er nu en **orphan**.

Kernen lader ikke processer være uden forælder. Barnet bliver **adopteret** af proces nr. 1 (`init`/`systemd` på Linux, `launchd` på macOS). Den anden `getppid()` i barnet viser derfor et andet tal end den første, typisk `1`.

Du vil også se, at shell-prompten dukker op **før** barnets sidste linje. Shellen venter kun på den proces, den selv startede (forælderen), og ikke på barnet.

---

## 7-wait.c: `waitpid()`

```c
waitpid(pid, &child_status, 0);
printf("... %d\n", WEXITSTATUS(child_status));
```

`waitpid` får forælderen til at **blokere** (stå stille), indtil barnet med det givne PID er færdigt. Barnet venter på `getchar()`, så forælderen hænger, indtil du trykker Enter.

- `child_status` er et tal, hvor kernen har pakket info om, hvordan barnet sluttede.
- `WEXITSTATUS(...)` er en makro, der trækker selve exit-koden ud, her `58` (det tal barnet returnerede fra `main`).

**Eksamenspointe, zombie-processer:** Når et barn er færdigt, men forælderen endnu ikke har kaldt `wait`, er barnet en **zombie**. Det kører ikke længere, men kernen gemmer stadig dets exit-status, så forælderen kan hente den. `wait` "begraver" zombien. Sammenlign med orphan (fil 6), hvor det omvendt er forælderen, der døde først.

---

## 8-kill.c: signaler og `signal()`

Et **signal** er en lille asynkron besked, som kernen leverer til en proces, en slags "prik på skulderen". Nogle eksempler:

- **`SIGINT`**: sendes når du trykker **Ctrl-C**.
- **`SIGTERM`**: sendes med `kill <PID>` fra en anden terminal, og betyder "afslut venligst".

Normalt dør processen af dem. Men:

```c
signal(SIGINT, handler);
```

registrerer en **signal handler**, dvs. en funktion, kernen skal kalde, når signalet kommer. Her ignorerer handleren signalet bare, så Ctrl-C virker ikke længere.

Sådan slipper du ud: `kill -9 <PID>` sender **`SIGKILL`**, som **ikke kan fanges eller ignoreres**. Det er en klassisk eksamensdetalje (det samme gælder `SIGSTOP`).

Navnet `kill` er misvisende. Både shell-kommandoen og syscallet `kill(pid, sig)` sender bare et signal, ikke nødvendigvis et "dræb".

## 9-alarm.c: `alarm()`

`alarm(5)` beder kernen om at sende **`SIGALRM`** til processen om 5 sekunder. Handleren sætter `flag = 0`, så while-løkken stopper. Det er en simpel timer: hovedprogrammet kører videre, og signalet afbryder det udefra.

(Lille detalje: i "rigtig" kode bør `flag` erklæres `volatile sig_atomic_t`, fordi den ændres asynkront af en handler.)

---

## 10-exec.c: `execl()`

```c
execl("/bin/ls", "ls", "-1", (char *)0);
```

`exec` **erstatter det program, processen kører, med et nyt program**. Processen beholder sit PID, men koden, hukommelsen og stakken bliver skiftet helt ud med `ls`.

Argumenterne:

- `"/bin/ls"`: stien til programmet.
- `"ls", "-1"`: det bliver programmets `argv[0]`, `argv[1]` …
- `(char *)0`: NULL-markør, der betyder "slut på argumenterne".

**Vigtigt:** `exec` **returnerer aldrig, hvis det lykkes**. Den gamle kode findes ikke længere. Derfor bliver `printf("execl fail")` kun kørt, hvis exec fejler.

**Eksamenspointe:** **fork + exec + wait** er præcis sådan din shell kører kommandoer. Når du skriver `ls`, så:

1. `fork()`-er shellen sig selv,
2. barnet `exec`-er `ls`,
3. shellen `wait`-er på barnet og viser derefter prompten igen.

---

## 11-stat.c: `stat()`

`stat` henter **metadata** om en fil uden at åbne den: størrelse, tidspunkter, rettigheder, ejer osv. Informationen kommer fra filens **inode** (filsystemets "kartotekskort" for filen) og fyldes ind i en `struct stat`. `ctime()` laver bare tidsstemplet om til læsbar tekst.

## 12-fd.c: file descriptors, `open()` og `close()`

En **file descriptor (fd)** er et lille heltal, som kernen giver dig som "håndtag" til noget, du kan læse fra eller skrive til: en fil, terminalen, en pipe osv. Alle processer starter med tre:

| fd | Navn | Normalt |
|---|---|---|
| 0 | `STDIN_FILENO` | tastaturet |
| 1 | `STDOUT_FILENO` | skærmen |
| 2 | `STDERR_FILENO` | skærmen (til fejl) |

```c
int fd = open("./temp.txt", O_WRONLY | O_CREAT, 0644);
```

- `O_WRONLY`: åbn kun til skrivning. `O_CREAT`: opret filen, hvis den ikke findes.
- `0644`: rettigheder (ejer læs/skriv, andre kun læs).
- Kernen giver altid den **laveste ledige** fd, så her bliver det **3**.

`dprintf(fd, ...)` er printf, der skriver til en bestemt fd. `close(fd)` giver håndtaget tilbage.

Prøv `./12-fd > out.txt`. STDOUT-linjen havner i filen, men STDERR-linjen kommer stadig på skærmen, fordi det er to forskellige fd'er.

## 13-X2.c: hjælpeprogram

Programmet indeholder ingen interessante syscalls. Det læser et tal fra stdin og skriver det dobbelte ud. Det er tænkt som byggesten til at lege med omdirigering i shellen:

```sh
echo 21 | ./13-X2           # 42
echo 5 | ./13-X2 | ./13-X2  # 20
```

`scanf` læser fra fd 0 og er ligeglad med, om det er tastaturet eller en pipe. Det leder op til de næste to filer.

---

## 14-pipe.c: `pipe()`, `read()` og `write()`

```c
int link[2];
pipe(link);
```

En **pipe** er en envejs-kanal i kernen. `pipe()` giver dig **to fd'er**:

- `link[0]` = **læse-enden**
- `link[1]` = **skrive-enden**

(Huskeregel: 0 er input ligesom stdin, 1 er output ligesom stdout.)

Programmet printer typisk `link[0]: 3 and link[1]: 4`, igen de laveste ledige fd'er.

Fordi pipen laves **før** `fork()`, arver barnet begge fd'er. Så:

- Barnet lukker læse-enden og `write()`'er `"hello\n"` ind i pipen.
- Forælderen lukker skrive-enden og `read()`'er fra pipen. `read` **blokerer**, indtil der er data.

**Hvorfor lukke de ubrugte ender?** En læser får først "end of file" (`read` returnerer 0), når **alle** skrive-ender er lukket. Hvis forælderen selv holdt `link[1]` åben, kunne den vente for evigt. Det er et klassisk eksamensspørgsmål.

Pipes er en form for **IPC** (inter-process communication), ligesom delt hukommelse i fil 5.

## 15-pipe-dup.c: `dup2()`, som samler det hele

```c
dup2(link[1], STDOUT_FILENO);
```

`dup2(a, b)` får fd `b` til at pege det samme sted som fd `a`. Her bliver barnets **stdout (fd 1) til skrive-enden af pipen**. Alt, hvad barnet "printer", går nu ind i pipen i stedet for ud på skærmen.

Derefter `exec`-er barnet `ls`. File descriptors **overlever exec**, så `ls` skriver helt normalt til fd 1 og ved ikke, at det i virkeligheden er en pipe. Forælderen læser outputtet fra pipen og printer det.

**Det er præcis sådan shellen laver `ls -1 | ./13-X2`:** den laver en pipe, forker to børn, `dup2`'er stdout i det ene og stdin i det andet over på pipen, og `exec`'er de to programmer.

---

## Overblik

| Syscall | Hvad den gør |
|---|---|
| `getpid` / `getppid` | Mit ID / min forælders ID |
| `fork` | Kopiér den nuværende proces (returnerer 0 i barnet, barnets PID i forælderen) |
| `mmap` (MAP_SHARED) | Hukommelse som deles mellem processer |
| `waitpid` | Vent på et barn og hent dets exit-status |
| `signal` / `kill` / `alarm` | Fang signaler / send signal / bestil SIGALRM senere |
| `exec*` | Udskift processens program med et andet |
| `stat` | Hent metadata om en fil |
| `open` / `close` / `read` / `write` | Arbejd med file descriptors |
| `pipe` | Envejs-kanal mellem processer |
| `dup2` | Omdirigér en fd (fx stdout ind i en pipe) |

**Begreber, der ofte kommer til eksamen:** user vs. kernel mode, fork returnerer to gange, copy-on-write, orphan vs. zombie, race condition ved delt hukommelse, SIGKILL kan ikke fanges, exec returnerer ikke, fork+exec+wait = shell, og hvorfor man lukker ubrugte pipe-ender.

**Tip:** Kør dem selv, fx `gcc 3-fork.c -o fork && ./fork`, og kør dem flere gange. Det er den hurtigste måde at forstå fork og rækkefølgen af outputtet på.
