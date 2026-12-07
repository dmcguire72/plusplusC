// ++C C Runtime Library (libminicrt) | Platform (UEFI) -- sockets
// Copyright 2026 Daniel McGuire
// Licensed under the MIT License

#include "../sys_uefi.h"
#include <sock.h>
#include <alloc.h>
#include <mem.h>
#include <clock.h>
#include <cio.h>
#include <atexit.h>

#define NET_MAX_NICS        8
#define NET_MAX_SOCKS       64
#define NET_FD_BASE         3

#define NET_RX_BUF          (16u * 1024u)
#define NET_TX_BUF          (32u * 1024u)

#define NET_ADDR_WAIT_MS    15000u
#define NET_CLOSE_WAIT_MS   2000u
#define NET_CANCEL_WAIT_MS  2000u
#define NET_EXIT_WAIT_MS    1000u

#define NET_MSG_PEEK        0x02
#define NET_MSG_DONTWAIT    0x40

enum { NS_NEW = 0, NS_LISTEN, NS_CONNECTED, NS_CLOSED, NS_DEAD };

typedef struct net_sock {
    int    type;
    int    state;
    int    nic;
    EFI_HANDLE                    child;
    EFI_SERVICE_BINDING_PROTOCOL *sb;
    EFI_TCP4_PROTOCOL            *tcp;
    EFI_UDP4_PROTOCOL            *udp;

    bool   opt_reuse, opt_nodelay, opt_keepalive, opt_broadcast;
    u32    opt_rcvbuf, opt_sndbuf;
    u32    rcv_ms, snd_ms;
    int    backlog;

    u8     laddr[4];
    u16    lport;
    u8     raddr[4];
    u16    rport;
    bool   has_peer;

    bool   configured;
    bool   eof, shut_rd, shut_wr, fin_sent, interrupted;
    int    so_error;

    EFI_EVENT      ev_ctl;
    volatile BOOLEAN ctl_done;
    bool           ctl_pending;
    EFI_TCP4_CONNECTION_TOKEN conn;
    EFI_TCP4_LISTEN_TOKEN     lst;
    EFI_TCP4_CLOSE_TOKEN      cls;

    EFI_EVENT      ev_rx;
    volatile BOOLEAN rx_done;
    bool           rx_pending;
    EFI_TCP4_IO_TOKEN     rxtok;
    EFI_TCP4_RECEIVE_DATA rxd;
    u8            *rxbuf;
    u32            rx_off, rx_len;
    EFI_UDP4_COMPLETION_TOKEN urx;
    EFI_UDP4_RECEIVE_DATA    *uheld;

    EFI_EVENT      ev_tx;
    volatile BOOLEAN tx_done;
    bool           tx_pending;
    EFI_TCP4_IO_TOKEN      txtok;
    EFI_TCP4_TRANSMIT_DATA txd;
    u8            *txbuf;
    EFI_UDP4_COMPLETION_TOKEN utx;
    EFI_UDP4_TRANSMIT_DATA    utxd;
    EFI_UDP4_SESSION_DATA     usess;
} net_sock;

static struct {
    int        refs;
    bool       ready;
    bool       atexit_hooked;
    int        nnic;
    int        cur;
    EFI_HANDLE nics[NET_MAX_NICS];
    net_sock  *socks[NET_MAX_SOCKS];
} g;

static EFI_GUID g_tcp4_sb  = EFI_TCP4_SERVICE_BINDING_PROTOCOL_GUID;
static EFI_GUID g_tcp4     = EFI_TCP4_PROTOCOL_GUID;
static EFI_GUID g_udp4_sb  = EFI_UDP4_SERVICE_BINDING_PROTOCOL_GUID;
static EFI_GUID g_udp4     = EFI_UDP4_PROTOCOL_GUID;
static EFI_GUID g_cfg2     = EFI_IP4_CONFIG2_PROTOCOL_GUID;

static EFI_STATUS g_last_connect;

#define BS (__uefi_st->BootServices)

static inline u64 now_ns(void) { return clock_monotonic_ns(); }

static inline u64 deadline_after(u32 ms)
{
    return ms ? now_ns() + (u64)ms * 1000000ull : 0;
}

static inline bool expired(u64 deadline)
{
    return deadline != 0 && now_ns() >= deadline;
}

static inline void stall_us(UINTN us) { BS->Stall(us); }

static bool is_zero4(const u8 a[4]) { return (a[0] | a[1] | a[2] | a[3]) == 0; }
static bool eq4(const u8 a[4], const u8 b[4]) { return memcmp(a, b, 4) == 0; }

static void EFIAPI op_notify(EFI_EVENT ev, void *ctx)
{
    (void)ev;
    *(volatile BOOLEAN *)ctx = 1;
}

static int neterr(EFI_STATUS st, bool io)
{
    switch (st)
    {
    case EFI_SUCCESS:              return 0;
    case EFI_INVALID_PARAMETER:    return XXC_EINVAL;
    case EFI_UNSUPPORTED:          return XXC_EOPNOTSUPP;
    case EFI_OUT_OF_RESOURCES:     return XXC_ENOMEM;
    case EFI_NOT_READY:            return XXC_EAGAIN;
    case EFI_ACCESS_DENIED:        return io ? XXC_EPIPE : XXC_EADDRINUSE;
    case EFI_ALREADY_STARTED:      return io ? XXC_EISCONN : XXC_EADDRINUSE;
    case EFI_NOT_STARTED:          return XXC_ENOTCONN;
    case EFI_NO_MAPPING:           return XXC_ENETDOWN;
    case EFI_NO_MEDIA:             return XXC_ENETDOWN;
    case EFI_NETWORK_UNREACHABLE:  return XXC_ENETUNREACH;
    case EFI_HOST_UNREACHABLE:     return XXC_EHOSTUNREACH;
    case EFI_ICMP_ERROR:           return XXC_EHOSTUNREACH;
    case EFI_PROTOCOL_UNREACHABLE: return XXC_ECONNREFUSED;
    case EFI_PORT_UNREACHABLE:     return XXC_ECONNREFUSED;
    case EFI_CONNECTION_REFUSED:   return XXC_ECONNREFUSED;
    case EFI_CONNECTION_RESET:     return XXC_ECONNRESET;
    case EFI_CONNECTION_FIN:       return XXC_EPIPE;
    case EFI_TIMEOUT:              return XXC_ETIMEDOUT;
    case EFI_ABORTED:              return XXC_ECONNABORTED;
    case EFI_BUFFER_TOO_SMALL:     return XXC_EMSGSIZE;
    case EFI_DEVICE_ERROR:         return XXC_EIO;
    default:                       return XXC_EIO;
    }
}

static u16 pick_port(void)
{
    static u32 ctr;
    u64 t = now_ns();
    u32 x = (u32)(t ^ (t >> 17) ^ (t >> 31)) + (ctr++ * 2654435761u);
    return (u16)(49152u + (x % 16384u));
}

static bool parse_addr(const void *addr, unsigned int len, u8 ip[4], u16 *port)
{
    const sock_addr_in_t *a = (const sock_addr_in_t *)addr;
    if (addr == nullptr || len < sizeof(sock_addr_in_t))
        return false;
    if (a->sin_family != SOCK_AF_INET)
        return false;
    memcpy(ip, &a->sin_addr.s_addr, 4);
    *port = sock_ntohs(a->sin_port);
    return true;
}

static void put_addr(void *out, unsigned int *len, const u8 ip[4], u16 port)
{
    if (out == nullptr)
        return;
    sock_addr_in_t a;
    memset(&a, 0, sizeof(a));
    a.sin_family = SOCK_AF_INET;
    a.sin_port   = sock_htons(port);
    memcpy(&a.sin_addr.s_addr, ip, 4);
    unsigned int n = len ? *len : (unsigned int)sizeof(a);
    if (n > sizeof(a)) n = sizeof(a);
    memcpy(out, &a, n);
    if (len) *len = (unsigned int)sizeof(a);
}

static EFI_IP4_CONFIG2_PROTOCOL *nic_cfg2(int i)
{
    EFI_IP4_CONFIG2_PROTOCOL *c = nullptr;
    if (i < 0 || i >= g.nnic)
        return nullptr;
    if (BS->HandleProtocol(g.nics[i], &g_cfg2, (void **)&c) != EFI_SUCCESS)
        return nullptr;
    return c;
}

static bool nic_info(int i, u8 addr[4], u8 mask[4])
{
    memset(addr, 0, 4);
    memset(mask, 0, 4);

    EFI_IP4_CONFIG2_PROTOCOL *c = nic_cfg2(i);
    if (c == nullptr)
        return false;

    UINTN sz = 0;
    if (c->GetData(c, Ip4Config2DataTypeInterfaceInfo, &sz, nullptr) != EFI_BUFFER_TOO_SMALL || sz == 0)
        return false;

    void *buf = malloc(sz);
    if (buf == nullptr)
        return false;

    bool ok = false;
    if (c->GetData(c, Ip4Config2DataTypeInterfaceInfo, &sz, buf) == EFI_SUCCESS)
    {
        EFI_IP4_CONFIG2_INTERFACE_INFO *info = (EFI_IP4_CONFIG2_INTERFACE_INFO *)buf;
        memcpy(addr, info->StationAddress.Addr, 4);
        memcpy(mask, info->SubnetMask.Addr, 4);
        ok = true;
    }
    free(buf);
    return ok;
}

static void nic_kick_dhcp(int i)
{
    EFI_IP4_CONFIG2_PROTOCOL *c = nic_cfg2(i);
    if (c == nullptr)
        return;

    EFI_IP4_CONFIG2_POLICY pol = Ip4Config2PolicyMax;
    UINTN sz = sizeof(pol);
    if (c->GetData(c, Ip4Config2DataTypePolicy, &sz, &pol) != EFI_SUCCESS)
        return;
    if (pol == Ip4Config2PolicyStatic)
    {
        pol = Ip4Config2PolicyDhcp;
        c->SetData(c, Ip4Config2DataTypePolicy, sizeof(pol), &pol);
    }
}

static void s_poll(net_sock *s)
{
    if (s->tcp)      s->tcp->Poll(s->tcp);
    else if (s->udp) s->udp->Poll(s->udp);
}

static EFI_STATUS configure_retry(net_sock *s, void *cfg)
{
    u64 dl = deadline_after(NET_ADDR_WAIT_MS);
    for (;;)
    {
        EFI_STATUS st = s->tcp ? s->tcp->Configure(s->tcp, (EFI_TCP4_CONFIG_DATA *)cfg)
                               : s->udp->Configure(s->udp, (EFI_UDP4_CONFIG_DATA *)cfg);
        if (st != EFI_NO_MAPPING || cfg == nullptr || expired(dl) || s->interrupted)
            return st;
        s_poll(s);
        stall_us(10000);
    }
}

static void fill_station(net_sock *s, BOOLEAN *use_default, EFI_IPv4_ADDRESS *station, EFI_IPv4_ADDRESS *mask)
{
    u8 na[4], nm[4];
    bool known = nic_info(s->nic, na, nm);

    if (is_zero4(s->laddr) || (known && eq4(s->laddr, na)))
    {
        *use_default = 1;
        return;
    }
    *use_default = 0;
    memcpy(station->Addr, s->laddr, 4);
    if (known && !is_zero4(nm))
        memcpy(mask->Addr, nm, 4);
    else
    {
        mask->Addr[0] = 255; mask->Addr[1] = 255; mask->Addr[2] = 255; mask->Addr[3] = 0;
    }
}

static int net_wait(net_sock *s, volatile BOOLEAN *done, u64 deadline, bool nonblock)
{
    for (;;)
    {
        if (*done) return 0;
        s_poll(s);
        if (*done) return 0;
        if (nonblock) return -XXC_EAGAIN;
        if (s->interrupted) return -XXC_EINTR;
        if (expired(deadline)) return -XXC_EAGAIN;
        stall_us(50);
    }
}

static bool cancel_wait(net_sock *s, void *token, volatile BOOLEAN *done)
{
    if (s->tcp)      s->tcp->Cancel(s->tcp, (EFI_TCP4_COMPLETION_TOKEN *)token);
    else if (s->udp) s->udp->Cancel(s->udp, (EFI_UDP4_COMPLETION_TOKEN *)token);

    u64 dl = deadline_after(NET_CANCEL_WAIT_MS);
    while (!*done)
    {
        s_poll(s);
        if (*done) break;
        if (expired(dl)) return false;
        stall_us(50);
    }
    return true;
}

static net_sock *net_get(int fd)
{
    int i = fd - NET_FD_BASE;
    if (i < 0 || i >= NET_MAX_SOCKS) return nullptr;
    net_sock *s = g.socks[i];
    if (s == nullptr || s->state == NS_DEAD) return nullptr;
    return s;
}

static int slot_find(void)
{
    for (int i = 0; i < NET_MAX_SOCKS; i++)
        if (g.socks[i] == nullptr)
            return i;
    return -1;
}

static int slot_of(const net_sock *s)
{
    for (int i = 0; i < NET_MAX_SOCKS; i++)
        if (g.socks[i] == s) return i;
    return -1;
}

static bool mk_event(volatile BOOLEAN *flag, EFI_EVENT *ev)
{
    return BS->CreateEvent(EVT_NOTIFY_SIGNAL, TPL_NOTIFY, op_notify, (void *)flag, ev) == EFI_SUCCESS;
}

static void sock_release(net_sock *s)
{
    if (s->uheld && s->uheld->RecycleSignal)
        BS->SignalEvent(s->uheld->RecycleSignal);
    s->uheld = nullptr;

    if (s->ev_ctl) BS->CloseEvent(s->ev_ctl);
    if (s->ev_rx)  BS->CloseEvent(s->ev_rx);
    if (s->ev_tx)  BS->CloseEvent(s->ev_tx);
    s->ev_ctl = s->ev_rx = s->ev_tx = nullptr;

    if (s->child && s->sb)
        s->sb->DestroyChild(s->sb, s->child);
    s->child = nullptr;

    free(s->rxbuf);
    free(s->txbuf);

    int i = slot_of(s);
    if (i >= 0) g.socks[i] = nullptr;
    free(s);
}

static long sock_setup(net_sock *s, int type, int nic, EFI_HANDLE child, EFI_SERVICE_BINDING_PROTOCOL *sb)
{
    s->type  = type;
    s->nic   = nic;
    s->sb    = sb;
    s->child = child;
    s->state = NS_NEW;

    EFI_STATUS st;
    if (type == SOCK_STREAM_T)
        st = BS->HandleProtocol(child, &g_tcp4, (void **)&s->tcp);
    else
        st = BS->HandleProtocol(child, &g_udp4, (void **)&s->udp);
    if (st != EFI_SUCCESS)
        return -XXC_EPROTONOSUPPORT;

    if (!mk_event(&s->ctl_done, &s->ev_ctl) ||
        !mk_event(&s->rx_done,  &s->ev_rx)  ||
        !mk_event(&s->tx_done,  &s->ev_tx))
        return -XXC_ENOMEM;

    return 0;
}

static void tcp_refresh_endpoints(net_sock *s)
{
    EFI_TCP4_CONFIG_DATA c;
    memset(&c, 0, sizeof(c));
    if (s->tcp->GetModeData(s->tcp, nullptr, &c, nullptr, nullptr, nullptr) != EFI_SUCCESS)
        return;

    memcpy(s->raddr, c.AccessPoint.RemoteAddress.Addr, 4);
    s->rport = c.AccessPoint.RemotePort;
    if (!is_zero4(c.AccessPoint.StationAddress.Addr))
        memcpy(s->laddr, c.AccessPoint.StationAddress.Addr, 4);
    if (c.AccessPoint.StationPort)
        s->lport = c.AccessPoint.StationPort;
}

static long tcp_configure(net_sock *s, bool active)
{
    bool auto_port = (s->lport == 0);
    EFI_STATUS st = EFI_DEVICE_ERROR;

    for (int attempt = 0; attempt < 32; attempt++)
    {
        EFI_TCP4_CONFIG_DATA c;
        EFI_TCP4_OPTION      o;
        memset(&c, 0, sizeof(c));

        if (auto_port)
            s->lport = pick_port();

        c.TypeOfService = 0;
        c.TimeToLive    = 64;
        fill_station(s, &c.AccessPoint.UseDefaultAddress, &c.AccessPoint.StationAddress, &c.AccessPoint.SubnetMask);
        c.AccessPoint.StationPort = s->lport;
        if (active)
        {
            memcpy(c.AccessPoint.RemoteAddress.Addr, s->raddr, 4);
            c.AccessPoint.RemotePort = s->rport;
            c.AccessPoint.ActiveFlag = 1;
        }

        if (s->opt_nodelay || s->opt_keepalive || s->opt_rcvbuf || s->opt_sndbuf || (!active && s->backlog > 0))
        {
            memset(&o, 0, sizeof(o));
            o.ReceiveBufferSize = s->opt_rcvbuf;
            o.SendBufferSize    = s->opt_sndbuf;
            o.MaxSynBackLog     = (!active && s->backlog > 0) ? (u32)s->backlog : 0;
            if (s->opt_keepalive)
            {
                o.KeepAliveProbes   = 9;
                o.KeepAliveTime     = 7200;
                o.KeepAliveInterval = 75;
            }
            o.EnableNagle = s->opt_nodelay ? 0 : 1;
            c.ControlOption = &o;
        }

        st = configure_retry(s, &c);
        if (st == EFI_ACCESS_DENIED && auto_port)
            continue;
        break;
    }

    if (st != EFI_SUCCESS)
    {
        if (auto_port) s->lport = 0;
        return -neterr(st, false);
    }
    s->configured = true;
    return 0;
}

static void tcp_unconfigure(net_sock *s)
{
    if (s->configured)
        s->tcp->Configure(s->tcp, nullptr);
    s->configured = false;
}

static long tcp_arm_accept(net_sock *s)
{
    s->lst.NewChildHandle = nullptr;
    s->lst.CompletionToken.Event  = s->ev_ctl;
    s->lst.CompletionToken.Status = EFI_NOT_READY;
    s->ctl_done = 0;
    EFI_STATUS st = s->tcp->Accept(s->tcp, &s->lst);
    if (st != EFI_SUCCESS)
        return -neterr(st, true);
    s->ctl_pending = true;
    return 0;
}

static long tcp_listen(net_sock *s, int backlog)
{
    if (s->state == NS_LISTEN) return 0;
    if (s->state != NS_NEW)    return -XXC_EINVAL;

    s->backlog = backlog > 0 ? backlog : 8;
    long r = tcp_configure(s, false);
    if (r) return r;

    r = tcp_arm_accept(s);
    if (r)
    {
        tcp_unconfigure(s);
        return r;
    }
    s->state = NS_LISTEN;
    return 0;
}

static long net_new_socket(int type, int nic, net_sock **out);

static long tcp_accept(net_sock *l, void *addr, unsigned int *alen, int flags)
{
    if (l->state != NS_LISTEN)
        return -XXC_EINVAL;

    bool nb = (flags & NET_MSG_DONTWAIT) != 0;
    u64 dl  = deadline_after(l->rcv_ms);

    if (!l->ctl_pending)
    {
        long r = tcp_arm_accept(l);
        if (r) return r;
    }

    int w = net_wait(l, &l->ctl_done, dl, nb);
    if (w) return w;

    l->ctl_pending = false;
    EFI_STATUS st = l->lst.CompletionToken.Status;
    EFI_HANDLE child = l->lst.NewChildHandle;
    if (st != EFI_SUCCESS || child == nullptr)
    {
        if (!l->interrupted) tcp_arm_accept(l);
        return l->interrupted ? -XXC_EINTR : -neterr(st, true);
    }

    tcp_arm_accept(l);

    int i = slot_find();
    net_sock *s = (i >= 0) ? (net_sock *)calloc(1, sizeof(net_sock)) : nullptr;
    if (s == nullptr)
    {
        l->sb->DestroyChild(l->sb, child);
        return -XXC_EMFILE;
    }
    g.socks[i] = s;

    long r = sock_setup(s, SOCK_STREAM_T, l->nic, child, l->sb);
    if (r)
    {
        s->child = nullptr;
        l->sb->DestroyChild(l->sb, child);
        sock_release(s);
        return r;
    }

    s->state      = NS_CONNECTED;
    s->configured = true;
    s->opt_nodelay = l->opt_nodelay;
    s->opt_keepalive = l->opt_keepalive;
    s->rcv_ms = l->rcv_ms;
    s->snd_ms = l->snd_ms;
    tcp_refresh_endpoints(s);

    if (addr)
        put_addr(addr, alen, s->raddr, s->rport);
    return i + NET_FD_BASE;
}

static long tcp_connect(net_sock *s, const u8 ip[4], u16 port)
{
    if (s->state == NS_CONNECTED) return -XXC_EISCONN;
    if (s->state != NS_NEW)       return -XXC_EINVAL;
    if (is_zero4(ip) || port == 0) return -XXC_EINVAL;

    memcpy(s->raddr, ip, 4);
    s->rport = port;

    long r = tcp_configure(s, true);
    if (r) return r;

    s->conn.CompletionToken.Event  = s->ev_ctl;
    s->conn.CompletionToken.Status = EFI_NOT_READY;
    s->ctl_done = 0;

    EFI_STATUS st = s->tcp->Connect(s->tcp, &s->conn);
    if (st != EFI_SUCCESS)
    {
        tcp_unconfigure(s);
        return -neterr(st, false);
    }
    s->ctl_pending = true;

    int w = net_wait(s, &s->ctl_done, deadline_after(s->snd_ms), false);
    if (w)
    {
        bool back = cancel_wait(s, &s->conn, &s->ctl_done);
        if (!back)
        {
            s->state = NS_DEAD;
            return -XXC_ETIMEDOUT;
        }
        s->ctl_pending = false;
        tcp_unconfigure(s);
        return w == -XXC_EINTR ? -XXC_EINTR : -XXC_ETIMEDOUT;
    }

    s->ctl_pending = false;
    st = s->conn.CompletionToken.Status;
    if (st != EFI_SUCCESS)
    {
        tcp_unconfigure(s);
        return st == EFI_CONNECTION_RESET ? -XXC_ECONNREFUSED : -neterr(st, false);
    }

    s->state = NS_CONNECTED;
    tcp_refresh_endpoints(s);
    return 0;
}

static long tcp_arm_rx(net_sock *s)
{
    if (s->rxbuf == nullptr)
    {
        s->rxbuf = (u8 *)malloc(NET_RX_BUF);
        if (s->rxbuf == nullptr) return -XXC_ENOMEM;
    }
    s->rxd.UrgentFlag    = 0;
    s->rxd.DataLength    = NET_RX_BUF;
    s->rxd.FragmentCount = 1;
    s->rxd.FragmentTable[0].FragmentLength = NET_RX_BUF;
    s->rxd.FragmentTable[0].FragmentBuffer = s->rxbuf;

    s->rxtok.CompletionToken.Event  = s->ev_rx;
    s->rxtok.CompletionToken.Status = EFI_NOT_READY;
    s->rxtok.Packet.RxData          = &s->rxd;
    s->rx_done = 0;

    EFI_STATUS st = s->tcp->Receive(s->tcp, &s->rxtok);
    if (st == EFI_SUCCESS)
    {
        s->rx_pending = true;
        return 0;
    }
    if (st == EFI_CONNECTION_FIN)
    {
        s->eof = true;
        return 0;
    }
    return -neterr(st, true);
}

static void tcp_complete_rx(net_sock *s)
{
    s->rx_pending = false;
    EFI_STATUS st = s->rxtok.CompletionToken.Status;

    if (st == EFI_SUCCESS)
    {
        s->rx_off = 0;
        s->rx_len = s->rxd.DataLength;
    }
    else if (st == EFI_CONNECTION_FIN)
        s->eof = true;
    else
        s->so_error = neterr(st, true);
}

static long tcp_recv(net_sock *s, void *buf, size_t n, int flags)
{
    bool nb = (flags & NET_MSG_DONTWAIT) != 0;
    u64 dl  = deadline_after(s->rcv_ms);

    if (s->state != NS_CONNECTED && s->state != NS_CLOSED)
        return -XXC_ENOTCONN;
    if (n == 0)
        return 0;

    for (;;)
    {
        if (s->rx_len > s->rx_off)
        {
            size_t avail = s->rx_len - s->rx_off;
            size_t k = n < avail ? n : avail;
            if (k > 0x7fffffffu) k = 0x7fffffffu;
            memcpy(buf, s->rxbuf + s->rx_off, k);
            if (!(flags & NET_MSG_PEEK))
                s->rx_off += (u32)k;
            return (long)k;
        }
        if (s->so_error)
        {
            int e = s->so_error;
            s->so_error = 0;
            s->eof = true;
            return -e;
        }
        if (s->eof || s->shut_rd || s->state == NS_CLOSED)
            return 0;

        if (!s->rx_pending)
        {
            long r = tcp_arm_rx(s);
            if (r) return r;
            if (s->eof) continue;
        }

        int w = net_wait(s, &s->rx_done, dl, nb);
        if (w) return w;
        tcp_complete_rx(s);
    }
}

static void tcp_reap_tx(net_sock *s)
{
    if (s->tx_pending && s->tx_done)
    {
        s->tx_pending = false;
        EFI_STATUS st = s->txtok.CompletionToken.Status;
        if (st != EFI_SUCCESS)
            s->so_error = neterr(st, true);
    }
}

static long tcp_send(net_sock *s, const void *buf, size_t n, int flags)
{
    bool nb = (flags & NET_MSG_DONTWAIT) != 0;
    u64 dl  = deadline_after(s->snd_ms);

    if (s->shut_wr || s->fin_sent) return -XXC_EPIPE;
    if (s->state != NS_CONNECTED) return -XXC_ENOTCONN;
    if (n == 0) return 0;

    if (s->txbuf == nullptr)
    {
        s->txbuf = (u8 *)malloc(NET_TX_BUF);
        if (s->txbuf == nullptr) return -XXC_ENOMEM;
    }

    const u8 *p = (const u8 *)buf;
    size_t total = 0;

    while (total < n)
    {
        tcp_reap_tx(s);
        if (s->so_error)
        {
            int e = s->so_error;
            s->so_error = 0;
            s->shut_wr = true;
            return total ? (long)total : -e;
        }
        if (s->tx_pending)
        {
            int w = net_wait(s, &s->tx_done, dl, nb);
            if (w) return total ? (long)total : w;
            continue;
        }

        size_t chunk = n - total;
        if (chunk > NET_TX_BUF) chunk = NET_TX_BUF;
        memcpy(s->txbuf, p + total, chunk);

        s->txd.Push          = 1;
        s->txd.Urgent        = 0;
        s->txd.DataLength    = (u32)chunk;
        s->txd.FragmentCount = 1;
        s->txd.FragmentTable[0].FragmentLength = (u32)chunk;
        s->txd.FragmentTable[0].FragmentBuffer = s->txbuf;

        s->txtok.CompletionToken.Event  = s->ev_tx;
        s->txtok.CompletionToken.Status = EFI_NOT_READY;
        s->txtok.Packet.TxData          = &s->txd;
        s->tx_done = 0;

        EFI_STATUS st = s->tcp->Transmit(s->tcp, &s->txtok);
        if (st == EFI_NOT_READY)
        {
            s_poll(s);
            if (nb || expired(dl))
                return total ? (long)total : -XXC_EAGAIN;
            stall_us(50);
            continue;
        }
        if (st != EFI_SUCCESS)
            return total ? (long)total : -neterr(st, true);

        s->tx_pending = true;
        total += chunk;
        if (nb) break;
    }
    return (long)total;
}

static bool tcp_teardown(net_sock *s, bool graceful, u32 budget_ms)
{
    bool clean = true;

    if (s->state == NS_LISTEN)
    {
        if (s->ctl_pending)
        {
            clean = cancel_wait(s, nullptr, &s->ctl_done);
            s->ctl_pending = !clean;
        }
    }
    else
    {
        if (s->rx_pending)
        {
            if (cancel_wait(s, &s->rxtok, &s->rx_done)) s->rx_pending = false;
            else clean = false;
        }

        if (s->tx_pending && graceful)
        {
            net_wait(s, &s->tx_done, deadline_after(budget_ms), false);
            tcp_reap_tx(s);
        }
        if (s->tx_pending)
        {
            if (cancel_wait(s, &s->txtok, &s->tx_done)) s->tx_pending = false;
            else clean = false;
        }

        if (s->state == NS_CONNECTED && !s->fin_sent && s->configured)
        {
            s->cls.AbortOnClose = graceful ? 0 : 1;
            s->cls.CompletionToken.Event  = s->ev_ctl;
            s->cls.CompletionToken.Status = EFI_NOT_READY;
            s->ctl_done = 0;
            if (s->tcp->Close(s->tcp, &s->cls) == EFI_SUCCESS)
            {
                s->ctl_pending = true;
                int w = net_wait(s, &s->ctl_done, deadline_after(budget_ms), false);
                if (w && !cancel_wait(s, &s->cls, &s->ctl_done)) clean = false;
                else s->ctl_pending = false;
            }
            s->fin_sent = true;
        }
    }

    if (clean)
        tcp_unconfigure(s);
    return clean;
}

static long udp_configure(net_sock *s)
{
    if (s->configured) return 0;

    bool auto_port = (s->lport == 0);
    EFI_STATUS st = EFI_DEVICE_ERROR;

    for (int attempt = 0; attempt < 32; attempt++)
    {
        EFI_UDP4_CONFIG_DATA c;
        memset(&c, 0, sizeof(c));

        if (auto_port)
            s->lport = pick_port();

        c.AcceptBroadcast    = s->opt_broadcast;
        c.AllowDuplicatePort = s->opt_reuse;
        c.TimeToLive         = 64;
        fill_station(s, &c.UseDefaultAddress, &c.StationAddress, &c.SubnetMask);
        c.StationPort = s->lport;

        st = configure_retry(s, &c);
        if (st == EFI_ACCESS_DENIED && auto_port)
            continue;
        break;
    }

    if (st != EFI_SUCCESS)
    {
        if (auto_port) s->lport = 0;
        return -neterr(st, false);
    }
    s->configured = true;
    return 0;
}

static bool udp_reset(net_sock *s)
{
    if (s->rx_pending)
    {
        if (!cancel_wait(s, &s->urx, &s->rx_done)) return false;
        s->rx_pending = false;
    }
    if (s->tx_pending)
    {
        if (!cancel_wait(s, &s->utx, &s->tx_done)) return false;
        s->tx_pending = false;
    }
    if (s->uheld && s->uheld->RecycleSignal)
        BS->SignalEvent(s->uheld->RecycleSignal);
    s->uheld = nullptr;
    if (s->configured)
        s->udp->Configure(s->udp, nullptr);
    s->configured = false;
    return true;
}

static long udp_sendto(net_sock *s, const void *buf, size_t n, int flags, const u8 dip[4], u16 dport)
{
    bool nb = (flags & NET_MSG_DONTWAIT) != 0;

    if (n == 0 || n > 65507u)
        return n == 0 ? -XXC_EINVAL : -XXC_EMSGSIZE;

    long r = udp_configure(s);
    if (r) return r;

    memset(&s->usess, 0, sizeof(s->usess));
    memcpy(s->usess.DestinationAddress.Addr, dip, 4);
    s->usess.DestinationPort = dport;

    s->utxd.UdpSessionData = &s->usess;
    s->utxd.GatewayAddress = nullptr;
    s->utxd.DataLength     = (u32)n;
    s->utxd.FragmentCount  = 1;
    s->utxd.FragmentTable[0].FragmentLength = (u32)n;
    s->utxd.FragmentTable[0].FragmentBuffer = (void *)buf;

    s->utx.Event         = s->ev_tx;
    s->utx.Status        = EFI_NOT_READY;
    s->utx.Packet.TxData = &s->utxd;
    s->tx_done = 0;

    EFI_STATUS st = s->udp->Transmit(s->udp, &s->utx);
    if (st != EFI_SUCCESS)
        return -neterr(st, true);
    s->tx_pending = true;

    int w = net_wait(s, &s->tx_done, deadline_after(s->snd_ms), nb);
    if (w)
    {
        if (!cancel_wait(s, &s->utx, &s->tx_done))
        {
            s->state = NS_DEAD;
            return -XXC_EAGAIN;
        }
        s->tx_pending = false;
        return w;
    }
    s->tx_pending = false;
    st = s->utx.Status;
    if (st != EFI_SUCCESS)
        return -neterr(st, true);
    return (long)n;
}

static long udp_recvfrom(net_sock *s, void *buf, size_t n, int flags, void *addr, unsigned int *alen)
{
    bool nb = (flags & NET_MSG_DONTWAIT) != 0;
    u64 dl  = deadline_after(s->rcv_ms);

    long r = udp_configure(s);
    if (r) return r;

    for (;;)
    {
        if (s->uheld == nullptr)
        {
            if (!s->rx_pending)
            {
                s->urx.Event         = s->ev_rx;
                s->urx.Status        = EFI_NOT_READY;
                s->urx.Packet.RxData = nullptr;
                s->rx_done = 0;
                EFI_STATUS st = s->udp->Receive(s->udp, &s->urx);
                if (st != EFI_SUCCESS)
                    return -neterr(st, true);
                s->rx_pending = true;
            }

            int w = net_wait(s, &s->rx_done, dl, nb);
            if (w) return w;
            s->rx_pending = false;

            if (s->urx.Status != EFI_SUCCESS)
                return -neterr(s->urx.Status, true);
            if (s->urx.Packet.RxData == nullptr)
                continue;

            s->uheld = s->urx.Packet.RxData;

            if (s->has_peer &&
                (!eq4(s->uheld->UdpSession.SourceAddress.Addr, s->raddr) ||
                 s->uheld->UdpSession.SourcePort != s->rport))
            {
                BS->SignalEvent(s->uheld->RecycleSignal);
                s->uheld = nullptr;
                continue;
            }
        }

        EFI_UDP4_RECEIVE_DATA *d = s->uheld;
        size_t copied = 0;
        for (UINT32 i = 0; i < d->FragmentCount && copied < n; i++)
        {
            size_t k = d->FragmentTable[i].FragmentLength;
            if (k > n - copied) k = n - copied;
            memcpy((u8 *)buf + copied, d->FragmentTable[i].FragmentBuffer, k);
            copied += k;
        }
        if (addr)
            put_addr(addr, alen, d->UdpSession.SourceAddress.Addr, d->UdpSession.SourcePort);

        if (!(flags & NET_MSG_PEEK))
        {
            BS->SignalEvent(d->RecycleSignal);
            s->uheld = nullptr;
        }
        return (long)copied;
    }
}

static long net_new_socket(int type, int nic, net_sock **out)
{
    int i = slot_find();
    if (i < 0) return -XXC_EMFILE;

    EFI_STATUS st;
    EFI_SERVICE_BINDING_PROTOCOL *sb = nullptr;
    st = BS->HandleProtocol(g.nics[nic], type == SOCK_STREAM_T ? &g_tcp4_sb : &g_udp4_sb, (void **)&sb);
    if (st != EFI_SUCCESS || sb == nullptr)
        return -XXC_EPROTONOSUPPORT;

    net_sock *s = (net_sock *)calloc(1, sizeof(net_sock));
    if (s == nullptr) return -XXC_ENOMEM;

    EFI_HANDLE child = nullptr;
    st = sb->CreateChild(sb, &child);
    if (st != EFI_SUCCESS)
    {
        free(s);
        return -neterr(st, false);
    }

    g.socks[i] = s;
    long r = sock_setup(s, type, nic, child, sb);
    if (r)
    {
        sock_release(s);
        return r;
    }
    *out = s;
    return i + NET_FD_BASE;
}

static void net_close_sock(net_sock *s, bool quick)
{
    u32 budget = quick ? NET_EXIT_WAIT_MS : NET_CLOSE_WAIT_MS;
    bool clean = true;

    s->interrupted = false;
    if (s->type == SOCK_STREAM_T)
    {
        if (s->state != NS_DEAD)
            clean = tcp_teardown(s, true, budget);
    }
    else
        clean = udp_reset(s);

    if (!clean || s->state == NS_DEAD)
    {
        s->state = NS_DEAD;
        return;
    }
    sock_release(s);
}

static void net_atexit(void)
{
    for (int i = 0; i < NET_MAX_SOCKS; i++)
        if (g.socks[i] && g.socks[i]->state != NS_DEAD)
            net_close_sock(g.socks[i], true);
}

static UINTN net_connect_drivers(void)
{
    EFI_GUID snp = EFI_SIMPLE_NETWORK_PROTOCOL_GUID;
    UINTN n = 0;
    EFI_HANDLE *h = nullptr;

    if (BS->LocateHandleBuffer(ByProtocol, &snp, nullptr, &n, &h) != EFI_SUCCESS || h == nullptr)
        return 0;

    for (UINTN i = 0; i < n; i++)
        g_last_connect = BS->ConnectController(h[i], nullptr, nullptr, 1);
    BS->FreePool(h);
    return n;
}

static UINTN count_handles(EFI_GUID *guid)
{
    UINTN n = 0;
    EFI_HANDLE *h = nullptr;
    if (BS->LocateHandleBuffer(ByProtocol, guid, nullptr, &n, &h) != EFI_SUCCESS)
        return 0;
    if (h) BS->FreePool(h);
    return n;
}

bool __uefi_net_rng_present(void)
{
    EFI_GUID rng = EFI_RNG_PROTOCOL_GUID;
    return count_handles(&rng) != 0;
}

void __uefi_net_diag(char *buf, size_t size)
{
    if (buf == nullptr || size == 0) return;

    EFI_GUID snp  = EFI_SIMPLE_NETWORK_PROTOCOL_GUID;
    EFI_GUID mnp  = { 0xf36ff770, 0xa7e1, 0x42cf, { 0x9e, 0xd2, 0x56, 0xf0, 0xf2, 0x71, 0xf4, 0x4c } };
    EFI_GUID arp  = { 0xf44c00ee, 0x1f2c, 0x4a00, { 0xaa, 0x09, 0x1c, 0x9f, 0x3e, 0x08, 0x00, 0xa3 } };
    EFI_GUID ip4  = { 0xc51711e7, 0xb4bf, 0x404a, { 0xbf, 0xb8, 0x0a, 0x04, 0x8e, 0xf1, 0xff, 0xe4 } };
    EFI_GUID ip6  = { 0xec835dd3, 0xfe0f, 0x617b, { 0xa6, 0x21, 0xb3, 0x50, 0xc3, 0xe1, 0x33, 0x88 } };
    EFI_GUID tcp6 = { 0xec20eb79, 0x6c1a, 0x4664, { 0x9a, 0x0d, 0xd2, 0xe4, 0xcc, 0x16, 0xd6, 0x64 } };
    EFI_GUID dhcp = { 0x9d9a39d8, 0xbd42, 0x4a73, { 0xa4, 0xd5, 0x8e, 0xe9, 0x4b, 0xe1, 0x13, 0x80 } };

    char vendor[32] = "?";
    const CHAR16 *fv = __uefi_st->FirmwareVendor;
    if (fv)
    {
        size_t i = 0;
        while (fv[i] && i + 1 < sizeof(vendor)) { vendor[i] = fv[i] < 0x80 ? (char)fv[i] : '?'; i++; }
        vendor[i] = 0;
    }

    snprintf(buf, size,
             "firmware %s rev 0x%x | RNG=%d SNP=%d MNP=%d ARP=%d IP4=%d IP6=%d UDP4=%d TCP4=%d TCP6=%d DHCP4=%d | "
             "last ConnectController=0x%x",
             vendor, (unsigned)__uefi_st->FirmwareRevision, (int)__uefi_net_rng_present(),
             (int)count_handles(&snp), (int)count_handles(&mnp), (int)count_handles(&arp),
             (int)count_handles(&ip4), (int)count_handles(&ip6), (int)count_handles(&g_udp4_sb),
             (int)count_handles(&g_tcp4_sb), (int)count_handles(&tcp6), (int)count_handles(&dhcp),
             (unsigned)g_last_connect);
}

static long net_ensure(void)
{
    if (g.ready) return 0;

    UINTN n = 0;
    EFI_HANDLE *h = nullptr;
    EFI_STATUS st = BS->LocateHandleBuffer(ByProtocol, &g_tcp4_sb, nullptr, &n, &h);
    if (st != EFI_SUCCESS || n == 0 || h == nullptr)
    {
        UINTN nics = net_connect_drivers();
        if (nics == 0)
            return -XXC_ENODEV;

        n = 0;
        h = nullptr;
        st = BS->LocateHandleBuffer(ByProtocol, &g_tcp4_sb, nullptr, &n, &h);
        if (st != EFI_SUCCESS || n == 0 || h == nullptr)
            return -XXC_EPROTONOSUPPORT;
    }

    g.nnic = n > NET_MAX_NICS ? NET_MAX_NICS : (int)n;
    for (int i = 0; i < g.nnic; i++)
        g.nics[i] = h[i];
    BS->FreePool(h);

    g.cur = 0;
    bool found = false;
    for (int i = 0; i < g.nnic && !found; i++)
    {
        u8 a[4], m[4];
        if (nic_info(i, a, m) && !is_zero4(a))
        {
            g.cur = i;
            found = true;
        }
    }
    if (!found)
        nic_kick_dhcp(g.cur);

    if (!g.atexit_hooked)
        g.atexit_hooked = (atexit(net_atexit) == 0);

    g.ready = true;
    return 0;
}

long __uefi_net_init(void)
{
    long r = net_ensure();
    if (r) return r;
    g.refs++;
    return 0;
}

void __uefi_net_cleanup(void)
{
    if (g.refs > 0 && --g.refs == 0)
        net_atexit();
}

int __uefi_net_iface_count(void)
{
    return net_ensure() == 0 ? g.nnic : 0;
}

long __uefi_net_iface_select(int index)
{
    long r = net_ensure();
    if (r) return r;
    if (index < 0 || index >= g.nnic) return -XXC_EINVAL;
    g.cur = index;
    return 0;
}

bool __uefi_net_iface_addr(int index, u8 addr[4], u8 mask[4])
{
    if (net_ensure() != 0 || index < 0 || index >= g.nnic)
        return false;
    return nic_info(index, addr, mask) && !is_zero4(addr);
}

long __uefi_net_socket(int domain, int type, int protocol)
{
    if (domain != SOCK_AF_INET)
        return -XXC_EAFNOSUPPORT;

    int t = type & 0xff;
    if (t != SOCK_STREAM_T && t != SOCK_DGRAM_T)
        return -XXC_EPROTONOSUPPORT;
    if (protocol != 0 &&
        !(t == SOCK_STREAM_T && protocol == SOCK_IPPROTO_TCP) &&
        !(t == SOCK_DGRAM_T  && protocol == SOCK_IPPROTO_UDP))
        return -XXC_EPROTONOSUPPORT;

    long r = net_ensure();
    if (r) return r;

    net_sock *s = nullptr;
    return net_new_socket(t, g.cur, &s);
}

long __uefi_net_bind(int fd, const void *addr, unsigned int len)
{
    net_sock *s = net_get(fd);
    if (!s) return -XXC_EBADF;

    u8 ip[4]; u16 port;
    if (!parse_addr(addr, len, ip, &port))
        return -XXC_EINVAL;
    if (s->state != NS_NEW || s->configured || s->lport != 0 || !is_zero4(s->laddr))
        return -XXC_EINVAL;

    if (!is_zero4(ip))
    {
        for (int i = 0; i < g.nnic; i++)
        {
            u8 a[4], m[4];
            if (nic_info(i, a, m) && eq4(a, ip) && i != s->nic)
            {
                net_sock *n = nullptr;
                long nfd = net_new_socket(s->type, i, &n);
                if (nfd < 0) return nfd;
                int ni = (int)nfd - NET_FD_BASE, oi = slot_of(s);

                net_sock *tmp = g.socks[oi];
                g.socks[oi] = g.socks[ni];
                g.socks[ni] = tmp;
                n->opt_reuse = s->opt_reuse; n->opt_nodelay = s->opt_nodelay;
                n->opt_keepalive = s->opt_keepalive; n->opt_broadcast = s->opt_broadcast;
                n->opt_rcvbuf = s->opt_rcvbuf; n->opt_sndbuf = s->opt_sndbuf;
                n->rcv_ms = s->rcv_ms; n->snd_ms = s->snd_ms;
                net_close_sock(s, false);
                s = n;
                break;
            }
        }
    }

    memcpy(s->laddr, ip, 4);
    s->lport = port;

    if (s->type == SOCK_DGRAM_T)
    {
        long r = udp_configure(s);
        if (r)
        {
            memset(s->laddr, 0, 4);
            s->lport = 0;
            return r;
        }
    }
    return 0;
}

long __uefi_net_listen(int fd, int backlog)
{
    net_sock *s = net_get(fd);
    if (!s) return -XXC_EBADF;
    if (s->type != SOCK_STREAM_T) return -XXC_EOPNOTSUPP;
    return tcp_listen(s, backlog);
}

long __uefi_net_accept(int fd, void *addr, unsigned int *len, int flags)
{
    net_sock *s = net_get(fd);
    if (!s) return -XXC_EBADF;
    if (s->type != SOCK_STREAM_T) return -XXC_EOPNOTSUPP;
    return tcp_accept(s, addr, len, flags);
}

long __uefi_net_connect(int fd, const void *addr, unsigned int len)
{
    net_sock *s = net_get(fd);
    if (!s) return -XXC_EBADF;

    u8 ip[4]; u16 port;
    if (!parse_addr(addr, len, ip, &port))
        return -XXC_EINVAL;

    if (s->type == SOCK_STREAM_T)
        return tcp_connect(s, ip, port);

    if (is_zero4(ip))
    {
        s->has_peer = false;
        return 0;
    }
    memcpy(s->raddr, ip, 4);
    s->rport    = port;
    s->has_peer = true;
    return udp_configure(s);
}

long __uefi_net_sendto(int fd, const void *buf, size_t n, int flags, const void *addr, unsigned int len)
{
    net_sock *s = net_get(fd);
    if (!s) return -XXC_EBADF;
    if (buf == nullptr && n) return -XXC_EINVAL;

    if (s->type == SOCK_STREAM_T)
        return tcp_send(s, buf, n, flags);

    u8 ip[4]; u16 port;
    if (addr != nullptr)
    {
        if (!parse_addr(addr, len, ip, &port)) return -XXC_EINVAL;
    }
    else if (s->has_peer)
    {
        memcpy(ip, s->raddr, 4);
        port = s->rport;
    }
    else
        return -XXC_EDESTADDRREQ;

    return udp_sendto(s, buf, n, flags, ip, port);
}

long __uefi_net_recvfrom(int fd, void *buf, size_t n, int flags, void *addr, unsigned int *len)
{
    net_sock *s = net_get(fd);
    if (!s) return -XXC_EBADF;
    if (buf == nullptr && n) return -XXC_EINVAL;

    if (s->type == SOCK_STREAM_T)
    {
        long r = tcp_recv(s, buf, n, flags);
        if (r >= 0 && addr && s->state == NS_CONNECTED)
            put_addr(addr, len, s->raddr, s->rport);
        return r;
    }
    return udp_recvfrom(s, buf, n, flags, addr, len);
}

#define NET_SOL_SOCKET   1
#define NET_SO_TYPE      3
#define NET_SO_ERROR     4
#define NET_SO_SNDBUF    7
#define NET_SO_RCVBUF    8
#define NET_SO_LINGER    13
#define NET_SO_REUSEPORT 15
#define NET_SO_ACCEPTCONN 30
#define NET_SO_RCVTIMEO  20
#define NET_SO_SNDTIMEO  21

typedef struct { long long sec; long long usec; } net_timeval;

static u32 tv_to_ms(const net_timeval *tv)
{
    if (tv->sec < 0 || tv->usec < 0) return 0;
    unsigned long long ms = (unsigned long long)tv->sec * 1000ull + (unsigned long long)tv->usec / 1000ull;
    if (ms == 0 && tv->usec > 0) ms = 1;
    return ms > 0xffffffffull ? 0xffffffffu : (u32)ms;
}

long __uefi_net_setsockopt(int fd, int level, int name, const void *val, unsigned int len)
{
    net_sock *s = net_get(fd);
    if (!s) return -XXC_EBADF;
    if (val == nullptr) return -XXC_EINVAL;

    if (level == NET_SOL_SOCKET)
    {
        if (name == NET_SO_RCVTIMEO || name == NET_SO_SNDTIMEO)
        {
            if (len < sizeof(net_timeval)) return -XXC_EINVAL;
            u32 ms = tv_to_ms((const net_timeval *)val);
            if (name == NET_SO_RCVTIMEO) s->rcv_ms = ms; else s->snd_ms = ms;
            return 0;
        }
        if (len < sizeof(int)) return -XXC_EINVAL;
        int v = *(const int *)val;
        switch (name)
        {
        case SOCK_SO_REUSEADDR: s->opt_reuse = v != 0; return 0;
        case SOCK_SO_KEEPALIVE: s->opt_keepalive = v != 0; return 0;
        case SOCK_SO_BROADCAST:
        {
            bool nv = v != 0;
            if (nv == s->opt_broadcast) return 0;
            s->opt_broadcast = nv;
            if (s->type == SOCK_DGRAM_T && s->configured)
            {
                if (!udp_reset(s)) return -XXC_EAGAIN;
                return udp_configure(s);
            }
            return 0;
        }
        case NET_SO_RCVBUF: s->opt_rcvbuf = v > 0 ? (u32)v : 0; return 0;
        case NET_SO_SNDBUF: s->opt_sndbuf = v > 0 ? (u32)v : 0; return 0;
        case NET_SO_LINGER:
        case NET_SO_REUSEPORT:  return 0;
        default:                return -XXC_ENOPROTOOPT;
        }
    }

    if (level == SOCK_IPPROTO_TCP)
    {
        if (s->type != SOCK_STREAM_T) return -XXC_ENOPROTOOPT;
        if (len < sizeof(int)) return -XXC_EINVAL;
        if (name == SOCK_TCP_NODELAY)
        {
            s->opt_nodelay = *(const int *)val != 0;
            return 0;
        }
    }
    return -XXC_ENOPROTOOPT;
}

long __uefi_net_getsockopt(int fd, int level, int name, void *val, unsigned int *len)
{
    net_sock *s = net_get(fd);
    if (!s) return -XXC_EBADF;
    if (val == nullptr || len == nullptr) return -XXC_EINVAL;

    int iv = 0;
    if (level == NET_SOL_SOCKET)
    {
        if (name == NET_SO_RCVTIMEO || name == NET_SO_SNDTIMEO)
        {
            if (*len < sizeof(net_timeval)) return -XXC_EINVAL;
            u32 ms = name == NET_SO_RCVTIMEO ? s->rcv_ms : s->snd_ms;
            net_timeval tv = { ms / 1000, (long long)(ms % 1000) * 1000 };
            memcpy(val, &tv, sizeof(tv));
            *len = sizeof(tv);
            return 0;
        }
        switch (name)
        {
        case SOCK_SO_REUSEADDR: iv = s->opt_reuse; break;
        case SOCK_SO_KEEPALIVE: iv = s->opt_keepalive; break;
        case SOCK_SO_BROADCAST: iv = s->opt_broadcast; break;
        case NET_SO_TYPE:       iv = s->type; break;
        case NET_SO_ACCEPTCONN: iv = s->state == NS_LISTEN; break;
        case NET_SO_RCVBUF:     iv = (int)(s->opt_rcvbuf ? s->opt_rcvbuf : NET_RX_BUF); break;
        case NET_SO_SNDBUF:     iv = (int)(s->opt_sndbuf ? s->opt_sndbuf : NET_TX_BUF); break;
        case NET_SO_ERROR:      iv = s->so_error; s->so_error = 0; break;
        default:                return -XXC_ENOPROTOOPT;
        }
    }
    else if (level == SOCK_IPPROTO_TCP && name == SOCK_TCP_NODELAY && s->type == SOCK_STREAM_T)
        iv = s->opt_nodelay;
    else
        return -XXC_ENOPROTOOPT;

    if (*len < sizeof(int)) return -XXC_EINVAL;
    *(int *)val = iv;
    *len = sizeof(int);
    return 0;
}

long __uefi_net_getsockname(int fd, void *addr, unsigned int *len)
{
    net_sock *s = net_get(fd);
    if (!s) return -XXC_EBADF;

    u8 ip[4];
    memcpy(ip, s->laddr, 4);
    if (is_zero4(ip) && (s->state == NS_CONNECTED || (s->type == SOCK_DGRAM_T && s->configured)))
    {
        u8 m[4];
        nic_info(s->nic, ip, m);
    }
    put_addr(addr, len, ip, s->lport);
    return 0;
}

long __uefi_net_getpeername(int fd, void *addr, unsigned int *len)
{
    net_sock *s = net_get(fd);
    if (!s) return -XXC_EBADF;

    bool peer = (s->type == SOCK_STREAM_T) ? (s->state == NS_CONNECTED || s->state == NS_CLOSED) : s->has_peer;
    if (!peer || is_zero4(s->raddr))
        return -XXC_ENOTCONN;
    put_addr(addr, len, s->raddr, s->rport);
    return 0;
}

long __uefi_net_shutdown(int fd, int how)
{
    net_sock *s = net_get(fd);
    if (!s) return -XXC_EBADF;
    if (how < SOCK_SHUT_RD || how > SOCK_SHUT_RDWR) return -XXC_EINVAL;

    if (s->type == SOCK_DGRAM_T)
    {
        if (how != SOCK_SHUT_WR) s->shut_rd = true;
        if (how != SOCK_SHUT_RD) s->shut_wr = true;
        return 0;
    }

    if (s->state == NS_LISTEN)
    {
        s->interrupted = true;
        return 0;
    }
    if (s->state != NS_CONNECTED)
        return -XXC_ENOTCONN;

    if (how == SOCK_SHUT_RD)
    {
        s->shut_rd = true;
        return 0;
    }

    s->shut_wr = true;
    if (how == SOCK_SHUT_RDWR) s->shut_rd = true;

    if (s->rx_pending)
    {
        if (cancel_wait(s, &s->rxtok, &s->rx_done)) s->rx_pending = false;
    }
    if (s->tx_pending)
    {
        net_wait(s, &s->tx_done, deadline_after(NET_CLOSE_WAIT_MS), false);
        tcp_reap_tx(s);
    }
    if (!s->fin_sent && !s->tx_pending && !s->rx_pending)
    {
        s->cls.AbortOnClose = 0;
        s->cls.CompletionToken.Event  = s->ev_ctl;
        s->cls.CompletionToken.Status = EFI_NOT_READY;
        s->ctl_done = 0;
        if (s->tcp->Close(s->tcp, &s->cls) == EFI_SUCCESS)
        {
            s->ctl_pending = true;
            int w = net_wait(s, &s->ctl_done, deadline_after(NET_CLOSE_WAIT_MS), false);
            if (w && !cancel_wait(s, &s->cls, &s->ctl_done))
            {
                s->state = NS_DEAD;
                return 0;
            }
            s->ctl_pending = false;
        }
        s->fin_sent = true;
        s->state = NS_CLOSED;
    }
    return 0;
}

long __uefi_net_close(int fd)
{
    net_sock *s = net_get(fd);
    if (!s) return -XXC_EBADF;
    net_close_sock(s, false);
    return 0;
}
