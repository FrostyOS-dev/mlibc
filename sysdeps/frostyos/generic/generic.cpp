#include <bits/ensure.h>
#include <mlibc/debug.hpp>
#include <mlibc/all-sysdeps.hpp>
#include <frostyos/syscall.h>
#include <asm/ioctls.h>
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>

#define STUB()                                                                                     \
    ({                                                                                             \
        __ensure(!"STUB function was called");                                                     \
        __builtin_unreachable();                                                                   \
    })

#define AT_EMPTY_PATH 0x1000

namespace mlibc {

    struct UIDs {
        uid_t ruid;
        uid_t euid;
        uid_t suid;
    };

    struct GIDs {
        gid_t rgid;
        gid_t egid;
        gid_t sgid;
    };

    struct UGIDs {
        uid_t owner;
        gid_t group;
    };

    [[noreturn]] void Sysdeps<Exit>::operator()(int status) {
        syscall(SYSCALL_EXIT, status);
        __builtin_unreachable();
    }

    #define FUTEX_WAIT 0
    #define FUTEX_WAKE 1

    int Sysdeps<FutexWait>::operator()(int *pointer, int expected, const struct timespec *time) {
        int rc = syscall(SYSCALL_FUTEX, FUTEX_WAIT, (uint64_t)pointer, expected, (uint64_t)time);
        if (rc < 0)
            return -rc;
        return 0;
    }

	int Sysdeps<FutexWake>::operator()(int *pointer, bool all) {
        int rc = syscall(SYSCALL_FUTEX, FUTEX_WAKE, (uint64_t)pointer, all ? INT32_MAX : 1);
        if (rc < 0)
            return -rc;
        return 0;
    }

    int Sysdeps<Open>::operator()(const char* pathname, int flags, mode_t mode, int* fd) {
		return sysdep<Openat>(AT_FDCWD, pathname, flags, mode, fd);
	}

    int Sysdeps<Openat>::operator()(int dirfd, const char* path, int flags, mode_t mode, int* fd) {
        int rc = syscall(SYSCALL_OPENAT, dirfd, (uint64_t)path, strlen(path), flags, mode);
        if (rc < 0)
            return -rc;
        *fd = rc;
        return 0;
    }

    int Sysdeps<Read>::operator()(int fd, void *buff, size_t count, ssize_t *bytes_read) {
        long rc = syscall(SYSCALL_READ, fd, (uint64_t)buff, count);
        if (rc < 0)
            return -rc;
		*bytes_read = rc;
		return 0;
	}

	int Sysdeps<Write>::operator()(int fd, const void *buff, size_t count, ssize_t *bytes_written) {
		long rc = syscall(SYSCALL_WRITE, fd, (uint64_t)buff, count);
        if (rc < 0)
            return -rc;
		*bytes_written = rc;
		return 0;
	}

    int Sysdeps<Pread>::operator()(int fd, void* buf, size_t n, off_t off, ssize_t* bytes_read) {
        long rc = syscall(SYSCALL_PREAD, fd, (uint64_t)buf, n, off);
        if (rc < 0)
            return -rc;
		*bytes_read = rc;
		return 0;
    }

    int Sysdeps<Pwrite>::operator()(int fd, const void* buf, size_t n, off_t off, ssize_t* bytes_written) {
        long rc = syscall(SYSCALL_PWRITE, fd, (uint64_t)buf, n, off);
        if (rc < 0)
            return -rc;
		*bytes_written = rc;
		return 0;
    }

	int Sysdeps<Seek>::operator()(int fd, off_t offset, int whence, off_t *new_offset) {
		off_t ret = syscall(SYSCALL_SEEK, fd, offset, whence);
        if (ret < 0)
            return -ret;
        *new_offset = ret;
        return 0;
	}

	int Sysdeps<Close>::operator()(int fd) {
		return -(int)syscall(SYSCALL_CLOSE, fd);
	}

    int Sysdeps<ClockGet>::operator()(int clock, time_t *secs, long *nanos) {
        timespec t;
        int rc = syscall(SYSCALL_CLOCKGET, clock, (uint64_t)&t);
        if (rc < 0)
            return -rc;
        *secs = t.tv_sec;
        *nanos = t.tv_nsec;
        return 0;
    }

    void Sysdeps<LibcLog>::operator()(const char* message) {
		syscall(SYSCALL_DBGPRINTLN, (uint64_t)message, strlen(message));
	}

	[[noreturn]] void Sysdeps<LibcPanic>::operator()() {
		sysdep<LibcLog>("mlibc: panic");
		sysdep<Exit>(1);
	}

    int Sysdeps<AnonAllocate>::operator()(size_t size, void **pointer) {
		size += 4096 - (size % 4096);
		return sysdep<VmMap>(NULL, size, PROT_READ | PROT_WRITE, MAP_ANON | MAP_PRIVATE, 0, 0, pointer);
	}

	int Sysdeps<AnonFree>::operator()(void *pointer, size_t size) {
		size += 4096 - (size % 4096);
		return sysdep<VmUnmap>(pointer, size);
	}

    struct [[gnu::packed]] sys_mmapExtraArgs {
        int fd;
        off_t offset;
    };

    int Sysdeps<VmMap>::operator()(void *hint, size_t size, int prot, int flags, int fd, off_t offset, void **window) {
        sys_mmapExtraArgs args = {fd, offset};
		long rc = syscall(SYSCALL_MMAP, (uint64_t)hint, size, prot, flags, (uint64_t)&args);
        if (rc < 0)
            return -rc;
		*window = (void *)rc;
		return 0;
	}

	int Sysdeps<VmUnmap>::operator()(void *pointer, size_t size) {
		int rc = syscall(SYSCALL_MUNMAP, (uintptr_t)pointer, size);
        if (rc < 0)
            return -rc;
        return 0;
	}

    int Sysdeps<VmProtect>::operator()(void *pointer, size_t size, int prot) {
		int rc = syscall(SYSCALL_MPROTECT, (uint64_t)pointer, size, prot);
        if (rc < 0)
            return -rc;
        return 0;
	}

    int Sysdeps<TcbSet>::operator()(void *pointer) {
        int rc = syscall(SYSCALL_SETTCB, (uintptr_t)pointer);
        if (rc < 0)
            return -rc;
        return 0;
    }

    int Sysdeps<Isatty>::operator()(int fd) {
        int rc = syscall(SYSCALL_ISATTY, fd);
        if (rc < 0)
            return -rc;
        return 0;
    }

    pid_t Sysdeps<GetPid>::operator()() {
        return (long)syscall(SYSCALL_GETPID);
    }

    pid_t Sysdeps<GetPpid>::operator()() {
        return (long)syscall(SYSCALL_GETPPID);
    }

    int Sysdeps<FutexTid>::operator()() {
        return (long)syscall(SYSCALL_GETTID);
    }

    pid_t Sysdeps<GetTid>::operator()() {
        return (long)syscall(SYSCALL_GETTID);
    }

    uid_t Sysdeps<GetUid>::operator()() {
        UIDs uids = {};
        int rc = syscall(SYSCALL_GETRESUID, (uint64_t)&uids);
        if (rc < 0)
            return rc;
        return uids.ruid;
    }

    uid_t Sysdeps<GetEuid>::operator()() {
        UIDs uids = {};
        int rc = syscall(SYSCALL_GETRESUID, (uint64_t)&uids);
        if (rc < 0)
            return rc;
        return uids.euid;
    }

    uid_t Sysdeps<GetGid>::operator()() {
        GIDs gids = {};
        int rc = syscall(SYSCALL_GETRESGID, (uint64_t)&gids);
        if (rc < 0)
            return rc;
        return gids.rgid;
    }

    uid_t Sysdeps<GetEgid>::operator()() {
        GIDs gids = {};
        int rc = syscall(SYSCALL_GETRESGID, (uint64_t)&gids);
        if (rc < 0)
            return rc;
        return gids.egid;
    }

    int Sysdeps<OpenDir>::operator()(const char *path, int* handle) {
        return sysdep<Open>(path, O_DIRECTORY, 0, handle);
    }

    int Sysdeps<ReadEntries>::operator()(int handle, void* buffer, size_t max_size, size_t* bytes_read) {
        long rc = syscall(SYSCALL_GETDENTS, handle, (uint64_t)buffer, max_size, (uint64_t)bytes_read);
        if (rc < 0)
            return -rc;
        return 0;
    }

    int Sysdeps<Fork>::operator()(pid_t *pid) {
		long rc = syscall(SYSCALL_FORK);
		if (rc < 0)
            return -rc;
        *pid = (pid_t)rc;
        return 0;
	}

    int Sysdeps<Execve>::operator()(const char *path, char *const *argv, char *const *envp) {
        int rc = syscall(SYSCALL_EXEC, (uint64_t)path, (uint64_t)argv, (uint64_t)envp);
		if (rc < 0)
            return -rc;
        sysdep<LibcLog>("SYSCALL_EXEC returned!");
        sysdep<LibcPanic>();
    }

    int Sysdeps<GetCwd>::operator()(char* buffer, size_t size) {
        int rc = syscall(SYSCALL_GETCWD, (uint64_t)buffer, size);
        if (rc < 0)
            return -rc;
        return 0;
    }

    int Sysdeps<GetResuid>::operator()(uid_t* ruid, uid_t* euid, uid_t* suid) {
        UIDs uids = {};
        int rc = syscall(SYSCALL_GETRESUID, (uint64_t)&uids);
        if (rc < 0)
            return -rc;
        *ruid = uids.ruid;
        *euid = uids.euid;
        *suid = uids.suid;
        return 0;
    }

    int Sysdeps<GetResgid>::operator()(gid_t* rgid, gid_t* egid, gid_t* sgid) {
        GIDs gids = {};
        int rc = syscall(SYSCALL_GETRESGID, (uint64_t)&gids);
        if (rc < 0)
            return -rc;
        *rgid = gids.rgid;
        *egid = gids.egid;
        *sgid = gids.sgid;
        return 0;
    }

    #ifndef MLIBC_BUILDING_RTLD
    #define IOCTL_TTY_GET_NAME 0x464F5354474E
    #define TTY_NAME_MAX 24
    #define TTY_PREFIX "/dev/"

    int Sysdeps<Ttyname>::operator()(int fd, char* buf, size_t size) {
        size_t prefixLen = strlen(TTY_PREFIX);
        if (size < TTY_NAME_MAX + prefixLen)
            return -EINVAL;

        strcpy(buf, TTY_PREFIX);

        int res;
        return sysdep<Ioctl>(fd, IOCTL_TTY_GET_NAME, (void*)(buf + prefixLen), &res);
    }

    #endif

    int Sysdeps<Sigprocmask>::operator()(int how, const sigset_t* __restrict set, sigset_t* __restrict retrieve) {
        int rc = syscall(SYSCALL_SIGPROCMASK, how, (uint64_t)set, (uint64_t)retrieve);
        if (rc < 0)
            return -rc;
        return 0;
    }

    int Sysdeps<Symlink>::operator()(const char* target_path, const char* link_path) {
        return sysdep<Symlinkat>(target_path, AT_FDCWD, link_path);
    }

    int Sysdeps<Symlinkat>::operator()(const char* target_path, int dirfd, const char* link_path) {
        int rc = syscall(SYSCALL_SYMLINKAT, dirfd, (uint64_t)target_path, strlen(target_path), (uint64_t)link_path, strlen(link_path));
        if (rc < 0)
            return -rc;
        return 0;
    }

    int Sysdeps<Kill>::operator()(pid_t pid, int signal) {
        int rc = syscall(SYSCALL_KILL, (long)pid, signal);
        if (rc < 0)
            return -rc;
        return 0;
    }

    int Sysdeps<Sigpending>::operator()(sigset_t* set) {
        int rc = syscall(SYSCALL_SIGPENDING, (uint64_t)set);
        if (rc < 0)
            return -rc;
        return 0;
    }

#ifndef MLIBC_BUILDING_RTLD
    extern "C" void __mlibc_restorer();

    int Sysdeps<Sigaction>::operator()(int sig, const struct sigaction* __restrict act, struct sigaction* __restrict oldact) {
        struct sigaction newAction;
        if (act != nullptr)
            memcpy(&newAction, act, sizeof(struct sigaction));

        if (act != nullptr && (newAction.sa_flags & SA_RESTORER) == 0) {
            newAction.sa_restorer = __mlibc_restorer;
            newAction.sa_flags |= SA_RESTORER;
        }

        long rc = syscall(SYSCALL_SIGACTION, sig, act != nullptr ? (uint64_t)&newAction : 0, (uint64_t)oldact);
        if (rc < 0)
            return -rc;
        return 0;
    }

#endif

    int Sysdeps<GetHostname>::operator()(char* buffer, size_t bufsize) {
        if (buffer != nullptr && bufsize > 0) {
            const char* host = "frostyos";
            memcpy(buffer, host, 9 > bufsize ? bufsize : 9);
        }
        return 0;
    }

    int Sysdeps<Chdir>::operator()(const char* path) {
        int rc = syscall(SYSCALL_CHDIR, (uint64_t)path, strlen(path));
        if (rc < 0)
            return -rc;
        return 0;
    }

    int Sysdeps<Fchdir>::operator()(int fd) {
        int rc = syscall(SYSCALL_FCHDIR, fd);
        if (rc < 0)
            return -rc;
        return 0;
    }

    int Sysdeps<Ioctl>::operator()(int fd, unsigned long request, void* arg, int* result) {
        return syscall(SYSCALL_IOCTL, fd, request, (uint64_t)arg, (uint64_t)result);
    }

    int Sysdeps<GetPgid>::operator()(pid_t pid, pid_t* pgid) {
        long rc = syscall(SYSCALL_GETPGID, (long)pid);
        if (rc < 0)
            return -rc;
        *pgid = (pid_t)rc;
        return 0;
    }

    int Sysdeps<Tcgetwinsize>::operator()(int fd, struct winsize* winsz) {
        int res;
        return sysdep<Ioctl>(fd, TIOCGWINSZ, (void*)winsz, &res);
    }

    int Sysdeps<Tcsetwinsize>::operator()(int fd, const struct winsize* winsz) {
        int res;
        return sysdep<Ioctl>(fd, TIOCSWINSZ, (void*)winsz, &res);
    }

    int Sysdeps<Tcgetattr>::operator()(int fd, struct termios* attr) {
        int res;
        return sysdep<Ioctl>(fd, TCGETS, (void*)attr, &res);
    }

    int Sysdeps<Tcsetattr>::operator()(int fd, int how, const struct termios *attr) {
        int req;
        switch (how) {
        case TCSANOW:
            req = TCSETS;
            break;
        case TCSADRAIN:
            req = TCSETSW;
            break;
        case TCSAFLUSH:
            req = TCSETSF;
            break;
        default:
            return EINVAL;
        }
        int res;
        return sysdep<Ioctl>(fd, req, (void*)attr, &res);
    }

    int Sysdeps<Stat>::operator()(mlibc::fsfd_target fsfdt, int fd, const char* path, int flags, struct stat* statbuf) {
        int rc;
        switch (fsfdt) {
        case mlibc::fsfd_target::path:
            rc = syscall(SYSCALL_FSTATAT, AT_FDCWD, (uint64_t)path, strlen(path), (uint64_t)statbuf, flags);
            break;
        case mlibc::fsfd_target::fd:
            rc = syscall(SYSCALL_FSTATAT, fd, 0, 0, (uint64_t)statbuf, AT_EMPTY_PATH);
            break;
        case mlibc::fsfd_target::fd_path:
            rc = syscall(SYSCALL_FSTATAT, fd, (uint64_t)path, strlen(path), (uint64_t)statbuf, flags);
            break;
        default:
            return ENOSYS;
        }
        if (rc < 0)
            return -rc;
        return 0;
    }

    int Sysdeps<Waitpid>::operator()(pid_t pid, int* status, int flags, struct rusage*, pid_t* ret_pid) {
        long rc = syscall(SYSCALL_WAITPID, (long)pid, (uint64_t)status, flags);
        if (rc >= 0 && ret_pid != nullptr) {
            *ret_pid = rc;
            return 0;
        }
        return -rc;
    }

    int Sysdeps<Mkdir>::operator()(const char* path, mode_t mode) {
        return sysdep<Mkdirat>(AT_FDCWD, path, mode);
    }

    int Sysdeps<Mkdirat>::operator()(int dirfd, const char* path, mode_t mode) {
        int rc = syscall(SYSCALL_MKDIRAT, dirfd, (uint64_t)path, strlen(path), mode);
        if (rc < 0)
            return -rc;
        return 0;
    }

    int Sysdeps<Poll>::operator()(struct pollfd* fds, nfds_t count, int timeout, int* num_events) {
        int rc = syscall(SYSCALL_POLL, (uint64_t)fds, count, timeout);
        if (rc < 0) {
            *num_events = 0;
            return -rc;
        }
        *num_events = rc;
        return 0;
    }

    int Sysdeps<Ppoll>::operator()(struct pollfd* fds, nfds_t count, const struct timespec* ts, const sigset_t* mask, int* num_events) {
        int rc = syscall(SYSCALL_PPOLL, (uint64_t)fds, count, (uint64_t)ts, (uint64_t)mask);
        if (rc < 0) {
            *num_events = 0;
            return -rc;
        }
        *num_events = rc;
        return 0;
    }

#ifndef MLIBC_BUILDING_RTLD
    int Sysdeps<Pselect>::operator()(int num_fds, fd_set* read_set, fd_set* write_set, fd_set* except_set, const struct timespec* timeout, const sigset_t* sigmask, int* num_events) {
        pollfd* fds = (pollfd*)malloc(num_fds * sizeof(pollfd));
        if (fds == nullptr)
            return ENOMEM;

        int count = 0;
        for (int fd = 0; fd < num_fds; fd++) {
            short events = 0;
            if (read_set != nullptr && FD_ISSET(fd, read_set))
                events |= POLLIN;

            if (write_set != nullptr && FD_ISSET(fd, write_set))
                events |= POLLOUT;

            if (except_set != nullptr && FD_ISSET(fd, except_set))
                events |= POLLPRI;

            if (events != 0) {
                fds[count].fd = fd;
                fds[count].events = events;
                fds[count].revents = 0;
                count++;
            }
        }

        int num;
        int err = sysdep<Ppoll>(fds, count, timeout, sigmask, &num);

        if (err > 0) {
            free(fds);
            return err;
        }

        int returnCount = 0;
        for (int i = 0; i < count; i++) {
            int events = fds[i].events;
            if ((events & POLLIN) > 0 && (fds[i].revents & (POLLIN | POLLHUP | POLLERR)) == 0) {
                FD_CLR(fds[i].fd, read_set);
                events &= ~POLLIN;
            }

            if ((events & POLLOUT) > 0 && (fds[i].revents & (POLLOUT | POLLERR)) == 0) {
                FD_CLR(fds[i].fd, write_set);
                events &= ~POLLOUT;
            }

            if ((events & POLLPRI) > 0 && (fds[i].revents & POLLPRI) == 0) {
                FD_CLR(fds[i].fd, except_set);
                events &= ~POLLPRI;
            }

            if (events > 0)
                returnCount++;
        }

        *num_events = returnCount;
        free(fds);
        return 0;
    }
#endif

    int Sysdeps<Chmod>::operator()(const char* pathname, mode_t mode) {
        return sysdep<Fchmodat>(AT_FDCWD, pathname, mode, 0);
    }

    int Sysdeps<Fchmod>::operator()(int fd, mode_t mode) {
        return sysdep<Fchmodat>(fd, "", mode, AT_EMPTY_PATH);
    }

    int Sysdeps<Fchmodat>::operator()(int fd, const char* pathname, mode_t mode, int flags) {
        int rc = syscall(SYSCALL_FCHMODAT, fd, (uint64_t)pathname, strlen(pathname), mode, flags);
        if (rc < 0)
            return -rc;
        return 0;
    }

    int Sysdeps<Fchownat>::operator()(int dirfd, const char* pathname, uid_t owner, gid_t group, int flags) {
        UGIDs ids = {owner, group};
        int rc = syscall(SYSCALL_FCHOWNAT, dirfd, (uint64_t)pathname, strlen(pathname), std::bit_cast<uint64_t>(ids), flags);
        if (rc < 0)
            return -rc;
        return 0;
    }

    int Sysdeps<SetResuid>::operator()(uid_t ruid, uid_t euid, uid_t suid) {
        UIDs uids = {ruid, euid, suid};
        int rc = syscall(SYSCALL_SETRESUID, (uint64_t)&uids);
        if (rc < 0)
            return -rc;
        return 0;
    }

    int Sysdeps<SetResgid>::operator()(gid_t rgid, gid_t egid, gid_t sgid) {
        GIDs gids = {rgid, egid, sgid};
        int rc = syscall(SYSCALL_SETRESGID, (uint64_t)&gids);
        if (rc < 0)
            return -rc;
        return 0;
    }

    int Sysdeps<SetUid>::operator()(uid_t uid) {
        uid_t euid = sysdep<GetEuid>();
        if ((int)euid < 0)
            return euid;
        if (euid == 0)
            return sysdep<SetResuid>(uid, uid, uid);
        else
            return sysdep<SetResuid>(-1, uid, -1);
    }

    int Sysdeps<SetEuid>::operator()(uid_t euid) {
        return sysdep<SetResuid>(-1, euid, -1);
    }

    int Sysdeps<SetGid>::operator()(gid_t gid) {
        uid_t euid = sysdep<GetEuid>();
        if ((int)euid < 0)
            return euid;
        if (euid == 0)
            return sysdep<SetResgid>(gid, gid, gid);
        else
            return sysdep<SetResgid>(-1, gid, -1);
    }

    int Sysdeps<SetEgid>::operator()(gid_t egid) {
        return sysdep<SetResgid>(-1, egid, -1);
    }

    int Sysdeps<Unlinkat>::operator()(int dirfd, const char* path, int flags) {
        int rc = syscall(SYSCALL_UNLINKAT, dirfd, (uint64_t)path, strlen(path), flags);
        if (rc < 0)
            return -rc;
        return 0;
    }

    int Sysdeps<Rmdir>::operator()(const char* path) {
        return sysdep<Unlinkat>(AT_FDCWD, path, AT_REMOVEDIR);
    }

    int Sysdeps<Fcntl>::operator()(int fd, int request, va_list args, int* result) {
        long arg = va_arg(args, uint64_t);
        int rc = syscall(SYSCALL_FCNTL, fd, request, arg);
        if (rc < 0) {
            *result = 0;
            return -rc;
        }
        *result = rc;
        return 0;
    }

    int Sysdeps<Dup>::operator()(int fd, int flags, int* newfd) {
        int rc = syscall(SYSCALL_DUP, fd, flags);
        if (rc < 0)
            return -rc;
        *newfd = rc;
        return 0;
    }

    int Sysdeps<Dup2>::operator()(int fd, int flags, int newfd) {
        int rc = syscall(SYSCALL_DUP2, fd, newfd, flags);
        if (rc < 0)
            return -rc;
        return 0;
    }

    int Sysdeps<Truncate>::operator()(const char* path, off_t length) {
        int rc = syscall(SYSCALL_TRUNCATE, (uint64_t)path, strlen(path), length);
        if (rc < 0)
            return -rc;
        return 0;
    }

    int Sysdeps<Ftruncate>::operator()(int fd, size_t size) {
        int rc = syscall(SYSCALL_FTRUNCATE, fd, size);
        if (rc < 0)
            return -rc;
        return 0;
    }

    int Sysdeps<SetPgid>::operator()(pid_t pid, pid_t pgid) {
        int rc = syscall(SYSCALL_SETPGID, (long)pid, (long)pgid);
        if (rc < 0)
            return -rc;
        return 0;
    }

    int Sysdeps<SetSid>::operator()(pid_t* sid) {
        long rc = syscall(SYSCALL_SETSID);
        if (rc < 0)
            return -rc;
        *sid = (int)rc;
        return 0;
    }

    int Sysdeps<GetSid>::operator()(pid_t pid, pid_t* sid) {
        long rc = syscall(SYSCALL_GETSID, (long)pid);
        if (rc < 0)
            return -rc;
        *sid = (int)rc;
        return 0;
    }

    int Sysdeps<Tcflush>::operator()(int fd, int queue) {
        int res;
        return sysdep<Ioctl>(fd, TCFLSH, (void*)(intptr_t)queue, &res);
    }

    int Sysdeps<Tcdrain>::operator()(int fd) {
        int res;
        int value = 0;
        return sysdep<Ioctl>(fd, TCSBRK, (void*)(intptr_t)value, &res);
    }

    int Sysdeps<Sleep>::operator()(time_t* secs, long* nanos) {
        timespec t = { *secs, *nanos };
        int rc = syscall(SYSCALL_SLEEP, (uint64_t)&t);
        if (rc == -EINTR) {
            *secs = t.tv_sec;
            *nanos = t.tv_nsec;
        } else {
            *secs = 0;
            *nanos = 0;
        }
        return rc < 0 ? -rc : 0;
    }

    int Sysdeps<Pipe>::operator()(int* fds, int flags) {
        int rc = syscall(SYSCALL_PIPE, (uint64_t)fds, flags);
        if (rc < 0)
            return -rc;
        return 0;
    }

    int Sysdeps<Access>::operator()(const char* path, int mode) {
        return sysdep<Faccessat>(AT_FDCWD, path, mode, 0);
    }

    int Sysdeps<Faccessat>::operator()(int dirfd, const char* pathname, int mode, int flags) {
        int rc = syscall(SYSCALL_FACCESSAT, dirfd, (uint64_t)pathname, strlen(pathname), mode, flags);
        if (rc < 0)
            return -rc;
        return 0;
    }

    int Sysdeps<Umask>::operator()(mode_t mode, mode_t* old) {
        *old = (unsigned int)syscall(SYSCALL_UMASK, mode);
        return 0;
    }

    int Sysdeps<Rename>::operator()(const char* path, const char* new_path) {
        return sysdep<Renameat>(AT_FDCWD, path, AT_FDCWD, new_path);
    }

    int Sysdeps<Renameat>::operator()(int olddirfd, const char* old_path, int newdirfd, const char* new_path) {
        uint64_t fds = ((uint64_t)olddirfd << 32) | (uint32_t)newdirfd;
        int rc = syscall(SYSCALL_RENAMEAT, fds, (uint64_t)old_path, strlen(old_path), (uint64_t)new_path, strlen(new_path));
        if (rc < 0)
            return -rc;
        return 0;
    }

    int Sysdeps<Readlink>::operator()(const char* path, void* buffer, size_t max_size, ssize_t* length) {
        return sysdep<Readlinkat>(AT_FDCWD, path, buffer, max_size, length);
    }

    int Sysdeps<Readlinkat>::operator()(int dirfd, const char* path, void* buffer, size_t max_size, ssize_t* length) {
        ssize_t rc = syscall(SYSCALL_READLINKAT, dirfd, (uint64_t)path, strlen(path), (uint64_t)buffer, max_size);
        if (rc < 0) {
            *length = 0;
            return -rc;
        }
        *length = rc;
        return 0;
    }

    int Sysdeps<SetItimer>::operator()(int which, const struct itimerval* new_value, struct itimerval* old_value) {
        (void)which;
        (void)new_value;
        (void)old_value;
		return 0;
	}

    int Sysdeps<Fsync>::operator()(int) {
        return 0;
    }

    int Sysdeps<Socket>::operator()(int family, int type, int protocol, int* fd) {
        int rc = syscall(SYSCALL_SOCKET, family, type, protocol);
        if (rc < 0)
            return -rc;
        *fd = rc;
        return 0;
    }

    int Sysdeps<Socketpair>::operator()(int domain, int type_and_flags, int proto, int* fds) {
        return syscall(SYSCALL_SOCKETPAIR, domain, type_and_flags, proto, (uint64_t)fds);
    }

    int Sysdeps<Bind>::operator()(int fd, const struct sockaddr* addr_ptr, socklen_t addr_length) {
        return syscall(SYSCALL_BIND, fd, (uint64_t)addr_ptr, addr_length);
    }

    int Sysdeps<Listen>::operator()(int fd, int backlog) {
        return syscall(SYSCALL_LISTEN, fd, backlog);
    }

    int Sysdeps<Accept>::operator()(int fd, int* newfd, struct sockaddr* addr_ptr, socklen_t* addr_length, int flags) {
        socklen_t maxAddrLen = addr_length == nullptr ? 0 : *addr_length;
        int rc = syscall(SYSCALL_ACCEPT, fd, (uint64_t)addr_ptr, maxAddrLen, (uint64_t)addr_length, flags);
        if (rc < 0)
            return -rc;
        *newfd = rc;
        return 0;
    }

    int Sysdeps<Connect>::operator()(int fd, const struct sockaddr* addr_ptr, socklen_t addr_length) {
        return syscall(SYSCALL_CONNECT, fd, (uint64_t)addr_ptr, addr_length);
    }

    int Sysdeps<MsgSend>::operator()(int fd, const struct msghdr* hdr, int flags, ssize_t* length) {
        ssize_t rc = syscall(SYSCALL_SENDMSG, fd, (uint64_t)hdr, flags);
        if (rc < 0)
            return -rc;
        *length = rc;
        return 0;
    }

    int Sysdeps<MsgRecv>::operator()(int fd, struct msghdr* hdr, int flags, ssize_t* length) {
        ssize_t rc = syscall(SYSCALL_RECVMSG, fd, (uint64_t)hdr, flags);
        if (rc < 0)
            return -rc;
        *length = rc;
        return 0;
    }

    int Sysdeps<Shutdown>::operator()(int sockfd, int how) {
        return syscall(SYSCALL_SHUTDOWN, sockfd, how);
    }

    int Sysdeps<Sockname>::operator()(int fd, struct sockaddr* addr_ptr, socklen_t max_addr_length, socklen_t* actual_length) {
        return syscall(SYSCALL_SOCKNAME, fd, (uint64_t)addr_ptr, max_addr_length, (uint64_t)actual_length);
    }

    int Sysdeps<Peername>::operator()(int fd, struct sockaddr* addr_ptr, socklen_t max_addr_length, socklen_t* actual_length) {
        return syscall(SYSCALL_PEERNAME, fd, (uint64_t)addr_ptr, max_addr_length, (uint64_t)actual_length);
    }

    int Sysdeps<GetSockopt>::operator()(int fd, int layer, int number, void* buffer, socklen_t* size) {
        return syscall(SYSCALL_GETSOCKOPT, fd, layer, number, (uint64_t)buffer, (uint64_t)size);
    }

    int Sysdeps<SetSockopt>::operator()(int fd, int layer, int number, const void* buffer, socklen_t size) {
        return syscall(SYSCALL_SETSOCKOPT, fd, layer, number, (uint64_t)buffer, size);
    }

    int Sysdeps<Utimensat>::operator()(int dirfd, const char* pathname, const struct timespec* times, int flags) {
        if (pathname == nullptr || pathname[0] == '\0')
            flags |= AT_EMPTY_PATH;
        int rc = syscall(SYSCALL_UTIMENSAT, dirfd, (uint64_t)pathname, pathname != nullptr ? strlen(pathname) : 0, (uint64_t)times, flags);
        if (rc < 0)
            return -rc;
        return 0;
    }

    int Sysdeps<Tcflow>::operator()(int fd, int action) {
        int res;
        return sysdep<Ioctl>(fd, TCXONC, (void*)(intptr_t)action, &res);
    }

#ifndef MLIBC_BUILDING_RTLD
    int Sysdeps<Ptsname>::operator()(int fd, char* buffer, size_t length) {
        int index;
        int res;
        int rc = sysdep<Ioctl>(fd, TIOCGPTN, &index, &res);
		if (rc != 0)
			return rc;

		if((size_t)snprintf(buffer, length, "/dev/pts/%d", index) >= length)
			return ERANGE;

		return 0;
    }
#endif

    int Sysdeps<Unlockpt>::operator()(int fd) {
        int unlock = 0;
        int res;
        return sysdep<Ioctl>(fd, TIOCSPTLCK, &unlock, &res);
    }

    int Sysdeps<Tcsendbreak>::operator()(int fd, int dur) {
        int res;
        return sysdep<Ioctl>(fd, TCSBRK, (void*)(intptr_t)dur, &res);
    }
}