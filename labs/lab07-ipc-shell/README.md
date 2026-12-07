# Lab 7. Pipes, Redirection, Signals та Mini-Shell

## Read та write ends pipe

`pipe(pipefd)` повертає два дескриптори: `pipefd[0]` для читання, `pipefd[1]` для запису. Дані, записані в `pipefd[1]`, читаються з `pipefd[0]`.

```
Read end:  3
Write end: 4
Received: Hello through pipe!
```

## Descriptor map для pipe_processes.c

Одразу після `fork()`:

```
Parent                   Child
3 → pipe read            3 → pipe read
4 → pipe write           4 → pipe write
```

Після закриття непотрібних кінців:

```
Parent                   Child
4 → pipe write ──► PIPE ──► 3 → pipe read
```

## Незакритий pipe descriptor

`pipe_no_close.c`: child читає до EOF і не закриває свій write end.

```
Child received: Message from parent
```

Далі програма зависає (зупинено через 3 секунди). Після додавання `close(pipefd[1]);` на початку гілки child:

```
Child received: Message from parent
Child: EOF
```

## EOF у pipe

`read()` повертає `0` лише коли pipe порожній **і** всі write ends закриті. Поки хоч один процес тримає write end, ядро вважає, що дані ще можуть з'явитися, і `read` чекає.

## strace pipe experiment

Скорочено: показано рядки від `pipe2` до завершення `wait4`.

```
pipe2([3, 4], 0)                        = 0
clone(...)                              = 1180
[pid  1179] close(3)                    = 0
[pid  1180] close(4 <unfinished ...>
[pid  1179] write(4, "Message from parent\n", 20 <unfinished ...>
[pid  1180] <... close resumed>)        = 0
[pid  1179] <... write resumed>)        = 20
[pid  1179] close(4 <unfinished ...>
[pid  1180] read(3,  <unfinished ...>
[pid  1179] <... close resumed>)        = 0
[pid  1179] wait4(1180,  <unfinished ...>
[pid  1180] <... read resumed>"Message from parent\n", 127) = 20
[pid  1180] close(3)                    = 0
[pid  1180] write(1, "Child received: Message from par"..., 36) = 36
[pid  1180] +++ exited with 0 +++
<... wait4 resumed>NULL, 0, NULL)       = 1180
```

## dup2()

`dup2(oldfd, newfd)` робить `newfd` посиланням на той самий ресурс, що й `oldfd`. Після `dup2(fd, STDOUT_FILENO)` усе, що пишеться в stdout, потрапляє у файл. Вміст `redirected.txt`: `This goes to the file`.

`redirect_exec` так само перенаправляє `ls -l` у `ls-output.txt`.

## Descriptor map до та після redirection

```
До:                      Після dup2:              Після close(fd):
1 → terminal             1 → redirected.txt       1 → redirected.txt
3 → redirected.txt       3 → redirected.txt
```

## ls -l | wc -l

Parent створює pipe і двох дітей. Перша дитина підключає stdout до write end і виконує `ls -l`, друга підключає stdin до read end і виконує `wc -l`. Parent закриває обидва кінці та чекає обох. Результат `pipeline` збігся з результатом тієї самої команди в Bash: `12`.

## Descriptor map pipeline

```
До dup2 (обидві дитини):      Після налаштування:
0 → terminal input            Child 1: 1 → pipe write
1 → terminal output           Child 2: 0 → pipe read
3 → pipe read                 3 та 4 закриті
4 → pipe write

ls stdout ──► PIPE ──► wc stdin
```

## Результати signal experiments

`signal_int`, два натискання Ctrl+C:

```
^C
SIGINT received
^C
SIGINT received
```

Програма продовжує працювати. Після `kill -KILL PID` вона завершується одразу (`Killed`, статус `137`).

`signal_parent_child`:

```
--- default behavior ---
Parent: child terminated by signal 15
--- custom handler ---
Child: SIGTERM received, exiting
Parent: child exited with status 0
```

## SIGINT, SIGTERM, SIGKILL

| Signal | Звідки | За замовчуванням | Можна перехопити |
|--------|--------|------------------|------------------|
| `SIGINT` | Ctrl+C | завершення | так |
| `SIGTERM` | `kill`, запит на завершення | завершення | так |
| `SIGKILL` | `kill -KILL` | негайне завершення | ні |
| `SIGCHLD` | ядро, коли дочірній процес завершився чи зупинився | ігнорується | так |

## Architecture mini-shell

```
prompt → fgets → strtok
   │
   ├── exit        → вихід із циклу
   ├── cd          → chdir() у самому shell
   ├── команда     → fork → [open, dup2] → execvp ; waitpid
   └── a | b       → pipe → fork, fork → dup2 → execvp ; waitpid обох
```

- Shell ігнорує `SIGINT`, дочірній процес перед `execvp` повертає `SIG_DFL`.
- Підтримуються `>` та одна `|`. Вони мають бути відокремлені пробілами.
- Обробляються помилки `fork`, `pipe`, `open`, `dup2`, `execvp`, `chdir`, `waitpid`.

## Чому cd є built-in

Поточний каталог — це властивість процесу. Якщо виконати `chdir` у дочірньому процесі, зміниться лише його каталог, а після завершення дитини shell залишиться в старому.

## Redirection test

```
myshell> echo hello > output.txt
myshell> cat output.txt
hello
```

## Pipeline test

```
myshell> ls -l | wc -l
13
myshell> echo piped | cat > p.txt
myshell> cat p.txt
piped
```

Інші перевірки:

```
myshell> cd /tmp
myshell> pwd
/tmp
myshell> command_that_does_not_exist
execvp: No such file or directory
myshell> cd /nodir
cd: No such file or directory
myshell> ls | wc | wc
myshell: only one pipe is supported
```

## Ctrl+C test

```
myshell> sleep 30
^C
myshell> echo still-running
still-running
myshell> exit
```

Перервано лише `sleep`, shell продовжив роботу.

## strace mini-shell

Фрагменти скорочено: прибрано частину рядків, `...` замінює частину аргументів.

Для `echo hello > output.txt`:

```
1253  clone(...)                        = 1254
1253  wait4(1254,  <unfinished ...>
1254  openat(AT_FDCWD, "output.txt", O_WRONLY|O_CREAT|O_TRUNC, 0644) = 3
1254  dup2(3, 1)                        = 1
1254  close(3)                          = 0
1254  execve("/usr/bin/echo", ["echo", "hello"], ...) = 0
1254  +++ exited with 0 +++
1253  <... wait4 resumed>...            = 1254
```

Для `ls | wc -l`:

```
1253  pipe2([3, 4], 0)                  = 0
1253  clone(...)                        = 1255
1253  clone(...)                        <unfinished ...>
1255  dup2(4, 1)                        = 1
1253  <... clone resumed>...            = 1256
1253  close(3 <unfinished ...>
1255  close(3 <unfinished ...>
1253  <... close resumed>)              = 0
1253  close(4 <unfinished ...>
1256  dup2(3, 0 <unfinished ...>
1253  wait4(1255,  <unfinished ...>
1255  execve("/usr/bin/ls", ["ls"], ... <unfinished ...>
1256  execve("/usr/bin/wc", ["wc", "-l"], ... <unfinished ...>
1253  <... wait4 resumed>...            = 1255
1253  wait4(1256,  <unfinished ...>
1253  <... wait4 resumed>...            = 1256
```

`clone` — це `fork`, `openat` і `dup2` — це redirection, `pipe2` — це pipe, `execve` — це запуск програми (`execvp` перебирає каталоги з `PATH`), `wait4` — це `waitpid`.

## Відповіді на запитання до завдань

### Pipe

- Чи є pipe звичайним файлом? Ні, це буфер у ядрі.
- Чому до нього застосовні `read()` та `write()`? Ядро надає його через file descriptors.
- Чому `pipe()` повертає два дескриптори? Один для читання, другий для запису.
- Чому порожній pipe не завжди означає EOF? Поки відкритий хоч один write end, дані ще можуть надійти.

### SIGKILL

- Чому не можна встановити handler для `SIGKILL`? Ядро завершує процес, не передаючи йому керування, щоб будь-який процес можна було гарантовано зупинити.

## Відповіді на контрольні питання

1. **Що таке IPC?**
   IPC — це обмін даними та сигналами між процесами.
2. **Що створює pipe()?**
   Канал з буфером у ядрі та два дескриптори.
3. **Що означає pipefd[0]?**
   Read end.
4. **Що означає pipefd[1]?**
   Write end.
5. **Чому pipe можна використовувати через read() та write()?**
   Ядро надає pipe через file descriptors.
6. **Які descriptors отримує child після fork()?**
   Копії дескрипторів батька.
7. **Чому потрібно закривати unused pipe ends?**
   Щоб читач отримав EOF, а писач дізнався про відсутність читачів.
8. **Коли read() із pipe повертає EOF?**
   Коли pipe порожній і всі write ends закриті.
9. **Що може статися, якщо parent випадково залишить write end pipe відкритим?**
   Читач не отримає EOF і зависне.
10. **Що робить dup2()?**
    Робить один дескриптор копією іншого.
11. **Як реалізується >?**
    `open` файла, `dup2` на stdout, `close`, потім `exec`.
12. **Чому program не повинна знати, що її stdout redirected?**
    Вона пише в fd 1 незалежно від того, куди він вказує.
13. **Як побудувати program1 | program2?**
    `pipe`, два `fork`, `dup2` у кожній дитині, `exec`.
14. **Який descriptor першої program потрібно підключити до pipe?**
    stdout (fd 1).
15. **Який descriptor другої program потрібно підключити до pipe?**
    stdin (fd 0).
16. **Що таке signal?**
    Асинхронне повідомлення процесу про подію.
17. **Чим signal відрізняється від pipe?**
    Signal передає лише номер події, pipe передає потік байтів.
18. **Що робить kill()?**
    Надсилає signal процесу.
19. **Чим SIGTERM відрізняється від SIGKILL?**
    `SIGTERM` можна обробити чи ігнорувати, `SIGKILL` не можна.
20. **Чому не можна catch SIGKILL?**
    Ядро не дає процесу змінити його реакцію.
21. **Що таке SIGINT?**
    Signal переривання з клавіатури (Ctrl+C).
22. **Чому printf() не є хорошим загальним вибором для signal handler?**
    Він не async-signal-safe і може пошкодити буфери stdio.
23. **Що таке async-signal-safe function?**
    Функція, яку безпечно викликати з signal handler.
24. **Чому shell є user-space program, а не частиною kernel?**
    Shell використовує system calls, як будь-яка інша програма.
25. **Що робить fork() у shell?**
    Створює процес для команди.
26. **Що робить exec()?**
    Замінює програму процесу на команду.
27. **Для чого потрібен waitpid()?**
    Щоб дочекатися команди та не лишати zombie.
28. **Чому cd повинен бути shell built-in?**
    Каталог треба змінити в самому shell.
29. **Чому exit повинен виконуватися самим shell?**
    Завершитися має сам shell, а не дочірній процес.
30. **Чому system() не підходить для цієї лабораторної?**
    `system()` запускає інший shell і приховує механізми, які вивчаються.
31. **Що відбувається з file descriptors після exec()?**
    Відкриті дескриптори зберігаються (крім позначених close-on-exec).
32. **Як fork(), pipe() та dup2() разом створюють pipeline?**
    `pipe` створює канал, `fork` передає його дітям, `dup2` підключає до stdin та stdout.
33. **Чому pipeline processes можуть виконуватися concurrently?**
    Це окремі процеси, які планувальник виконує незалежно.
34. **Що відбувається, якщо reader pipe завершився, а writer продовжує писати?**
    Писач отримує `SIGPIPE`, а якщо сигнал ігнорується, `write` повертає помилку `EPIPE`.
35. **Які ресурси повинен закривати parent після створення pipeline?**
    Обидва кінці pipe.

## Висновок

Shell — це звичайна програма, яка поєднує `fork`, `exec` і `waitpid` для запуску команд, `open` і `dup2` для перенаправлення, `pipe` для з'єднання процесів та signals для керування ними. Закриття непотрібних дескрипторів обов'язкове, інакше читач не отримає EOF.
