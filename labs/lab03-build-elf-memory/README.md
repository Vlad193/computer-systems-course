# Lab 3. Побудова програми, ELF та організація пам'яті

## Таблиця етапів build pipeline

| Файл | Етап | Що містить | Чи може CPU виконати безпосередньо? |
|------|------|------------|-------------------------------------|
| `.c` | вихідний код | C source, текст | Ні |
| `.i` | preprocessing (`gcc -E`) | C source з обробленими директивами, текст | Ні |
| `.s` | compilation (`gcc -S`) | Assembly x86-64, текст | Ні |
| `.o` | assembly (`gcc -c`) | ELF relocatable: машинний код, дані, symbols | Ні, спочатку потрібен linking |
| executable | linking (`gcc *.o`) | ELF 64-bit pie executable, dynamically linked | Так, після завантаження ОС |

Кількість рядків: `program.c` має 18, `program.i` має 831.

| File | Representation |
|------|----------------|
| `program.c` | текст мовою C |
| `program.i` | текст мовою C після препроцесора |
| `program.s` | текст мовою Assembly |
| `program.o` | бінарний машинний код (ELF relocatable) |

## Linker error та її виправлення

`gcc -c main.c -o main.o` проходить успішно, а `gcc main.o -o app` завершується помилкою:

```
main.c:(.text+0x17): undefined reference to `calculate'
collect2: error: ld returned 1 exit status
```

У `main.c` є лише оголошення `calculate`. Компілятору цього достатньо, а linker не знаходить реалізацію.

Symbols:

```
main.o:        U calculate
               T main
               U printf
calculate.o:   T calculate
```

`U` означає, що symbol потрібен, але не визначений; `T` означає, що він визначений у `.text`. Виправлення: додати `calculate.c` з реалізацією та зібрати обидва object-файли:

```bash
gcc -c calculate.c -o calculate.o
gcc main.o calculate.o -o app
./app
```

Результат: `30`.

## Результати аналізу ELF

`readelf -h program`:

| ELF property | Значення |
|--------------|----------|
| Class | ELF64 |
| Data | 2's complement, little endian |
| Type | DYN (Position-Independent Executable file) |
| Machine | Advanced Micro Devices X86-64 |
| Entry point | 0x1060 |

## Таблиця .text / .rodata / .data / .bss

| Section | Що містить | У наших програмах |
|---------|------------|-------------------|
| `.text` | машинний код | `add`, `main` |
| `.rodata` | дані лише для читання | `"Result: %d\n"`, `message` = `Computer Systems` |
| `.data` | ініціалізовані global/static змінні | `global_value = 10`, `initialized = 123`, `static_initialized = 456` |
| `.bss` | неініціалізовані global/static змінні | `global_empty`, `uninitialized`, `static_uninitialized` |

Розміщення в `sections` (`nm`, `objdump -s`):

| Об'єкт | Адреса | nm | Section |
|--------|--------|----|---------|
| `initialized` | `0x4010` | `D` | `.data`, байти `7b000000` |
| `static_initialized` | `0x4014` | `d` | `.data`, байти `c8010000` |
| `uninitialized` | `0x401c` | `B` | `.bss` |
| `static_uninitialized` | `0x4020` | `b` | `.bss` |
| `message` | `0x2010` | `R` | `.rodata` |

Мала літера в `nm` означає локальний (`static`) symbol.

## Експеримент з великою .bss

`int uninitialized;` замінено на `int large_array[100000];`, а в `printf` замість `uninitialized` виводиться `large_array[0]`.

| | text | data | bss | розмір файла |
|--|-----:|-----:|----:|-------------:|
| до | 1450 | 608 | 16 | 16144 bytes |
| після | 1450 | 608 | 400040 | 16152 bytes |

`text` і `data` не змінилися, `bss` виросла приблизно на 400 000 bytes, а файл лише на 8 bytes. Для `.bss` у файлі зберігається тільки її розмір (тип `NOBITS`), а не нулі. Пам'ять виділяється та обнуляється під час завантаження програми.

## ldd та dynamic linking

```
linux-vdso.so.1
libc.so.6 => /lib/x86_64-linux-gnu/libc.so.6
/lib64/ld-linux-x86-64.so.2
```

Реалізація `printf` не входить в executable: у ньому є лише посилання `U printf@GLIBC_2.2.5`. Під час запуску динамічний завантажувач `ld-linux` підключає `libc.so.6`.

## Прогноз і результат розміщення змінних

| Об'єкт | Прогноз | Адреса (run 1) | Результат |
|--------|---------|----------------|-----------|
| `main` | code | `0x5afbd105c1a9` | code |
| `global_initialized` | data | `0x5afbd105f010` | data |
| `global_uninitialized` | bss | `0x5afbd105f01c` | bss |
| `static_initialized` | data | `0x5afbd105f014` | data |
| `static_uninitialized` | bss | `0x5afbd105f020` | bss |
| `local` | stack | `0x7ffd1160950c` | stack |
| dynamic allocation | heap | `0x5afbf7f1f2a0` | heap |

Три запуски:

| Запуск | `main` | `global_initialized` | `local` | dynamic |
|--------|--------|----------------------|---------|---------|
| 1 | `0x5afbd105c1a9` | `0x5afbd105f010` | `0x7ffd1160950c` | `0x5afbf7f1f2a0` |
| 2 | `0x5d4265d4f1a9` | `0x5d4265d52010` | `0x7ffef90e6c7c` | `0x5d42838982a0` |
| 3 | `0x599ed1d951a9` | `0x599ed1d98010` | `0x7ffd62dae7bc` | `0x599ee1aa02a0` |

## Концептуальна memory map

Адреси з одного запуску `memory_map`:

```
Higher addresses
┌──────────────────────────────────────────────┐
│ Stack     local                0x7fff1c41a4e4│
├──────────────────────────────────────────────┤
│ ...                                          │
├──────────────────────────────────────────────┤
│ Heap      malloc allocation    0x5bde7c5fc2a0│
├──────────────────────────────────────────────┤
│ .bss      static_uninitialized 0x5bde69e04020│
│           global_uninitialized 0x5bde69e0401c│
├──────────────────────────────────────────────┤
│ .data     static_initialized   0x5bde69e04014│
│           global_initialized   0x5bde69e04010│
├──────────────────────────────────────────────┤
│ .rodata   string literal       0x5bde69e0200e│
├──────────────────────────────────────────────┤
│ .text     show()               0x5bde69e011a9│
└──────────────────────────────────────────────┘
Lower addresses
```

## Результати stack/heap experiments

Stack:

```
level1: &a = 0x7ffffb8bfce4
level2: &b = 0x7ffffb8bfcc4
level3: &c = 0x7ffffb8bfca4
```

З кожним вкладеним викликом адреса зменшується на 32 bytes.

Heap. Прогноз: адреси не зобов'язані бути послідовними.

```
a: 0x57cf5d3ab2a0
b: 0x57cf5d3ab2c0
c: 0x57cf5d3ab2e0
```

У цьому запуску адреси зростають з кроком 32 bytes, але `malloc` цього не гарантує. Heap знаходиться в іншій частині адресного простору, ніж stack.

## Відповіді на запитання до завдань

### Preprocessing

- Чому `program.i` значно більший? У нього вставлено вміст `stdio.h` та файлів, які він підключає.
- Що сталося з `#include <stdio.h>`? Директиву замінено вмістом заголовка.
- Чи є `program.i` машинним кодом? Ні, це C source.
- Чи може CPU його виконати? Ні.

### Compilation

- Якою мовою представлений `program.s`? Assembly.
- Чи є це machine code? Ні, це текст.
- Для якої ISA? x86-64.
- Чи видно `main` та `add`? Так, як мітки.

### Object file

- Чому `program.o` виглядає інакше, ніж `program.s`? Це бінарний файл з машинним кодом, а не текст.

### Symbols

- Чи містить `program.o` реалізацію `add()`? Так (`T add`).
- Реалізацію `main()`? Так (`T main`).
- Реалізацію `printf()`? Ні (`U printf`).
- Як тоді програма використає `printf()`? Linker зв'яже посилання з бібліотекою `libc`.

### Linker error

- Чому compilation успішна, а linking ні? Компілятору достатньо оголошення функції, а linker потребує її визначення.

### ELF

- Що означає `ELF64`? 64-бітний формат ELF.
- Яка архітектура в `Machine`? x86-64.

### Dynamic libraries

- Чи є повна реалізація `printf()` в executable? Ні.
- Що означає `.so`? Shared object, тобто спільна бібліотека.
- Чому кілька програм можуть використовувати одну бібліотеку? ОС відображає той самий код бібліотеки в адресні простори різних процесів.
- Яка перевага? Менші executable, економія пам'яті, оновлення бібліотеки без перезбирання програм.

### Executable та process

- `process` на диску — це пасивний файл з кодом і даними. Запущений `./process` — це process з власним PID, пам'яттю та станом. `ps -p PID` показав рядок із командою `process`. З одного файла можна запустити кілька процесів.

### Адреси

- Які адреси близько одна до одної? `.data` та `.bss`, поруч із ними `main`.
- Чи поруч `global_initialized` і `global_uninitialized`? Так, різниця 12 bytes.
- Чи поруч `local` із global? Ні.
- Чи поруч пам'ять `malloc` із `local`? Ні.
- Що це говорить про address space? Він поділений на окремі області різного призначення.
- Чи однакові адреси при кожному запуску? Ні, через ASLR.

### Stack

- Чи змінюються адреси при вкладених викликах? Так, кожна функція отримує власний stack frame.
- У якому напрямку? У бік менших адрес.
- Чи узгоджується з моделлю x86-64? Так, stack росте вниз.

## Відповіді на контрольні питання

1. **Які основні етапи проходить C-програма до створення executable?**
   Preprocessing, compilation, assembly, linking.
2. **Що робить preprocessor?**
   Preprocessor обробляє директиви: `#include`, `#define`, умовну компіляцію.
3. **Що створює compiler?**
   Compiler створює Assembly.
4. **Що робить assembler?**
   Assembler перетворює Assembly на object file з машинним кодом.
5. **Що містить object file?**
   Object file містить машинний код, дані, таблицю symbols та інформацію для релокації.
6. **Навіщо потрібен linker?**
   Linker об'єднує object-файли та бібліотеки і зв'язує symbols.
7. **Що означає undefined reference?**
   `undefined reference` означає, що symbol використовується, але його визначення не знайдено.
8. **Що таке symbol?**
   Symbol — це ім'я функції або змінної, яке бачить linker.
9. **Чим header file відрізняється від library?**
   Header file містить оголошення, library містить скомпільовану реалізацію.
10. **Що таке ELF?**
    ELF — це формат object-файлів, executable та shared libraries в Linux.
11. **Що зазвичай містить .text?**
    `.text` містить машинний код.
12. **Що зазвичай містить .rodata?**
    `.rodata` містить дані лише для читання, зокрема рядкові літерали.
13. **У чому різниця між .data та .bss?**
    `.data` містить ініціалізовані змінні, `.bss` неініціалізовані (заповнюються нулями).
14. **Чому велика .bss не обов’язково означає такий самий приріст розміру executable?**
    У файлі зберігається лише розмір `.bss`, а не її вміст.
15. **Що показує ldd?**
    `ldd` показує shared libraries, від яких залежить executable.
16. **Чим executable відрізняється від process?**
    Executable — це файл на диску, process — це програма, що виконується.
17. **Де концептуально розташовуються local variables?**
    Local variables концептуально розташовуються на stack (або в регістрах).
18. **Для чого використовується heap?**
    Heap використовується для динамічного виділення пам'яті.
19. **Яка різниця між stack та heap?**
    Stack керується автоматично при викликах функцій, пам'яттю heap керує програма через `malloc` та `free`.
20. **Чому адреси можуть змінюватися між запусками програми?**
    Через ASLR.
21. **Що таке temporal locality?**
    Temporal locality: дані, до яких щойно зверталися, ймовірно знадобляться знову.
22. **Що таке spatial locality?**
    Spatial locality: після звернення за адресою ймовірні звернення до сусідніх адрес.

## Висновок

`program.c` проходить preprocessing, compilation, assembly та linking, після чого стає ELF executable. Оголошення потрібне компілятору, а визначення linker-у. Код і дані розкладені по секціях `.text`, `.rodata`, `.data`, `.bss`. У процесі stack та heap знаходяться в окремих областях, а адреси змінюються між запусками через ASLR.
