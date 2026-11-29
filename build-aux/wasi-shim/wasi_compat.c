#define _GNU_SOURCE 1

#include "wasi_compat.h"

#include <fcntl.h>
#include <string.h>

/* glibc uses transparent-union socket-address parameter types when GNU
 * extensions are enabled. Match the system declarations exactly there;
 * other libc implementations use the ordinary sockaddr pointer types. */
#if defined(__GLIBC__) && defined(__USE_GNU)
#  define WASI_SHIM_SOCKADDR_ARG __SOCKADDR_ARG
#  define WASI_SHIM_CONST_SOCKADDR_ARG __CONST_SOCKADDR_ARG
#else
#  define WASI_SHIM_SOCKADDR_ARG struct sockaddr *
#  define WASI_SHIM_CONST_SOCKADDR_ARG const struct sockaddr *
#endif

/* ---------- Temporary files ---------- */

__attribute__((weak))
int mkstemp(char *tmpl)
{
    static const char alphabet[] =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";
    size_t len;
    char *suffix;

    len = strlen(tmpl);
    if (len < 6 || memcmp(tmpl + len - 6, "XXXXXX", 6) != 0) {
        errno = EINVAL;
        return -1;
    }

    suffix = tmpl + len - 6;

    for (int attempt = 0; attempt < 100; ++attempt) {
        unsigned char random_bytes[16];
        unsigned int produced = 0;

        while (produced < 6) {
            if (getentropy(random_bytes, sizeof random_bytes) != 0)
                goto failure;

            for (size_t i = 0; i < sizeof random_bytes && produced < 6; ++i) {
                /* 248 is the largest multiple of 62 below 256. */
                if (random_bytes[i] >= 248)
                    continue;
                suffix[produced++] =
                    alphabet[random_bytes[i] % (sizeof alphabet - 1)];
            }
        }

        {
            int fd = open(tmpl, O_RDWR | O_CREAT | O_EXCL, 0600);
            if (fd >= 0)
                return fd;
            if (errno != EEXIST)
                goto failure;
        }
    }

    errno = EEXIST;

failure:
    memcpy(suffix, "XXXXXX", 6);
    return -1;
}

FILE *tmpfile(void)
{
    char tmpl[] = "/tmp/luatex_XXXXXX";
    int fd = mkstemp(tmpl);

    if (fd < 0)
        return NULL;

    if (unlink(tmpl) != 0) {
        int saved_errno = errno;
        (void)close(fd);
        errno = saved_errno;
        return NULL;
    }

    FILE *fp = fdopen(fd, "w+b");
    if (fp == NULL) {
        int saved_errno = errno;
        (void)close(fd);
        errno = saved_errno;
        return NULL;
    }
    return fp;
}

/* tmpnam() cannot safely reserve a name for a later open(). */
/* char *tmpnam(char s[L_tmpnam]) */
/* { */
/*     (void)s; */
/*     errno = ENOSYS; */
/*     return NULL; */
/* } */

char *tmpnam(char s[L_tmpnam]) {
    static char internal_buf[L_tmpnam];
    char *buf = s ? s : internal_buf;
    char tmpl[] = "/tmp/luatex_XXXXXX";
    int fd = mkstemp(tmpl);
    if (fd < 0) {
        return NULL;
    }
    close(fd);
    /* do not unlink, otherwise the atomicity is lost */
    /* unlink(tmpl); */
    strncpy(buf, tmpl, L_tmpnam - 1);
    buf[L_tmpnam - 1] = '\0';
    return buf;
}



/* ---------- Process APIs unavailable in this WASI profile ---------- */

pid_t fork(void)
{
    errno = ENOSYS;
    return (pid_t)-1;
}

pid_t vfork(void)
{
    errno = ENOSYS;
    return (pid_t)-1;
}

pid_t wait(int *wstatus)
{
    (void)wstatus;
    errno = ECHILD;
    return (pid_t)-1;
}

pid_t waitpid(pid_t pid, int *wstatus, int options)
{
    (void)pid;
    (void)wstatus;
    (void)options;
    errno = ECHILD;
    return (pid_t)-1;
}

int execve(const char *pathname, char *const argv[], char *const envp[])
{
    (void)pathname;
    (void)argv;
    (void)envp;
    errno = ENOSYS;
    return -1;
}

int execvp(const char *file, char *const argv[])
{
    (void)file;
    (void)argv;
    errno = ENOSYS;
    return -1;
}

int execv(const char *path, char *const argv[])
{
    (void)path;
    (void)argv;
    errno = ENOSYS;
    return -1;
}

FILE *popen(const char *command, const char *mode) {
    (void)command;
    (void)mode;
    errno = ENOSYS;
    return NULL;
}

int pclose(FILE *stream) {
    (void)stream;
    errno = ENOSYS;
    return -1;
}



int system(const char *command)
{
    if (command == NULL)
        return 0; /* No command processor is available. */
    errno = ENOSYS;
    return -1;
}


int ftime(struct timeb *tp) {
    if (!tp) {
        return 0;
    }
    struct timespec ts;
    if (clock_gettime(CLOCK_REALTIME, &ts) != 0) {
        return -1;
    }
    tp->time = ts.tv_sec;
    tp->millitm = (unsigned short)(ts.tv_nsec / 1000000);
    tp->timezone = 0;
    tp->dstflag = 0;
    return 0;
}



/* ---------- Networking / name-service stubs ---------- */

#if defined(WASI_SHIM_NO_SYSTEM_NETDB)
int h_errno = 0;
#endif

int getaddrinfo(const char *node, const char *service,
                const struct addrinfo *hints, struct addrinfo **res)
{
    (void)node;
    (void)service;
    (void)hints;
    if (res != NULL)
        *res = NULL;
    return EAI_FAIL;
}

void freeaddrinfo(struct addrinfo *res)
{
    (void)res;
}

const char *gai_strerror(int errcode)
{
    switch (errcode) {
    case EAI_NONAME: return "Name or service not known";
    case EAI_AGAIN:  return "Temporary name resolution failure";
    case EAI_FAIL:   return "Non-recoverable name resolution failure";
    case EAI_FAMILY: return "Address family not supported";
    case EAI_MEMORY: return "Memory allocation failure";
    case EAI_SYSTEM: return "System error";
    default:         return "Unknown address resolution error";
    }
}

int getnameinfo(const struct sockaddr *addr, socklen_t addrlen,
                char *host, socklen_t hostlen,
                char *serv, socklen_t servlen, int flags)
{
    (void)addr;
    (void)addrlen;
    (void)host;
    (void)hostlen;
    (void)serv;
    (void)servlen;
    (void)flags;
    return EAI_FAIL;
}

struct hostent *gethostbyname(const char *name)
{
    (void)name;
    h_errno = HOST_NOT_FOUND;
    return NULL;
}

struct hostent *gethostbyaddr(const void *addr, socklen_t len, int type)
{
    (void)addr;
    (void)len;
    (void)type;
    h_errno = HOST_NOT_FOUND;
    return NULL;
}

const char *hstrerror(int err)
{
    (void)err;
    return "Host name lookup failure (WASI stub)";
}

int getpeername(int sockfd, WASI_SHIM_SOCKADDR_ARG addr, socklen_t *addrlen)
{
    (void)sockfd; (void)addr; (void)addrlen;
    errno = ENOSYS;
    return -1;
}

int getsockname(int sockfd, WASI_SHIM_SOCKADDR_ARG addr, socklen_t *addrlen)
{
    (void)sockfd; (void)addr; (void)addrlen;
    errno = ENOSYS;
    return -1;
}

int setsockopt(int sockfd, int level, int optname,
               const void *optval, socklen_t optlen)
{
    (void)sockfd; (void)level; (void)optname; (void)optval; (void)optlen;
    errno = ENOSYS;
    return -1;
}

int getsockopt(int sockfd, int level, int optname,
               void *optval, socklen_t *optlen)
{
    (void)sockfd; (void)level; (void)optname; (void)optval; (void)optlen;
    errno = ENOSYS;
    return -1;
}

int socket(int domain, int type, int protocol)
{
    (void)domain; (void)type; (void)protocol;
    errno = ENOSYS;
    return -1;
}

int bind(int sockfd, WASI_SHIM_CONST_SOCKADDR_ARG addr, socklen_t addrlen)
{
    (void)sockfd; (void)addr; (void)addrlen;
    errno = ENOSYS;
    return -1;
}

int listen(int sockfd, int backlog)
{
    (void)sockfd; (void)backlog;
    errno = ENOSYS;
    return -1;
}

int connect(int sockfd, WASI_SHIM_CONST_SOCKADDR_ARG addr, socklen_t addrlen)
{
    (void)sockfd; (void)addr; (void)addrlen;
    errno = ENOSYS;
    return -1;
}

ssize_t sendto(int sockfd, const void *buf, size_t len, int flags,
               WASI_SHIM_CONST_SOCKADDR_ARG dest_addr, socklen_t addrlen)
{
    (void)sockfd; (void)buf; (void)len; (void)flags;
    (void)dest_addr; (void)addrlen;
    errno = ENOSYS;
    return -1;
}

ssize_t recvfrom(int sockfd, void *buf, size_t len, int flags,
                 WASI_SHIM_SOCKADDR_ARG src_addr, socklen_t *addrlen)
{
    (void)sockfd; (void)buf; (void)len; (void)flags;
    (void)src_addr; (void)addrlen;
    errno = ENOSYS;
    return -1;
}

#undef WASI_SHIM_SOCKADDR_ARG
#undef WASI_SHIM_CONST_SOCKADDR_ARG

/* ---------- Network interface-name stubs ---------- */

#if defined(WASI_SHIM_NO_SYSTEM_NET_IF)
unsigned int if_nametoindex(const char *ifname)
{
    (void)ifname;
    errno = ENXIO;
    return 0;
}

char *if_indextoname(unsigned int ifindex, char *ifname)
{
    (void)ifindex; (void)ifname;
    errno = ENXIO;
    return NULL;
}

struct if_nameindex *if_nameindex(void)
{
    errno = ENOSYS;
    return NULL;
}

void if_freenameindex(struct if_nameindex *ptr)
{
    (void)ptr;
}
#endif

/* ---------- optional stat/lstat/fstat/fstatat wrappers ---------- */

/*
 * Define WASI_SHIM_ENABLE_STAT_WRAPPERS when compiling this file and pass
 *   -Wl,--wrap=stat -Wl,--wrap=lstat
 *   -Wl,--wrap=fstat -Wl,--wrap=fstatat at link time.
 *
 * They approximate missing Unix permission bits using WASI access checks.
 * This is not a reconstruction of Unix ownership/group/other permissions.
 * Keeping the section conditional lets the rest of the shim link without
 * linker --wrap options.
 */
#ifdef WASI_SHIM_ENABLE_STAT_WRAPPERS
int __real_stat(const char *restrict path, struct stat *restrict buf);
int __real_lstat(const char *restrict path, struct stat *restrict buf);
int __real_fstat(int fd, struct stat *buf);
int __real_fstatat(int fd, const char *restrict path,
                   struct stat *restrict buf, int flag);

static void populate_wasi_perms_by_path(int dirfd, const char *path,
                                        struct stat *buf, int flag)
{
    mode_t missing = (mode_t)(0777 & ~buf->st_mode);
    int at_flags = (flag & AT_SYMLINK_NOFOLLOW)
                 ? AT_SYMLINK_NOFOLLOW : 0;

    if ((missing & 0444) != 0 &&
        faccessat(dirfd, path, R_OK, at_flags) == 0)
        buf->st_mode |= missing & 0444;

    if ((missing & 0222) != 0 &&
        faccessat(dirfd, path, W_OK, at_flags) == 0)
        buf->st_mode |= missing & 0222;

    if (S_ISDIR(buf->st_mode)) {
        buf->st_mode |= missing & 0111;
    } else if ((missing & 0111) != 0 &&
               faccessat(dirfd, path, X_OK, at_flags) == 0) {
        buf->st_mode |= missing & 0111;
    }
}

int __wrap_stat(const char *restrict path, struct stat *restrict buf)
{
    int rc = __real_stat(path, buf);
    if (rc == 0) {
        int saved_errno = errno;
        populate_wasi_perms_by_path(AT_FDCWD, path, buf, 0);
        errno = saved_errno;
    }
    return rc;
}

int __wrap_lstat(const char *restrict path, struct stat *restrict buf)
{
    int rc = __real_lstat(path, buf);
    if (rc == 0) {
        int saved_errno = errno;
        populate_wasi_perms_by_path(AT_FDCWD, path, buf, AT_SYMLINK_NOFOLLOW);
        errno = saved_errno;
    }
    return rc;
}

int __wrap_fstatat(int fd, const char *restrict path,
                   struct stat *restrict buf, int flag)
{
    int rc = __real_fstatat(fd, path, buf, flag);
    if (rc == 0) {
        int saved_errno = errno;
        populate_wasi_perms_by_path(fd, path, buf, flag);
        errno = saved_errno;
    }
    return rc;
}

int __wrap_fstat(int fd, struct stat *buf)
{
    int rc = __real_fstat(fd, buf);
    if (rc == 0) {
        int saved_errno = errno;
        mode_t missing = (mode_t)(0777 & ~buf->st_mode);
        int flags = fcntl(fd, F_GETFL);

        if (flags != -1) {
            int acc = flags & O_ACCMODE;
            if (acc == O_RDONLY || acc == O_RDWR)
                buf->st_mode |= missing & 0444;
            if (acc == O_WRONLY || acc == O_RDWR)
                buf->st_mode |= missing & 0222;
        }
        if (S_ISDIR(buf->st_mode))
            buf->st_mode |= missing & 0111;
        errno = saved_errno;
    }
    return rc;
}
#endif /* WASI_SHIM_ENABLE_STAT_WRAPPERS */
