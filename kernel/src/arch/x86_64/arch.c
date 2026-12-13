#include <arch.h>
#include <arch/x86_64/apic.h>
#include <arch/x86_64/gdt.h>
#include <arch/x86_64/idt.h>
#include <arch/x86_64/isr.h>
#include <arch/x86_64/lapic.h>
#include <arch/x86_64/msr.h>
#include <arch/x86_64/paging.h>
#include <arch/x86_64/pit.h>
#include <arch/x86_64/serial.h>
#include <irq.h>
#include <panic.h>
#include <printf.h>

void archDisableInterrupts() {
  asm volatile("cli");
}

void archEnableInterrupts() {
  asm volatile("sti");
}

void archWaitForInterrupt() {
  asm volatile("hlt");
}

void archHcf() {
  archDisableInterrupts();

  for (;;) {
    archWaitForInterrupt();
  }
}

void archEarlyInit() {
  gdtInit();
  idtInit();
  isrInit();

  serialInit();

  pagingInit();

  /**
   * check for msr support
   */
  if (!msrCheckSupport()) {
    panic("msr not supported!\n");
  }
}

void archTimerTick() {
  printf("timer tick!\n");

  lapicSendEOI();
}

void archInit() {
  apicInit();

  /**
   * use the pit as a temporary timer to calibrate the lapic timer
   * TODO: use it as a fallback when lapic timer won't work
   */
  pitInit();

  /**
   * initialize the lapic timer
   */
  int vector = irqAllocVector();

  irqInstall(vector, archTimerTick);

  lapicInitTimer(vector);
}

void archApEarlyInit() {
  gdtFlush();
  idtFlush();
}