# Lab 6. Віртуальна пам'ять, File Descriptors та I/O

## Таблиця addresses із memory_layout.c

| Об'єкт | Run 1 | Run 2 | Run 3 |
|--------|-------|-------|-------|
| function | `0x5f9cde7561c9` | `0x62b60f80a1c9` | `0x61e1fef951c9` |
| initialized global | `0x5f9cde759010` | `0x62b60f80d010` | `0x61e1fef98010` |
| uninitialized global | `0x5f9cde75901c` | `0x62b60f80d01c` | `0x61e1fef9801c` |
| static | `0x5f9cde759014` | `0x62b60f80d014` | `0x61e1fef98014` |
| heap allocation | `0x5f9d0d7512a0` | `0x62b633cad2a0` | `0x61e2355ad2a0` |
| local variable | `0x7ffd751da0fc` | `0x7ffd94932eac` | `0x7ffe2f4f9e2c` |

## Зіставлення addresses з /proc/PID/maps

| Об'єкт | Address | Mapping | Права |
|--------|---------|---------|-------|
| `main` | `0x62b8a81a8229` | `62b8a81a8000-62b8a81a9000`, executable | `r-xp` |
| `global` | `0x62b8a81ab010` | `62b8a81ab000-62b8a81ac000`, executable | `rw-p` |
| heap | `0x62b8c81b72a0` | `62b8c81b7000-62b8c81d8000`, `[heap]` | `rw-p` |
| stack | `0x7ffd0f8a15ac` | `7ffd0f881000-7ffd0f8a2000`, `[stack]` | `rw-p` |

Shared libraries: `libc.so.6` та `ld-linux-x86-64.so.2`, кожна має кілька mappings з різними правами.

## Фактичний page size

`4096` bytes (`getconf PAGE_SIZE` та `page_size`).

Для `global initialized` = `0x5f9cde759010`:

- Virtual Page Number = `0x5f9cde759`;
- Offset = `0x010` (16).

## VmSize / VmRSS до і після touching memory

| | VmSize | VmRSS |
|--|-------:|------:|
| після `malloc(100 MB)` | 105104 kB | 1632 kB |
| після запису по pages | 105104 kB | 104028 kB |

`malloc` збільшив віртуальний адресний простір, але фізичну пам'ять ще не зайняв. Pages отримали фізичні frames лише після першого запису. Блок розміщено за адресою `0x7cc0b8870010`, поза `[heap]`: великі виділення allocator робить окремим mapping.

## Invalid memory access

```
About to access invalid memory
--- SIGSEGV {si_signo=SIGSEGV, si_code=SEGV_MAPERR, si_addr=NULL} ---
+++ killed by SIGSEGV (core dumped) +++
```

Код завершення `139`. Адреса `0` не відображена в address space процесу. MMU генерує fault, ядро надсилає процесу `SIGSEGV`, і процес завершується до того, як щось буде записано.

## Результати /proc/PID/fd

```
0 -> /dev/pts/0
1 -> /dev/pts/0
2 -> /dev/pts/0
```

## Пояснення 0 / 1 / 2

| fd | Назва | Призначення |
|---:|-------|-------------|
| 0 | stdin | стандартне введення |
| 1 | stdout | стандартний вивід |
| 2 | stderr | вивід помилок |

У контейнері вони підключені до псевдотермінала, а не до фізичного пристрою.

## Результат open_file.c

```
Opened file descriptor: 3
3 -> /workspaces/computer-systems-course/labs/lab06-memory-io/example.txt
```

Дескриптори 0, 1, 2 зайняті, тому ядро видало 3. Покладатися саме на це значення не можна.

## Pathname та file descriptor

Pathname (`"example.txt"`) — це ім'я файла у файловій системі. File descriptor — це число, яке ядро повертає з `open()` і яке означає вже відкритий ресурс у межах процесу. `read`, `write`, `close` працюють з дескриптором.

## Результат file-offset experiment

Прогноз: другий `read` прочитає наступні п'ять bytes.

```
First:  [Compu]
Second: [ter S]
```

Після додавання `lseek(fd, 0, SEEK_SET)` між читаннями:

```
First:  [Compu]
Second: [Compu]
```

Прогноз підтвердився: кожен `read` зсуває offset, а `lseek` повертає його на початок.

## strace для I/O

`strace -e trace=openat,read,write,close ./read_file` (скорочено: без викликів завантажувача бібліотек):

```
openat(AT_FDCWD, "input.txt", O_RDONLY) = 3
read(3, "Computer Systems", 16)         = 16
write(1, "Computer Systems", 16)        = 16
read(3, "\nOperating Syste", 16)        = 16
write(1, "\nOperating Syste", 16)       = 16
read(3, "ms\n", 16)                     = 3
write(1, "ms\n", 3)                     = 3
read(3, "", 16)                         = 0
close(3)                                = 0
```

## stdout / stderr redirection

`./streams > normal.txt`: на екрані лишається `Error output`, а `Normal output` потрапляє у `normal.txt`. Shell перенаправив лише fd 1, fd 2 не змінився.

## Buffering до та після fflush

У фрагментах `strace` прибрано вивід самої програми між рядками.

Без `fflush`, на екрані `DABC`:

```
write(1, "D", 1)   = 1
write(1, "ABC", 3) = 3
```

З `fflush(stdout)` перед `write`, на екрані `ABCD`:

```
write(1, "ABC", 3) = 3
write(1, "D", 1)   = 1
```

Три `printf` дали один `write`: дані накопичуються в буфері stdio. `fflush` примусово віддає буфер ядру.

## Реалізація та перевірка file_copy

`file_copy.c` відкриває обидва файли, читає блоками по 4096 bytes, дописує залишок при partial write, закриває дескриптори та обробляє помилки кожного виклику.

| Перевірка | Результат |
|-----------|-----------|
| `cmp source.txt destination.txt` | status `0` |
| `cmp file_copy copy_of_file_copy` | status `0` |
| без аргументів | `Usage: ...`, status `1` |
| source не існує | `open source: No such file or directory`, status `1` |
| недоступний destination | `open destination: No such file or directory`, status `1` |
| запис у `/dev/full` | `write: No space left on device`, status `1` |

Копія executable має права `rw-r--r--`, бо програма створює файл з режимом `0644` і не переносить права джерела.

## strace для file_copy

Скорочено: без викликів завантажувача бібліотек.

```
openat(AT_FDCWD, "source.txt", O_RDONLY) = 3
openat(AT_FDCWD, "destination.txt", O_WRONLY|O_CREAT|O_TRUNC, 0644) = 4
read(3, "Operating Systems\nComputer Archi"..., 4096) = 40
write(4, "Operating Systems\nComputer Archi"..., 40) = 40
read(3, "", 4096)                       = 0
close(3)                                = 0
close(4)                                = 0
```

`openat` відповідає двом `open()`, пара `read` та `write` — це тіло циклу, `read = 0` означає кінець файла, два `close` закривають дескриптори.

## Схема data path

```
SOURCE FILE
     │  read(source, buffer, 4096)
     ▼
═══════════ Kernel ═══════════
     │
     ▼
Process Virtual Memory: buffer[4096]
     │
     ▼
═══════════ Kernel ═══════════
     │  write(destination, buffer, n)
     ▼
DESTINATION FILE
```

## Відповіді на запитання до завдань

### Адреси

- Які адреси близько одна до одної? Функція, global та static.
- Чи heap схожий на global? Старші розряди близькі, але — це окрема область.
- Чи stack в іншій області? Так.
- Чи однакові адреси між запусками? Ні, через ASLR.

### Memory permissions

- Чому code не обов'язково writable? Інструкції не повинні змінюватися, а заборона запису захищає від пошкодження коду.
- Чому data не обов'язково executable? Дані не мають виконуватися, це захищає від запуску підставленого коду.

### Invalid memory access

- Чому ОС не дозволяє записати за адресою 0? Ця адреса не відображена в пам'ять процесу.
- Як це захищає систему? Процес не може пошкодити чужу пам'ять чи ядро.
- Чи означає Segmentation fault, що RAM зламана? Ні, це помилка програми.

### write()

- Де знаходиться `message`? У віртуальній пам'яті процесу, на stack.
- Що означає `fd`? Дескриптор відкритого файла.
- Що означає `size`? Скільки bytes треба записати.
- Що повертає `write()`? Кількість записаних bytes або `-1`.

### Sequential та random access

- Sequential access читає дані по порядку, random access переходить у довільну позицію через `lseek`.

### Binary data

- Чому один цикл копіює і текст, і executable? Він працює з bytes і не залежить від їх змісту.

### Інтеграційне питання

- `read(fd, buffer, sizeof(buffer))`: `buffer` — це віртуальні адреси процесу, розбиті на pages, які MMU переводить у фізичні. Process викликає system call, керування переходить у kernel. Kernel за file descriptor знаходить відкритий file, читає дані та копіює їх у buffer.

## Відповіді на контрольні питання

1. **Що таке virtual address?**
   Virtual address — це адреса в адресному просторі процесу.
2. **Чим virtual address відрізняється від physical address?**
   Virtual address перетворюється MMU на physical address у RAM.
3. **Що таке virtual address space?**
   Virtual address space — це всі віртуальні адреси, доступні процесу.
4. **Чому два processes можуть використовувати однакову virtual address?**
   У кожного процесу своя page table.
5. **Що таке page?**
   Page — це блок віртуальної пам'яті фіксованого розміру.
6. **Що таке page frame?**
   Page frame — це такий самий блок фізичної пам'яті.
7. **Що таке page table?**
   Page table відображає pages на frames.
8. **Яку роль виконує MMU?**
   MMU перетворює адреси та перевіряє права.
9. **Що таке TLB?**
   TLB — це кеш перетворень адрес.
10. **Чим TLB miss відрізняється від page fault?**
    TLB miss означає, що перетворення немає в кеші; page fault означає, що page table не дає доступного відображення.
11. **Що таке page fault?**
    Page fault — це виняток при зверненні до недоступної page.
12. **Чи page fault завжди означає помилку програми?**
    Ні, наприклад перший запис у щойно виділену пам'ять.
13. **Як virtual memory допомагає ізолювати processes?**
    Кожен процес бачить лише власні відображення.
14. **Що означають r, w, x у memory mappings?**
    Читання, запис, виконання.
15. **Чому code не обов'язково повинен бути writable?**
    Щоб код не можна було випадково чи навмисно змінити.
16. **Чому malloc() не слід просто ототожнювати з негайним використанням такої ж кількості physical RAM?**
    Фізичні frames виділяються під час першого звернення.
17. **Що таке file descriptor?**
    File descriptor — це номер відкритого ресурсу в процесі.
18. **Чим pathname відрізняється від file descriptor?**
    Pathname — це ім'я, descriptor — це відкритий ресурс.
19. **Що зазвичай представляють descriptors 0, 1, 2?**
    stdin, stdout, stderr.
20. **Що робить open()?**
    `open()` відкриває файл і повертає descriptor.
21. **Що повертає read()?**
    Кількість прочитаних bytes, `0` або `-1`.
22. **Що означає read() == 0?**
    Кінець файла.
23. **Що повертає write()?**
    Кількість записаних bytes або `-1`.
24. **Чому потрібно враховувати partial writes?**
    `write` може записати лише частину даних.
25. **Що таке file offset?**
    Поточна позиція читання та запису.
26. **Для чого використовується lseek()?**
    Для зміни offset.
27. **Чим FILE \* відрізняється від file descriptor?**
    `FILE *` — це об'єкт бібліотеки C з буфером, descriptor — це число ядра.
28. **Чому printf() не обов'язково негайно викликає write()?**
    Дані спочатку потрапляють у буфер stdio.
29. **Що таке buffering?**
    Накопичення даних перед передачею.
30. **Що робить fflush()?**
    Передає вміст буфера ядру.
31. **Чому redirection > може працювати без зміни source code програми?**
    Shell змінює, куди вказує fd 1, до запуску програми.
32. **Чому file_copy може однаково копіювати text та binary files?**
    Вона копіює bytes.
33. **Де фізично/логічно знаходиться buffer під час read()?**
    У віртуальній пам'яті процесу.
34. **Як file descriptor, virtual memory та system call взаємодіють під час I/O?**
    Процес через system call передає ядру descriptor та адресу buffer, ядро виконує I/O і копіює дані.

## Висновок

Адреси, які бачить програма, віртуальні та поділені на pages з правами доступу. Фізична пам'ять виділяється в міру використання, а некоректний доступ зупиняє MMU та ядро. Файли й термінал доступні через file descriptors, а stdio додає над ними буферизацію.
