#include <bitmap.h>
#include <irq.h>
#include <log.h>
#include <pmm.h>
#include <vmm.h>

#define DEBUG(fmt, ...) dprintf("irq", fmt, __VA_ARGS__)
/**
 * don't count the exceptions
 */
#define IRQ_HANDLERS (256 - 32)

static void (*handlers[IRQ_HANDLERS])(void* regs);
static Bitmap irqBitmap;

void irqHandle(int irq, void* regs) {
  handlers[irq](regs);

  // DEBUG("received irq %d\n", irq);
}

int irqAllocVector() {
  int vector = bitmapFind(&irqBitmap, 1);

  bitmapSet(&irqBitmap, vector, true);

  return vector + 32;
}

void irqInstall(int vector, void (*handler)(void* regs)) {
  vector -= 32;

  handlers[vector] = handler;

  bitmapSet(&irqBitmap, vector, true);
}

void irqHandleSpurious() {
  DEBUG("spurious interrupt!\n", "");
}

void irqInit() {
  bitmapInit(&irqBitmap, IRQ_HANDLERS, TO_HHDM(pmmAlloc(1)));

  irqInstall(255, irqHandleSpurious);
}