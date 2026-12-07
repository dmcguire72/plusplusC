# ++C

C with "classes"

++C is a CRT and OOP framework for C. It provides "Classes" via macros, and other features expected from a common CRT. It is not C standard compliant. It requires no dependencies (other than win32's socket & kernel APIs or Linux/FreeBSD syscalls)

## Usage

### Demo

```c
#include <parr.h> // parr_t (Pointer Array)
#include <ios.pph> // cout

int program(parr_t csArgs) // cs/cstr = Standard C null-terminated string, ds/dstr = dstr_t ++C's Dynamic string
{
    CALL(cout(), fputs, "Hello, World!");
    return 0;
}
```

### Classes

```c
// examples/gemrush/engine/entities/Entity.pph/ppc
CLASS(Entity)
{
    FIELD(i32, x)
    // ...
    FIELD(u32, age)

    METHOD(void, update, (void *self, i32 dt_ms, i32 W, i32 H, i32 top))
    METHOD(void, draw,   (void *self, Platform *d))
}; CLASS_EXPORT(Entity);

// examples/gemrush/engine/entities/Fireball.pph
CLASS(Fireball, Entity)
{
    BASE(Entity)
};
CLASS_EXPORT(Fireball);

// examples/gemrush/engine/entities/Fireball.ppc
CLASS_INFO(Fireball, Entity);

// ...

IMPLEMENT(Fireball, void, draw, (void *self, Platform *d))
{
    Entity *e = AS(Entity, self);
    // ...
}

CONSTRUCTOR(Fireball)
{
    SUPER_CTOR(self, Entity);
    // ...
    METHOD_LINK(base, Fireball, draw);
}
DECONSTRUCTOR(Fireball) { SUPER_DTOR(self, Entity); }
```

```c
Fireball *fireball = NEW(Fireball);
Entity *e = AS(Entity, fireball);
```

## Build

### Prerequisites

- Linux v2.4.0+ (x86_64, x86, aarch64)
  - CMake 3.25+ / GNU Make
  - GCC 13+ or Clang 16+
  - as / GNU Assembler / GCC / Clang
- FreeBSD 14.0+ (x86_64, aarch64)
  - CMake 3.25+ & Ninja (`pkg install cmake ninja`) / GNU Make
  - Clang + lld from the base system
  - aarch64 also links `libcompiler_rt` (in base) for 128-bit `long double` helpers
- Windows Vista or later (x86_64, x86, aarch64)
  - CMake 3.25+ (Usually bundled with MSVC)
  - MSVC 2022+ or Clang (targeting MinGW or MSVC ABI)
  - Windows Vista+ win32 API (WS2_32.dll, KERNEL32.dll)
- UEFI

  - Runtime:

    > [!NOTE]
    >
    > Firmware vendors can choose which specification features they provide, this is ***not*** by any means a definitive list.
    >
    > If you run into issues, build and run the uefi-dump app and send the output.

    | Feature             | FW Version |
    | ------------------: | :--------- |
    | Base                | 2.0+       |
    | Graphics (Examples) | 2.0+ w/GOP |
    | UEFI RNG-backed SSP | 2.4+       |
    | Networking          | 2.5+ w/RNG |

    > [!NOTE]
    >
    > Call RngProtocol->GetInfo() to get information about your computer's RNG source.

  - Compilation:

    - GNU Make
    - Clang 16+
    - ~~EDK-II~~

    ++C provides it's own spec-compliant UEFI definitions, no additional dependencies like EDK-II.

Linux

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build

# make can be used (without cmake)
# make help

./build/main
```

FreeBSD

```sh
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build

# make can be used (without cmake)
# make help

./build/test
```

Windows (MSVC)

```batch
cmake -B build
cmake --build build --config Release

.\build\Release\main.exe
```

UEFI

```sh
make -f Makefile.uefi APP="<app>" DEBUG=<1/0>

# run QEMU
make -f Makefile.uefi run APP="<app>" QEMU_FLAGS="<additional flags>"
# pack out/disk.iso
make -f Makefile.uefi iso APP="<app>"
```

## Features

### Dynamic containers

- `parr_t` Pointer array
- `dstr_t` Dynamic string
- `iarr_t` Dynamic integer array

### Signals

#### signal

```c
#include <sig.h> // read the header for more info

static void handle_sigint(int sig) {
    // ...
}

int program(parr_t csArgs) {
    if (signal(SIGINT, handle_sigint) == SIG_ERR)
        return 1;
    // ...
}
```

#### sigaction

```c
#include <sig.h>

static void on_sigterm(int sig)
{
    // ...
}

bool setup_signals(void)
{
    sigaction_t act = {0};
    sigaction_t old_act = {0};

    act.sa_handler = on_sigterm;
    act.sa_flags = SA_RESTART;
    sigemptyset(&act.sa_mask);

    if (sigaction(SIGTERM, &act, &old_act) < 0)
        return false;

    return true;
}
```

#### raise

```c
#include <sig.h>

static void custom_handler(int sig)
{
    // ...
}

int program(parr_t csArgs)
{
    signal(SIGUSR1, custom_handler);
    raise(SIGUSR1);
    return 0;
}
```

#### Ignoring a signal

```c
signal(SIGINT, SIG_IGN);
```

### Streams

#### Files

```c
#include <files.pph>
#include <ios.pph> // for cout() & cerr()

void fwrite_demo(void)
{
    // "w", "w+", "r", "r+", "a", "a+"
    Stream *file = fopen("log.txt", "w");
    if (!file)
    {
        CALL(cerr(), println, "Failed to open file for writing.");
        return;
    }

    CALL(file, printf, "Application started: %s\n", "DemoApp");
    CALL(file, printf, "Count: %d, Float: %f\n", 42, 3.14159);

    CALL(file, println, "static text.");

    REMOVE(file);
}
```

#### Standard IO

```c
#include <ios.pph>

void stdio_demo(void)
{
    CALL(cout(), println, "Hello, World!");
    CALL(cerr(), printf, "Uh oh!: code %d\n", 500);

    dstr_t input = {0};
    CALL(cin(), readline, &input);
    CALL(cout(), printf, "You entered: %s\n", input.data);
    dstr_free(&input);
}
```

### Paths

```c
#include <fs.pph>
#include <dstr.h>
#include <cio.h>

void path_demo(void)
{
    dstr_t root_str = dstr_new("var/logs");
    FSPath *path = fs_path(root_str);
    dstr_free(&root_str);

    // join paths (handles separators)
    CALL(path, join, "app/debug.log");

    // output normalized path
    dstr_t full_path = CALL(path, data);
    printf("Full Path: %s\n", full_path.data);
    dstr_free(&full_path);

    // extract directory (parent) and filename (base)
    FSPath *parent = CALL(path, parent);
    FSPath *base   = CALL(path, base);

    dstr_t parent_str = CALL(parent, data);
    dstr_t base_str   = CALL(base, data);

    printf("Parent dir: %s\n", parent_str.data);
    printf("filename:    %s\n", base_str.data);

    dstr_free(&parent_str); dstr_free(&base_str);
    REMOVE(parent); REMOVE(base); REMOVE(path);
}
```

```c
#include <fs.pph>
#include <cio.h>

bool file_ops_demo(void)
{
    dstr_t name = dstr_new("test_file.tmp");
    FSPath *p = fs_path(name);
    dstr_free(&name);

    // create an empty file
    if (!CALL(p, touch)) {
        REMOVE(p); return false;
    }

    // delete the file
    if (!CALL(p, remove)) {
        REMOVE(p); return false;
    }

    REMOVE(p);

    return true;
}
```

#### Memory

```c
#include <ios.pph>
#include <mems.pph>

void memory_stream_demo(void)
{
    MemoryStream *ms = NEW(MemoryStream);
    Stream *stream = AS(Stream, ms);

    // write formatted data into memory
    CALL(stream, printf, "Message: %s (ID: %d)", "MemoryStream Test", 101);

    // rewind back to the beginning
    CALL(stream, seek, 0, FS_SEEK_SET);

    // read bytes back from the memory stream
    char buffer[64] = {0};
    i64 bytes_read = CALL(stream, read, buffer, sizeof(buffer) - 1);
    CALL(cout(), printf, "Read %lld bytes from memory: %s\n", bytes_read, buffer);

    // inspect the underlying buffer directly
    const char *raw_buf = mstream_get_buffer(ms);
    CALL(cout(), printf, "Raw contents: %s\n", raw_buf);

    REMOVE(ms);
}
```

### Sockets

```c
#include <socket.pph>
#include <cio.h>
#include <str.h>

static void run_server(void)
{
    SocketStream *listener = tcp_listen(SOCK_INADDR_ANY, 8080, 5);
    if (!listener) return;

    Stream *client = tcp_accept(listener, nullptr);
    if (client) 
    {
        CALL(client, write, "Welcome!\n", 9);
        
        char buf[64] = {0};
        CALL(client, read, buf, sizeof(buf) - 1);
        printf("Client says: %s\n", buf);
        
        REMOVE(client);
    }
    REMOVE(listener);
}

static void run_client(void)
{
    printf("Connecting to 127.0.0.1:8080...\n");
    
    Stream *conn = tcp_connect("127.0.0.1", 8080);
    if (!conn) return;

    char buf[64] = {0};
    CALL(conn, read, buf, sizeof(buf) - 1);
    printf("Server says: %s", buf);

    CALL(conn, write, "Hello!\n", 7);
    
    REMOVE(conn);
}
```

### Maps

```c
#include <map.pph>
#include <cio.h>

void map_demo(void)
{
    Map *m = NEW(Map);

    // set values (values are void pointers)
    CALL(m, set, "key1", (void *)(uintptr_t)42);
    CALL(m, set, "key2", (void *)(uintptr_t)100);

    // check and get
    if (CALL(m, contains, "key1")) 
    {
        int val = (int)(uintptr_t)CALL(m, get, "key1");
        printf("key1: %d\n", val);
    }

    // iterate through map
    size_t cursor = 0;
    const char *key;
    void *value;
    
    while (CALL(m, iterate, &cursor, &key, nullptr, &value)) 
    {
        printf("%s -> %d\n", key, (int)(uintptr_t)value);
    }

    // remove a key and free the map
    CALL(m, remove, "key1");
    REMOVE(m);
}
```

### Threads

```c
#include <thread.pph>
#include <atomic.h>
#include <cio.h>

static void *thread_task(void *arg)
{
    atomic_i32_t *counter = (atomic_i32_t *)arg;
    atomic_i32_fetch_add(counter, 1);
    return (void *)(uintptr_t)0;
}

void thread_demo(void)
{
    atomic_i32_t counter = ATOMIC_INIT(0);

    // create a thread using a function pointer
    Thread *t = thread_new_fn(thread_task, &counter);

    // start the thread
    CALL(t, start);

    // wait for it to finish
    CALL(t, join);

    printf("Counter: %d\n", atomic_i32_load(&counter));

    // cleanup
    REMOVE(t);
}
```

### Processes and pipes

Linux, FreeBSD and Windows. `proc.h` has the raw layer (`proc_pipe`, `proc_fork`, `proc_wait`, `proc_spawn`, ...), which returns `-PROC_Exxx` on failure.

```c
#include <process.pph>
#include <ios.pph>
#include <sig.h>
#include <cio.h>

void process_demo(void)
{
    // run a program, feed its stdin and read its stdout
    Process *p = process_new("sort"); // looked up in PATH
    CALL(p, redirect, PROCESS_STDIN | PROCESS_STDOUT);

    if (CALL(p, start))
    {
        Stream *in = CALL(p, get_stdin);
        CALL(in, fprint, "pear\napple\n");
        CALL(p, close_stdin); // the child now sees end-of-file

        char buf[64];
        i64 n = CALL(CALL(p, get_stdout), read, buf, sizeof(buf) - 1);
        if (n > 0)
        {
            buf[n] = '\0';
            printf("%s", buf);
        }

        CALL(p, wait);
        printf("exit code %d\n", CALL(p, get_exit_code));
    }

    REMOVE(p);
}

// run a Runnable in a forked copy of this process; its result is the exit code
void fork_demo(Runnable *job)
{
    Process *p = process_new_runnable(job);
    CALL(p, start);
    CALL(p, wait);
    REMOVE(p);
}

// pipes on their own
void pipe_demo(void)
{
    Stream *reader, *writer;
    if (processstream_pipe(&reader, &writer))
    {
        CALL(writer, fprint, "hello");
        CALL(writer, close);

        char buf[8];
        CALL(reader, read, buf, sizeof(buf));

        REMOVE(reader);
        REMOVE(writer);
    }
}
```

On windows, `proc_fork` fails with `-PROC_ENOSYS` and a `Process` made with `process_new_runnable` cannot start. Pipes, `proc_spawn` and programs ran via `Process` however work the same on Linux, Windows, and FreeBSD.

Writing to a pipe whose reader is gone raises `SIGPIPE` on Linux and FreeBSD (Windows just returns an error), ignore it with `signal(SIGPIPE, SIG_IGN)` to get an error return instead. After a fork only the calling thread exists in the child.

### Environment

`env.h` reads and changes this process's environment; `Environment` is an editable copy you can hand to a child.

```c
#include <env.h>
#include <process.pph>

void env_demo(void)
{
    env_set("MODE", "fast", true);
    dstr_t mode = env_get("MODE");
    dstr_free(&mode);
    env_unset("MODE");

    Environment *e = environment_current();
    CALL(e, set, "MODE", "slow");
    const char *m = CALL(e, get_or, "MODE", "none");
    (void)m;
    REMOVE(e);

    Process *p = process_new("mytool");
    CALL(p, set_env, "MODE", "slow");
    CALL(p, start);
    CALL(p, wait);
    REMOVE(p);
}
```

`clear_env()` gives a child an empty environment, `set_environment()` a copy of a whole `Environment`, and `Environment::apply` makes the process match the given enviroment class. Names are case-insensitive on Windows only.

### Semaphores

```c
#include <sem.h>
#include <cio.h>

void semaphore_demo(void)
{
    sem_t sem;

    // initialize with a count of 1
    sem_init(&sem, 1);

    // acquire the semaphore (blocks if count is 0)
    if (sem_wait(&sem) == SEM_SUCCESS) 
    {
        printf("Semaphore acquired!\n");

        // release the semaphore (increments count)
        sem_post(&sem);
    }

    // try to acquire without blocking
    if (sem_trywait(&sem) == SEM_SUCCESS) 
        sem_post(&sem);

    // destroy when finished
    sem_destroy(&sem);
}
```

### Condition Variables

```c
#include <cond.h>
#include <mutex.h>
#include <cio.h>

static mutex_t mtx = MUTEX_INIT;
static cond_t cv;
static bool ready = false;

static void *waiter_thread(void *arg)
{
    mutex_lock(&mtx);
    
    // wait for the condition to be signaled
    while (!ready) 
    {
        cond_wait(&cv, &mtx);
    }
    
    printf("Ready state reached!\n");
    mutex_unlock(&mtx);
    
    return nullptr;
}

void cond_demo(void)
{
    cond_init(&cv);

    // ... spawn waiter thread here ...

    mutex_lock(&mtx);
    ready = true;
    
    // wake up one waiting thread (use cond_broadcast to wake all)
    cond_signal(&cv);
    mutex_unlock(&mtx);

    // ... join thread ...

    cond_destroy(&cv);
}
```

### Leak tracing

```bash
make LEAK_TRACE=1                 # builds into build-leak
cmake -B build -DXXC_LEAK_TRACE=ON
```

It reports:

- **leaks** at `exit()` (after global destructors), grouped by allocation site;
  class instances are named (`[Conn]`)
- **double free**, free of a pointer `malloc` never returned (including pointers into
  the middle of a block), and bad `realloc`/`malloc_usable_size`
- **buffer overflow / underflow** (16 byte redzones, checked on `free` and by `leak_check()`)
- **writes to freed memory** (freed blocks are poisoned and quarantined; checked when
  they leave the quarantine and by `leak_check()`)
- new memory is filled with `0xCD`, so reads of uninitialised memory stand out

Errors print a report to stderr and trap (`SIGILL`). Leaks are only reported.

```
xxc-leak: memory leaks detected:
xxc-leak:   12 byte(s) in 1 block(s) [Conn] allocated from 0x7f1f972d3198 (exe+0x1198)
xxc-leak:     first: block 0x7f1f971d0090, 12 byte(s), allocation #10
xxc-leak: LEAK SUMMARY: 1 block(s), 12 byte(s) in 1 site(s)
```

Sites are return addresses written as `(module+0xOFFSET)`; the module is `exe`, or the
shared library the address is in (`minicrt.dll`, ...). Turn them into function and
`file:line` (build with `-g`):

```sh
./prog 2>&1 | tools/leak-symbolize.sh ./prog
```

With MSVC/PDB builds use a debugger instead, e.g. WinDbg `ln minicrt+0x89e3` for a site
`(minicrt.dll+0x89e4)` (subtract one: it is a return address).

On Windows, an access violation while tracing is also described before the process dies.
An address like `0xDDDD...` is a pointer read out of freed memory, `0xCDCD...` out of
memory that was never initialised:

    xxc-leak: access violation reading address 0xdddddddddddddddd on thread 4120
    xxc-leak:   faulting instruction at 0x7ff6... (xxc.dll+0x1a2b)
    xxc-leak:   the address looks like a pointer read out of freed memory (use after free)

Runtime options, in the `XXC_LEAK` environment variable (comma separated):

| Value   | Effect                                                              |
|---------|---------------------------------------------------------------------|
| `quiet` | no leak report at exit (errors are still fatal)                     |
| `fatal` | exit with `XXC_LEAK_EXIT_CODE` (77) if leaks were found and the exit code was 0 |

API (`<leak.h>`, always available; harmless stubs when tracing is off):

```c
#include <leak.h>

leak_mark_t m = leak_mark();            // checkpoint
run_the_thing_under_test();
if (leak_count_since(m) != 0)
    leak_report_since(m);               // prints the blocks, returns how many

leak_check();                           // verify every redzone / freed block now
leak_tag(p, "name");                    // label a block in reports (static string)
leak_ignore(p);                         // intentionally never freed: never reported
leak_baseline();                        // forget everything allocated so far
leak_stats_t st; leak_stats(&st);
```

`XXC_LEAK_IGNORE_OBJECT(obj)` does the same for a class instance and compiles to
nothing without tracing. A process created with `proc_fork` only reports what it
allocated itself.
