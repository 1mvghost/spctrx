#ifndef SMP_H
#define SMP_H

#include <task.h>

#define INIT_CPU_DATA(name) CPUData name = {.self = &data, .currentTask = 0};

typedef struct _CPUData {
  struct _CPUData* self;

  Task* currentTask;
} CPUData;

void smpInit();

#endif