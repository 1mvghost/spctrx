#ifndef TASK_H
#define TASK_H

#include <ll.h>
#include <stddef.h>
#include <util.h>

typedef struct {
  char archData[256];

  LLHead head;
} Task;

void archSwitchTask(Task* task, Task* current, void* regs);
void archInitTask(Task* task, u64 ip, u64 stackTop);

Task* taskCreate(u64 ip, void* stackTop);

void taskInit();

#endif