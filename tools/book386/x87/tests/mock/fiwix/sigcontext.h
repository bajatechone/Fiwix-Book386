#ifndef MOCK_SIGCONTEXT_H
#define MOCK_SIGCONTEXT_H
struct sigcontext {
 unsigned int gs, fs, es, ds, edi, esi, ebp, esp;
 int ebx, edx, ecx, eax, err;
 unsigned int eip, cs, eflags, oldesp, oldss;
};
#endif
