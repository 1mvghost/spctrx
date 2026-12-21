#ifndef X86_64_TASK_H
#define X86_64_TASK_H

#include <arch/x86_64/isr.h>

typedef struct {
  Regs regs;
  // void* pml4;
} TaskData;

#endif