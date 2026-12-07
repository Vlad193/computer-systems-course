# Lab 4. Процеси, системні виклики та fork() / exec() / wait()

## Таблиця PID/PPID для декількох instances

| Instance | PID | PPID |
|----------|----:|-----:|
| Process 1 | 511 | 510 |
| Process 2 | 515 | 514 |
| Process 3 | 519 | 518 |

Кожен запуск створює окремий process з власним PID. PPID — це PID shell, з якого запущено програму.

## Аналіз /proc/PID

Для запущеної `states`:

| Інформація | Результат |
|------------|-----------|
| Process name | `states` |
| PID | 383 |
| PPID | 306 |
| State | `S (sleeping)` |
| Executable | `/workspaces/computer-systems-course/labs/lab04-processes/states` |

`cmdline` містить `./states`. У `maps` видно ділянки самого executable з різними правами (`r--p`, `r-xp`, `rw-p`) та `[heap]`. Після завершення процесу `ls /proc/383` повертає `No such file or directory`.

## write() у strace

```
write(1, "Hello from process!\n", 20)   = 20
```

`1` — це file descriptor stdout, другий аргумент — це дані, `20` — це кількість bytes. Повернене значення `20` означає, що записано всі байти. `printf` — це функція бібліотеки C, яка зрештою викликає system call `write`.

Для `output.c` у терміналі:

```
write(1, "Output using printf\n", 20) = 20
write(1, "Output using write\n", 19)  = 19
```

Якщо stdout перенаправити у файл, порядок змінюється: спочатку `write`, потім `printf`, бо `printf` буферизує дані до завершення програми.

## Результат fork() experiment

```
Before fork: PID=542
PARENT: PID=542, child PID=543, fork returned=543
CHILD:  PID=543, PPID=542, fork returned=0
```

Parent PID = 542, Child PID = 543, Child PPID = 542.

`strace -f -e trace=process` показує не `fork`, а `clone(... flags=CLONE_CHILD_CLEARTID|CLONE_CHILD_SETTID|SIGCHLD ...) = 423`, далі `exit_group(0)` для обох процесів.

## Повернені значення в parent та child

Після `fork()` є два процеси, які продовжують виконання з тієї самої точки. Parent отримує PID дочірнього процесу (`> 0`), child отримує `0`. Тому один і той самий `if` веде процеси різними гілками. Значення `< 0` означає помилку.

## Результат fork_memory.c

Прогноз: child не побачить значення `300`, бо має власний address space.

```
Before fork: value=100, address=0x5d85678b2010
PARENT: PID=547 value=300 address=0x5d85678b2010
CHILD:  PID=548 value=200 address=0x5d85678b2010
```

Прогноз підтвердився. Віртуальна адреса однакова, а значення різні.

## wait() та exit status

```
PARENT: waiting for child 525
CHILD: working...
CHILD: finished
PARENT: child finished
PARENT: child exit status = 42
```

`wait()` блокує parent до завершення child. `42` — це значення, яке child повернув з `main`. `WIFEXITED` перевіряє, що child завершився нормально, `WEXITSTATUS` дістає його код.

## Результат exec() experiment

`exec_basic`:

```
Before exec: PID=426
Hello from exec!
```

`perror` не виконується. Коли замість `echo` запущено програму, що друкує свій PID:

```
Before exec: PID=438
New program PID=438
```

Новий process не створюється, програма інша, PID той самий.

## Схема fork → exec → wait

```
                 Parent
                    │
                  fork()
                    │
            ┌───────┴───────┐
          Parent           Child
            │               │
            │             exec()
          wait()          echo
            │               │
            │             exit
            ◄───────────────┘
            │
          continue
```

- `fork()` → створює дочірній process, копію батьківського;
- `exec()` → замінює програму в дочірньому process на нову;
- `wait()` → parent чекає завершення child та забирає його status.

Результат `fork_exec`:

```
PARENT: PID=528
PARENT: created child PID=529
CHILD before exec: PID=529
Program started by child
PARENT: child completed
```

## Результат zombie experiment

Без `wait()`:

```
  PID  PPID S CMD
  451   449 Z [zombie] <defunct>
State:  Z (zombie)
```

Після додавання `wait(NULL);` (та `#include <sys/wait.h>`) дочірнього процесу в списку немає: parent забрав status, і запис видалено.

## Process tree для двох fork()

Прогноз: `printf` виконається 4 рази.

```
472
├── 473
│   └── 475
└── 474
```

Результат: 4 рядки з різними PID, прогноз підтвердився. Для трьох `fork()` отримано 8 рядків.

## Аналіз process_runner

```
Parent PID: 493
Creating child...
Child PID: 494
Child PPID: 493
Executing: date
Mon Dec  7 15:53:20 UTC 2026
Child 494 completed
Exit status: 0
Parent continues
```

Parent створює child, child замінює себе переданою програмою, parent чекає через `waitpid` і визначає, як завершився child: кодом (`WIFEXITED`) чи сигналом (`WIFSIGNALED`). Для неіснуючої програми `execlp` повертає помилку, а код завершення `127`.

Фрагменти `strace -f -e trace=process ./process_runner date` (скорочено, `...` замінює частину аргументів):

Створення process:

```
clone(child_stack=NULL, flags=CLONE_CHILD_CLEARTID|CLONE_CHILD_SETTID|SIGCHLD, ...) = 503
```

Запуск нового program image:

```
[pid   503] execve("/usr/bin/date", ["date"], ...) = 0
```

Очікування та завершення child:

```
[pid   502] wait4(503,  <unfinished ...>
[pid   503] +++ exited with 0 +++
<... wait4 resumed>[{WIFEXITED(s) && WEXITSTATUS(s) == 0}], 0, NULL) = 503
```

## Відповіді на запитання до завдань

### Program та process

- Де знаходиться executable до запуску? Це файл на диску.
- Що таке PID? Унікальний ідентифікатор процесу.
- Чому PID не є властивістю executable? Його призначає ОС під час запуску, і щоразу він інший.
- Що таке PPID? PID батьківського процесу.
- Який process є parent? Shell, з якого запущено програму.
- Чому один executable створив три PID? Кожен запуск — це окремий process. Program — це пасивний файл з інструкціями, process — це його виконання.

### /proc

- Чи є `/proc/PID` самим процесом? Ні, це інтерфейс ядра з інформацією про процес.
- Що стається з `/proc/PID` після завершення? Зникає.
- Чому `/proc` корисний? Показує внутрішній стан процесу: стан, пам'ять, файли.

### Library function та system call

- Чим відрізняються `printf` та `write`? `printf` — це функція бібліотеки з форматуванням і буферизацією, `write` — це системний виклик, який передає байти ядру.

### fork()

- Скільки процесів було до `fork()` і стало після? Один, після двох.
- Що отримали parent та child? PID дочірнього процесу та `0`.
- Чи можна гарантувати порядок виводу? Ні, його визначає планувальник.

### wait()

1. **Що робить parent під час `wait()`?**
   Заблокований до завершення child.
2. **Чому `PARENT: child finished` не повинно з'явитися до завершення child?**
   Рядок друкується після `wait()`, а він повертається лише після завершення child.
3. **Що означає 42?**
   Exit status дочірнього процесу.
4. **Чи 42 є PID?**
   Ні.
5. **Навіщо потрібні `WIFEXITED` та `WEXITSTATUS`?**
   Вони розбирають значення `status`: спосіб завершення та код.

### Process states

- Під час `sleep()` процес не використовує CPU і перебуває в стані sleeping. ОС віддає CPU іншим процесам, а цей пробуджує, коли спрацює таймер.

## Відповіді на контрольні питання

1. **Чим program відрізняється від process?**
   Program — це файл з кодом, process — це програма, що виконується.
2. **Що таке PID?**
   PID — це ідентифікатор процесу.
3. **Що таке PPID?**
   PPID — це ідентифікатор батьківського процесу.
4. **Чому один executable може мати декілька PID?**
   Кожен запуск створює окремий процес.
5. **Яку роль виконує /proc/PID?**
   `/proc/PID` показує інформацію ядра про процес.
6. **Що таке system call?**
   System call — це звернення програми до ядра за послугою.
7. **Чим function call відрізняється від system call?**
   Function call виконується в user space, system call переходить у kernel mode.
8. **Яку роль виконує strace?**
   `strace` показує системні виклики процесу.
9. **Що робить fork()?**
   `fork()` створює дочірній процес.
10. **Скільки processes існує після одного успішного fork()?**
    Два.
11. **Чому fork() повертає 0 у child?**
    `0` дозволяє коду визначити, що він виконується в child.
12. **Що отримує parent як результат fork()?**
    PID дочірнього процесу.
13. **Чи мають parent і child одну спільну змінну value після fork()?**
    Ні, у кожного своя копія.
14. **Чому однакові virtual addresses у parent та child не означають спільну змінювану пам'ять?**
    Віртуальні адреси кожного процесу відображаються окремо.
15. **Що робить exec()?**
    `exec()` замінює програму поточного процесу.
16. **Чи створює exec() новий process?**
    Ні.
17. **Що відбувається з PID після успішного exec()?**
    PID не змінюється.
18. **Для чого потрібен wait()?**
    `wait()` чекає завершення child та забирає його status.
19. **Що таке exit status?**
    Exit status — це код, з яким завершилася програма.
20. **Що таке zombie process?**
    Zombie — це завершений процес, status якого ще не забрав parent.
21. **Чи zombie продовжує виконувати instructions?**
    Ні.
22. **У чому різниця між Ready, Running та Waiting?**
    Ready чекає на CPU, Running виконується, Waiting чекає на подію.
23. **Чому порядок виконання parent та child після fork() не можна просто гарантувати?**
    Порядок визначає планувальник.
24. **Як fork → exec → wait пов'язаний із роботою shell?**
    Shell виконує `fork`, у child робить `exec` команди, а сам чекає через `wait`.

## Висновок

Process — це виконання програми з власним PID та адресним простором. Програми звертаються до ядра через system calls, які видно в `strace`. `fork()` створює процес, `exec()` замінює в ньому програму, `wait()` синхронізує parent з child. Без `wait()` завершений child лишається zombie.
