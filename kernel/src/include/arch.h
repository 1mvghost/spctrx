#ifndef ARCH_H
#define ARCH_H

void archDisableInterrupts();
void archEnableInterrupts();
void archWaitForInterrupt();
void archWait();
void archHcf();

void archDebugPutc(char ch);

void archEarlyInit();
void archInit();
void archFinishInit();

void archApInit();

#endif