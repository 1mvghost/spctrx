#ifndef X86_64_LAPIC_H
#define X86_64_LAPIC_H

#define IA32_APIC_BASE_MSR 0x1B
#define IA32_APIC_BASE_MSR_BSP 0x100  // Processor is a BSP
#define IA32_APIC_BASE_MSR_ENABLE 0x800

#define PIC1_DATA 0x21
#define PIC2_DATA 0xa1

#define LAPIC_REGID 0x20
#define LAPIC_REGVER 0x30
#define LAPIC_REGEOI 0xb0
#define LAPIC_REGSPI 0xf0

#define LAPIC_REGLVT_TIMER 0x320

#define LAPIC_REGTIMER_INITCNT 0x380
#define LAPIC_REGTIMER_CURRCNT 0x390
#define LAPIC_REGTIMER_DIV 0x3e0

#define LAPIC_TIMER_MODE_PERIODIC 0x20000

#define LAPIC_DISABLE 0x10000

#include <util.h>

u32 lapicReadReg(u32 reg);

void lapicSendEOI();
void lapicCalibrateTimer();
void lapicStartTimer(int vector);
void lapicInit();

#endif