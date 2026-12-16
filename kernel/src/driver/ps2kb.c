#include <arch/x86_64/ioapic.h>
#include <arch/x86_64/lapic.h>
#include <io.h>
#include <irq.h>
#include <log.h>
#include <ps2kb.h>
#include <stdbool.h>

#define DEBUG(fmt, ...) dprintf("ps2kb", fmt, __VA_ARGS__)

void ps2KbHandleIrq() {
  int scancode = archIn8(0x60);
  
  DEBUG("scancode %x\n", scancode);

  lapicSendEOI();
}

void ps2KbInit() {
  int vector = irqAllocVector();

  irqInstall(vector, ps2KbHandleIrq);

  ioApicMapISA(ISA_KEYBOARD, vector, false);
}