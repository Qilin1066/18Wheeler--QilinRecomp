// The self-test APK's tracer (CI's emulator check only, never in the release APK):
// runs a program as its debugger and, when Android's system call filter for apps
// stops it (SIGSYS), says which call it was. A program killed by the filter
// otherwise just ends with status 159 and nothing in the log.
#include <signal.h>
#include <stdio.h>
#include <sys/ptrace.h>
#include <sys/wait.h>
#include <unistd.h>

int main(int argc, char** argv) {
    if (argc < 2) return 2;
    const pid_t child = fork();
    if (child < 0) { perror("qilin_trace: fork"); return 2; }
    if (child == 0) {
        ptrace(PTRACE_TRACEME, 0, 0, 0);
        raise(SIGSTOP);
        execv(argv[1], argv + 1);
        perror("qilin_trace: exec");
        _exit(127);
    }
    int status = 0;
    if (waitpid(child, &status, 0) < 0) { perror("qilin_trace: wait"); return 2; }
    if (ptrace(PTRACE_SETOPTIONS, child, 0, PTRACE_O_EXITKILL | PTRACE_O_TRACECLONE | PTRACE_O_TRACEFORK |
               PTRACE_O_TRACEVFORK | PTRACE_O_TRACEEXEC) != 0)
        perror("qilin_trace: options");
    ptrace(PTRACE_CONT, child, 0, 0);
    for (;;) {
        const pid_t who = waitpid(-1, &status, __WALL);
        if (who < 0) return 2;
        if (WIFEXITED(status) || WIFSIGNALED(status)) {
            if (who != child) continue;
            return WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
        }
        if (!WIFSTOPPED(status)) continue;
        int signal = WSTOPSIG(status);
        if (status >> 16 || signal == SIGTRAP) signal = 0;  // ptrace's own stops (a thread, exec)
        else if (signal == SIGSTOP) signal = 0;  // a new thread's first stop
        else if (signal == SIGSYS) {
            siginfo_t info;
            if (ptrace(PTRACE_GETSIGINFO, who, 0, &info) == 0)
                fprintf(stderr, "qilin_trace: the system call filter refused call %d (audit arch 0x%x) in %d\n",
                        info.si_syscall, info.si_arch, (int)who);
        }
        ptrace(PTRACE_CONT, who, 0, (void*)(long)signal);
    }
}
