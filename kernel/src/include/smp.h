#ifndef SMP_H
#define SMP_H

#include <task.h>

#define MAX_CPUS 64

typedef struct _CPUData {
  struct _CPUData* self;

  Task* currentTask;
} CPUData;

void smpInit();

#endif