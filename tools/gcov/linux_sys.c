#define XXC_SYS_READ  0
#define XXC_SYS_WRITE 1
#define XXC_SYS_OPEN  2
#define XXC_SYS_CLOSE 3

static long sys3(long n, long a, long b, long c)
{
    long r;

    __asm__ volatile(
        "syscall"
        : "=a"(r)
        : "a"(n), "D"(a), "S"(b), "d"(c)
        : "rcx", "r11", "memory");

    return r;
}

static long sys_read(long fd, void *b, long n)
{
    return sys3(XXC_SYS_READ, fd, (long)b, n);
}

static long sys_write(long fd, const void *b, long n)
{
    return sys3(XXC_SYS_WRITE, fd, (long)b, n);
}

static long sys_open(const char *p, long flags, long mode)
{
    return sys3(XXC_SYS_OPEN, (long)p, flags, mode);
}

static void sys_close(long fd)
{
    sys3(XXC_SYS_CLOSE, fd, 0, 0);
}