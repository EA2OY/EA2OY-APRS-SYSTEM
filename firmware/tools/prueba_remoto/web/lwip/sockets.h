// Los nombres de lwIP, sobre los sockets de Windows.
#pragma once
#include "WiFi.h"
#include <errno.h>
typedef int socklen_t;
inline int conErr(int r) { if (r < 0) errno = WSAGetLastError() == WSAEWOULDBLOCK ? EWOULDBLOCK : ECONNRESET; return r; }
inline int lwip_socket(int a, int t, int p) { return (int)socket(a, t, p); }
inline int lwip_bind(int f, const sockaddr *a, int n) { return bind(f, a, n); }
inline int lwip_listen(int f, int n) { return listen(f, n); }
inline int lwip_accept(int f, sockaddr *a, socklen_t *n) { return (int)accept(f, a, n); }
inline int lwip_recv(int f, void *b, size_t n, int) { return conErr(recv(f, (char *)b, (int)n, 0)); }
inline int lwip_send(int f, const void *b, size_t n, int) { return conErr(send(f, (const char *)b, (int)n, 0)); }
inline int lwip_close(int f) { return closesocket(f); }
inline int lwip_ioctl(int f, long c, int *v) { u_long x = (u_long)*v; return ioctlsocket(f, c, &x); }
inline int lwip_getsockname(int f, sockaddr *a, socklen_t *n) { return getsockname(f, a, n); }
inline int lwip_setsockopt(int f, int l, int o, const void *v, int n) { return o == SO_REUSEADDR && l == SOL_SOCKET ? 0 : setsockopt(f, l, o, (const char *)v, n); }
inline int lwip_recvfrom(int f, void *b, size_t n, int, sockaddr *a, socklen_t *l) { return conErr(recvfrom(f, (char *)b, (int)n, 0, a, l)); }
inline int lwip_sendto(int f, const void *b, size_t n, int, const sockaddr *a, int l) { return conErr(sendto(f, (const char *)b, (int)n, 0, a, l)); }
inline int lwip_select(int n, fd_set *r, fd_set *w, fd_set *e, timeval *t) { return select(n, r, w, e, t); }
