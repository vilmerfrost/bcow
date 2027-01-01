// Blood supplies the open descriptors and validates each single-component name.
#ifdef __APPLE__
#define _DARWIN_C_SOURCE
#elif defined(__linux__)
#define _GNU_SOURCE
#endif

#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/stat.h>
#include <sys/types.h>

// Change one entry's permission bits without following a link.
int bcow_chmod_at(int parent, const char *name, unsigned int mode) {
    return fchmodat(parent, name, (mode_t)mode, AT_SYMLINK_NOFOLLOW);
}

// Signal 0 only asks whether the process exists. EPERM means that it does.
int bcow_pid_alive(int pid) {
    if (pid <= 0) return 0;
    return kill((pid_t)pid, 0) == 0 || errno != ESRCH;
}

#ifdef __APPLE__
#include <stdio.h>
#include <sys/clonefile.h>

int bcow_clone_dir_at(int src, int parent, const char *name) {
    int rc = clonefileat(src, ".", parent, name, CLONE_NOFOLLOW);
    if (rc < 0 && errno == EOPNOTSUPP) errno = ENOTSUP;
    return rc;
}

int bcow_fclonefileat(int src, int parent, const char *name) {
    int rc = fclonefileat(src, parent, name, CLONE_NOFOLLOW);
    if (rc < 0 && errno == EOPNOTSUPP) errno = ENOTSUP;
    return rc;
}

int bcow_publish(int parent, const char *temp, const char *name) {
    int rc = renameatx_np(parent, temp, parent, name, RENAME_EXCL);
    if (rc < 0 && errno == EOPNOTSUPP) errno = ENOTSUP;
    return rc;
}
#elif defined(__linux__)
#include <linux/fs.h>
#include <sys/ioctl.h>
#include <sys/syscall.h>
#include <unistd.h>

int bcow_ficlone(int src, int dst) {
    return ioctl(dst, FICLONE, src);
}

int bcow_publish(int parent, const char *temp, const char *name) {
    return (int)syscall(SYS_renameat2, parent, temp, parent, name, RENAME_NOREPLACE);
}
#else
#error "bcow requires macOS or Linux"
#endif
