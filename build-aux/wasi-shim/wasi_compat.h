#ifndef WASI_COMPAT_H
#define WASI_COMPAT_H

/*
 * WASI Preview 1 compatibility declarations for LuaTeX / LuaHBTeX.
 *
 * This is the single-header amalgamation of the former:
 *   wasi_temp.h, wasi_process.h, wasi_network.h, netdb.h, net/if.h
 *
 * Define WASI_SHIM_NO_SYSTEM_NETDB or WASI_SHIM_NO_SYSTEM_NET_IF only when
 * the target sysroot does not provide the corresponding header.
 *
 * The fallback netdb ABI constants/structures are minimal compatibility
 * definitions. Verify them against the target libc before using them in
 * code that exchanges these structures with another ABI.
 */

#include <errno.h>
#include <stdio.h>
/*#include <stdlib.h>*/
#include <time.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/stat.h>
#include <unistd.h>

#if !defined(WASI_SHIM_NO_SYSTEM_NETDB)
#  if defined(__has_include)
#    if __has_include(<netdb.h>)
#      include <netdb.h>
#    else
#      define WASI_SHIM_NO_SYSTEM_NETDB 1
#    endif
#  else
#    include <netdb.h>
#  endif
#endif

#if !defined(WASI_SHIM_NO_SYSTEM_NET_IF)
#  if defined(__has_include)
#    if __has_include(<net/if.h>)
#      include <net/if.h>
#    else
#      define WASI_SHIM_NO_SYSTEM_NET_IF 1
#    endif
#  else
#    include <net/if.h>
#  endif
#endif

#ifdef __cplusplus
extern "C" {
#endif

#ifndef L_tmpnam
#define L_tmpnam 20
#endif

/* Temporary-file support. */
int mkstemp(char *template_name);
FILE *tmpfile(void);
char *tmpnam(char s[L_tmpnam]);

/* Stub process status macros missing from WASI sys/wait.h */
#ifndef WIFEXITED
#define WIFEXITED(status) (((status) & 0x7f) == 0)
#endif

#ifndef WEXITSTATUS
#define WEXITSTATUS(status) (((status) & 0xff00) >> 8)
#endif


  
/* Process APIs unavailable in the WASI Preview 1 process model. */
pid_t fork(void);
pid_t vfork(void);
pid_t wait(int *wstatus);
pid_t waitpid(pid_t pid, int *wstatus, int options);
int execve(const char *pathname, char *const argv[], char *const envp[]);
int execvp(const char *file, char *const argv[]);
int execv(const char *path, char *const argv[]);
FILE *popen(const char *command, const char *mode);
int pclose(FILE *stream);


/* system() is declared by <stdlib.h>; this documents the shim behaviour. */

  
struct timeb {
    time_t time;
    unsigned short millitm;
    short timezone;
    short dstflag;
};
int ftime(struct timeb *tp);

  




/* Socket API prototypes come from <sys/socket.h>. Implementations in the
 * source file deliberately return ENOSYS for this WASI Preview 1 shim. */

/*
 * Fallback declarations for targets whose sysroot has no <netdb.h>.
 * These are intentionally selected explicitly/automatically only when the
 * system header is unavailable.
 */
#if defined(WASI_SHIM_NO_SYSTEM_NETDB)

#  ifndef EAI_BADFLAGS
#    define EAI_BADFLAGS   -1
#  endif
#  ifndef EAI_NONAME
#    define EAI_NONAME     -2
#  endif
#  ifndef EAI_AGAIN
#    define EAI_AGAIN      -3
#  endif
#  ifndef EAI_FAIL
#    define EAI_FAIL       -4
#  endif
#  ifndef EAI_FAMILY
#    define EAI_FAMILY     -6
#  endif
#  ifndef EAI_SOCKTYPE
#    define EAI_SOCKTYPE   -7
#  endif
#  ifndef EAI_SERVICE
#    define EAI_SERVICE    -8
#  endif
#  ifndef EAI_MEMORY
#    define EAI_MEMORY     -10
#  endif
#  ifndef EAI_SYSTEM
#    define EAI_SYSTEM     -11
#  endif
#  ifndef EAI_OVERFLOW
#    define EAI_OVERFLOW   -12
#  endif

#  ifndef AI_PASSIVE
#    define AI_PASSIVE      0x0001
#  endif
#  ifndef AI_CANONNAME
#    define AI_CANONNAME    0x0002
#  endif
#  ifndef AI_NUMERICHOST
#    define AI_NUMERICHOST  0x0004
#  endif
#  ifndef AI_NUMERICSERV
#    define AI_NUMERICSERV  0x0400
#  endif
#  ifndef AI_V4MAPPED
#    define AI_V4MAPPED     0x0008
#  endif
#  ifndef AI_ALL
#    define AI_ALL          0x0010
#  endif
#  ifndef AI_ADDRCONFIG
#    define AI_ADDRCONFIG   0x0020
#  endif

#  ifndef NI_NUMERICHOST
#    define NI_NUMERICHOST  0x0001
#  endif
#  ifndef NI_NUMERICSERV
#    define NI_NUMERICSERV  0x0002
#  endif
#  ifndef NI_NOFQDN
#    define NI_NOFQDN       0x0004
#  endif
#  ifndef NI_NAMEREQD
#    define NI_NAMEREQD     0x0008
#  endif
#  ifndef NI_DGRAM
#    define NI_DGRAM        0x0010
#  endif
#  ifndef NI_MAXHOST
#    define NI_MAXHOST      1025
#  endif
#  ifndef NI_MAXSERV
#    define NI_MAXSERV      32
#  endif

#  ifndef HOST_NOT_FOUND
#    define HOST_NOT_FOUND  1
#  endif
#  ifndef TRY_AGAIN
#    define TRY_AGAIN       2
#  endif
#  ifndef NO_RECOVERY
#    define NO_RECOVERY     3
#  endif
#  ifndef NO_DATA
#    define NO_DATA         4
#  endif
#  ifndef NO_ADDRESS
#    define NO_ADDRESS      NO_DATA
#  endif

// Common socket option levels & flags often missing in WASI Preview 1
#ifndef SOL_SOCKET
#define SOL_SOCKET   1
#endif
#ifndef SO_REUSEADDR
#define SO_REUSEADDR 2
#endif
#ifndef SO_ERROR
#define SO_ERROR     4
#endif
#ifndef SO_BROADCAST
#define SO_BROADCAST 6
#endif
#ifndef SO_SNDBUF
#define SO_SNDBUF    7
#endif
#ifndef SO_RCVBUF
#define SO_RCVBUF    8
#endif
#ifndef SO_KEEPALIVE
#define SO_KEEPALIVE 9
#endif
#ifndef SO_LINGER
#define SO_LINGER    13
#endif
#ifndef SO_REUSEPORT
#define SO_REUSEPORT 15
#endif
#ifndef SO_RCVTIMEO
#define SO_RCVTIMEO  20
#endif
#ifndef SO_SNDTIMEO
#define SO_SNDTIMEO  21
#endif

#ifndef SO_DEBUG
#define SO_DEBUG      1
#endif
#ifndef SO_TYPE
#define SO_TYPE       3
#endif
#ifndef SO_DONTROUTE
#define SO_DONTROUTE  5
#endif
#ifndef SO_OOBINLINE
#define SO_OOBINLINE  10
#endif
#ifndef SO_NO_CHECK
#define SO_NO_CHECK   11
#endif
#ifndef SO_PRIORITY
#define SO_PRIORITY   12
#endif
#ifndef SO_BSDCOMPAT
#define SO_BSDCOMPAT  14
#endif
#ifndef SO_PASSCRED
#define SO_PASSCRED   16
#endif
#ifndef SO_PEERCRED
#define SO_PEERCRED   17
#endif
#ifndef SO_RCVLOWAT
#define SO_RCVLOWAT   18
#endif
#ifndef SO_SNDLOWAT
#define SO_SNDLOWAT   19
#endif
#ifndef SO_ACCEPTCONN
#define SO_ACCEPTCONN 30
#endif
#ifndef SO_PROTOCOL
#define SO_PROTOCOL   38
#endif
#ifndef SO_DOMAIN
#define SO_DOMAIN     39
#endif

  
extern int h_errno;

struct addrinfo {
    int              ai_flags;
    int              ai_family;
    int              ai_socktype;
    int              ai_protocol;
    socklen_t        ai_addrlen;
    struct sockaddr *ai_addr;
    char            *ai_canonname;
    struct addrinfo *ai_next;
};

struct hostent {
    char  *h_name;
    char **h_aliases;
    int    h_addrtype;
    int    h_length;
    char **h_addr_list;
};

#  ifndef h_addr
#    define h_addr h_addr_list[0]
#  endif

int getaddrinfo(const char *node, const char *service,
                const struct addrinfo *hints, struct addrinfo **res);
void freeaddrinfo(struct addrinfo *res);
const char *gai_strerror(int errcode);
int getnameinfo(const struct sockaddr *addr, socklen_t addrlen,
                char *host, socklen_t hostlen,
                char *serv, socklen_t servlen, int flags);
struct hostent *gethostbyname(const char *name);
struct hostent *gethostbyaddr(const void *addr, socklen_t len, int type);
const char *hstrerror(int err);

int getpeername(int sockfd, struct sockaddr *addr, socklen_t *addrlen);
int getsockname(int sockfd, struct sockaddr *addr, socklen_t *addrlen);
int setsockopt(int sockfd, int level, int optname,
               const void *optval, socklen_t optlen);
int getsockopt(int sockfd, int level, int optname,
               void *optval, socklen_t *optlen);


int socket(int domain, int type, int protocol);
int bind(int sockfd, const struct sockaddr *addr, socklen_t addrlen);
int listen(int sockfd, int backlog);
int connect(int sockfd, const struct sockaddr *addr, socklen_t addrlen);
ssize_t sendto(int sockfd, const void *buf, size_t len, int flags,
               const struct sockaddr *dest_addr, socklen_t addrlen);
ssize_t recvfrom(int sockfd, void *buf, size_t len, int flags,
                 struct sockaddr *src_addr, socklen_t *addrlen);

  
#endif /* WASI_SHIM_NO_SYSTEM_NETDB */

/* Fallback declarations for targets without <net/if.h>. */
#if defined(WASI_SHIM_NO_SYSTEM_NET_IF)
#  ifndef IF_NAMESIZE
#    define IF_NAMESIZE 16
#  endif
#  ifndef IFNAMSIZ
#    define IFNAMSIZ IF_NAMESIZE
#  endif
struct if_nameindex {
    unsigned int if_index;
    char *if_name;
};
unsigned int if_nametoindex(const char *ifname);
char *if_indextoname(unsigned int ifindex, char *ifname);
struct if_nameindex *if_nameindex(void);
void if_freenameindex(struct if_nameindex *ptr);
#endif /* WASI_SHIM_NO_SYSTEM_NET_IF */

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* WASI_COMPAT_H */
