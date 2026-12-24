#ifndef ARCH_H
#define ARCH_H

#include <smp.h>

void archDisableInterrupts();
void archEnableInterrupts();
void archWaitForInterrupt();
void archWait();
void archHcf();

CPUData* archGetCPUData();
void archSetCPUData(CPUData* data);

void archDebugPutc(char ch);

void archEarlyInit();
void archInit();
void archFinishInit();

void archApInit();

#endif