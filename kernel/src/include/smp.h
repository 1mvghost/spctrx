#ifndef SMP_H
#define SMP_H

#define MAX_CPUS 64

typedef struct _CPUData {
  struct _CPUData* self;

  // int magic;
} CPUData;

void smpInit();

#endif