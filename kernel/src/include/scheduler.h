#ifndef SCHEDULER_H
#define SCHEDULER_H

#include <task.h>

void schedulerEnqueue(Task* task);
void schedulerDequeue(Task* task);
void schedulerTick(void* regs);
void schedulerInit();

#endif
