#!/usr/bin/env python3
import atexit, os, shutil, socket, subprocess, sys, tempfile, threading, time

try:
    import termios
    _tty_fd = sys.stdin.fileno() if sys.stdin.isatty() else None
    _tty_saved = termios.tcgetattr(_tty_fd) if _tty_fd is not None else None
except Exception:
    termios = None
    _tty_saved = None

def _restore_tty():
    if termios and _tty_saved is not None:
        try:
            termios.tcsetattr(_tty_fd, termios.TCSANOW, _tty_saved)
        except Exception:
            pass

atexit.register(_restore_tty)

EFI = "out/BOOTX64.EFI"
TIMEOUT = 240
CODE = os.environ.get("OVMF_CODE")
VARS = os.environ.get("OVMF_VARS")
args = sys.argv[1:]
while args:
    a = args.pop(0)
    if a == "--timeout":
        TIMEOUT = int(args.pop(0))
    elif a == "--code":
        CODE = args.pop(0)
    elif a == "--vars":
        VARS = args.pop(0)
    else:
        EFI = a

def pe_machine(path):
    try:
        with open(path, "rb") as f:
            hdr = f.read(0x200)
        off = int.from_bytes(hdr[0x3C:0x40], "little")
        return int.from_bytes(hdr[off + 4:off + 6], "little")
    except Exception:
        return 0

IA32 = pe_machine(EFI) == 0x14C  # IMAGE_FILE_MACHINE_I386

PAIRS_X64 = [
    ("/usr/share/OVMF/OVMF_CODE_4M.fd",          "/usr/share/OVMF/OVMF_VARS_4M.fd"),      # Debian/Ubuntu 4M
    ("/usr/share/OVMF/OVMF_CODE.fd",             "/usr/share/OVMF/OVMF_VARS.fd"),         # Debian/Ubuntu
    ("/usr/share/edk2/x64/OVMF_CODE.4m.fd",      "/usr/share/edk2/x64/OVMF_VARS.4m.fd"),  # Arch
    ("/usr/share/edk2/x64/OVMF_CODE.fd",         "/usr/share/edk2/x64/OVMF_VARS.fd"),     # Arch (older)
    ("/usr/share/edk2/ovmf/OVMF_CODE.fd",        "/usr/share/edk2/ovmf/OVMF_VARS.fd"),    # Fedora
    ("/usr/share/edk2-ovmf/x64/OVMF_CODE.fd",    "/usr/share/edk2-ovmf/x64/OVMF_VARS.fd"),# Gentoo/others
]
PAIRS_IA32 = [
    ("/usr/share/OVMF/OVMF32_CODE_4M.fd",        "/usr/share/OVMF/OVMF32_VARS_4M.fd"),    # Debian/Ubuntu (ovmf-ia32)
    ("/usr/share/edk2/ia32/OVMF_CODE.4m.fd",     "/usr/share/edk2/ia32/OVMF_VARS.4m.fd"), # Arch (edk2-ovmf)
    ("/usr/share/edk2/ia32/OVMF_CODE.fd",        "/usr/share/edk2/ia32/OVMF_VARS.fd"),    # Arch (older)
    ("/usr/share/edk2/ovmf-ia32/OVMF_CODE.fd",   "/usr/share/edk2/ovmf-ia32/OVMF_VARS.fd"), # Fedora
]
PAIRS = PAIRS_IA32 if IA32 else PAIRS_X64
if not (CODE and VARS):
    for c, v in PAIRS:
        if os.path.exists(c) and os.path.exists(v):
            CODE, VARS = CODE or c, VARS or v
            break
if not CODE or not VARS:
    sys.exit("OVMF not found; pass --code FILE --vars FILE (firmware must include the IPv4 network stack)")
print(f"firmware: {CODE}", flush=True)

def pattern(i):
    return (i * 7 + 3) & 0xFF

leak_eof = threading.Event()

def handle_tcp(conn):
    f = conn.makefile("rb")
    leaked = False
    try:
        while True:
            line = f.readline()
            if not line:
                if leaked:
                    leak_eof.set()
                return
            cmd = line.strip().decode()
            if cmd == "HELLO":
                conn.sendall(b"WORLD\n")
            elif cmd == "BULK":
                conn.sendall(bytes(pattern(i) for i in range(300000)))
            elif cmd.startswith("UP "):
                n = int(cmd.split()[1])
                data = f.read(n)
                conn.sendall(b"SUM %d\n" % (sum(data) & 0xFFFFFFFF))
            elif cmd == "SLOW":
                time.sleep(2)
                conn.sendall(b"LATE\n")
            elif cmd == "LEAK":
                leaked = True
            elif cmd == "BYE":
                return
    finally:
        conn.close()

def tcp_peer():
    s = socket.socket()
    s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    s.bind(("0.0.0.0", 9001))
    s.listen(8)
    while True:
        c, _ = s.accept()
        threading.Thread(target=handle_tcp, args=(c,), daemon=True).start()

def udp_peer():
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    s.bind(("0.0.0.0", 9002))
    while True:
        data, addr = s.recvfrom(2048)
        if data == b"NOREPLY":
            continue
        s.sendto(b"udp-pong:" + data, addr)

threading.Thread(target=tcp_peer, daemon=True).start()
threading.Thread(target=udp_peer, daemon=True).start()

work = tempfile.mkdtemp(prefix="nettest-")
esp = os.path.join(work, "esp", "EFI", "BOOT")
os.makedirs(esp)
shutil.copy(EFI, os.path.join(esp, "BOOTIA32.EFI" if IA32 else "BOOTX64.EFI"))
vars_copy = os.path.join(work, "vars.fd")
shutil.copy(VARS, vars_copy)

cmd = [
    "qemu-system-i386" if IA32 else "qemu-system-x86_64", "-machine", "q35", "-m", "256", "-nographic", "-no-reboot",
    "-drive", f"if=pflash,format=raw,readonly=on,file={CODE}",
    "-drive", f"if=pflash,format=raw,file={vars_copy}",
    "-drive", f"file=fat:rw:{os.path.join(work, 'esp')},format=raw",
    # recent edk2 (2025.02+) will not start its network stack without A FUCKING RNG
    # THIS TOOK 7 ENTIRE HOURS OF MY LIFE to track down that RNG is a CORE DEPENDENCY of networking? what?
    "-device", "virtio-rng-pci",
    "-device", "virtio-net-pci,netdev=n0",
    "-netdev", "user,id=n0,hostfwd=tcp::5555-:7777,hostfwd=udp::5556-:7778",
]
p = subprocess.Popen(cmd, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)

log = []
state = {"listening": False, "done": False}


def reader():
    buf = b""
    while True:
        ch = p.stdout.read(1)
        if not ch:
            return
        buf += ch
        if ch == b"\n":
            line = buf.decode("utf-8", "replace").replace("\x1b", "").rstrip()
            buf = b""
            line = "".join(c for c in line if c >= " " or c == "\t")
            log.append(line)
            if any(k in line for k in ("[", "PASS", "FAIL", "RESULT", "LISTENING", "DONE", "  ")) \
               and ("LISTENING" in line or "DONE" in line or "FAIL" in line or "RESULT" in line
                    or line.lstrip().startswith(("[", "connected", "local", "down", "up", "recv", "echoed",
                                                 "accepted", "udp", "connect", "1 ", "2 "))):
                print("guest|", line, flush=True)
            if line.strip() == "LISTENING tcp 7777 udp 7778" or "LISTENING tcp" in line:
                state["listening"] = True
            if line.strip() == "DONE":
                state["done"] = True


threading.Thread(target=reader, daemon=True).start()

host_results = []


def host_check(name, cond):
    host_results.append((name, bool(cond)))
    print(f"host| {'ok  ' if cond else 'FAIL'} {name}", flush=True)


def drive_guest_servers():
    u = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    u.settimeout(30)
    u.sendto(b"udp-hello", ("127.0.0.1", 5556))
    try:
        data, _ = u.recvfrom(2048)
    except Exception as e:
        data = repr(e).encode()
    host_check("guest UDP server replied", data == b"udp-srv:udp-hello")
    u.close()

    payload = os.urandom(200_000)
    c = socket.create_connection(("127.0.0.1", 5555), timeout=60)
    t = threading.Thread(target=lambda: c.sendall(payload))
    t.start()
    got = b""
    c.settimeout(60)
    try:
        while len(got) < len(payload):
            chunk = c.recv(65536)
            if not chunk:
                break
            got += chunk
    except Exception as e:
        print("host| recv error", e)
    t.join()
    host_check("guest TCP echo of 200000 bytes", got == payload)
    c.shutdown(socket.SHUT_WR)
    try:
        tail = c.recv(10)
    except Exception:
        tail = b"?"
    host_check("guest closes after our FIN (EOF)", tail == b"")
    c.close()

    c = socket.create_connection(("127.0.0.1", 5555), timeout=60)
    c.sendall(b"second")
    ack = b""
    try:
        while len(ack) < 10:
            chunk = c.recv(16)
            if not chunk:
                break
            ack += chunk
    except Exception:
        pass
    host_check("second guest connection accepted", ack == b"second-ack")
    c.close()


start = time.time()
driven = False
try:
    while time.time() - start < TIMEOUT and p.poll() is None:
        if state["listening"] and not driven:
            driven = True
            drive_guest_servers()
        if state["done"]:
            break
        time.sleep(0.2)
    if state["done"] and driven:
        host_check("exit hook closed the leaked socket (peer saw EOF)", leak_eof.wait(15))
finally:
    time.sleep(0.5)
    p.terminate()
    try:
        p.wait(timeout=5)
    except subprocess.TimeoutExpired:
        p.kill()
        p.wait()
    _restore_tty()
    shutil.rmtree(work, ignore_errors=True)

result = next((l for l in log if "RESULT:" in l), "")
print("\nguest summary:", result.strip() or "(no result line - see log below)")
fails = [l for l in log if "FAIL" in l]
if state["done"] and not driven:
    print("\nThe guest finished before reaching its server tests (see the failures above).")
ok = state["done"] and " 0 failed" in result and all(c for _, c in host_results) and len(host_results) == 5
if not ok:
    print("\n--- full guest log (tail) ---")
    print("\n".join(log[-80:]))
print("\nOVERALL:", "PASS" if ok else "FAIL")
sys.exit(0 if ok else 1)
