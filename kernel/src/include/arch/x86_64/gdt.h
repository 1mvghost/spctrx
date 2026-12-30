#ifndef X86_64_GDT_H
#define X86_64_GDT_H

void gdtReloadSegments();

void gdtInit();
void gdtFlush();

#endif