#include <arch.h>
#include <arch/x86_64/ioapic.h>
#include <arch/x86_64/lapic.h>
#include <arch/x86_64/pit.h>
#include <io.h>
#include <irq.h>
#include <log.h>
#include <stdbool.h>

#define DEBUG(fmt, ...) dprintf("pit", fmt, __VA_ARGS__)

static int pitVector = 0;
static u64 pitCurrentSleep = 0;
static volatile u64 pitTicks = 0;

void pitSetHz(u16 hz) {
  u16 count = 1193180 / hz;

  archOut8(0x40, count & 0xff);
  archOut8(0x40, (count & 0xff00) >> 8);
}

void pitPrepareSleep(u32 ticks) {
  pitCurrentSleep = ticks;
}

void pitStartSleep() {
  archDisableInterrupts();

  DEBUG("sleeping for %lld ticks\n", pitCurrentSleep);

  pitTicks = 0;

  archEnableInterrupts();

  while (pitTicks < pitCurrentSleep) {
    archWaitForInterrupt();
  }

  archDisableInterrupts();
}

void pitTick() {
  pitTicks++;

  // DEBUG("ticked! %lld ticks\n", pitTicks);

  lapicSendEOI();
}

void pitDisable() {
  ioApicMapISA(ISA_PIT, pitVector, true);
}

void pitInit() {
  pitSetHz(1000);

  pitVector = irqAllocVector();

  irqInstall(pitVector, pitTick);

  ioApicMapISA(ISA_PIT, pitVector, false);
}