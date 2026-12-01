#ifndef MP_H
#define MP_H
#include <fiwix/math387-state.h>
struct proc {struct math387_state math387;};
extern struct proc *current;
#endif
