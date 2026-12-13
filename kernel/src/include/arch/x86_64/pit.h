#ifndef X86_64_PIT_H
#define X86_64_PIT_H

#include <util.h>

void pitPrepareSleep(u32 ticks);
void pitStartSleep();
void pitDisable();
void pitInit();

#endif