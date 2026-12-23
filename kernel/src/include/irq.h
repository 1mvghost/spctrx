#ifndef IRQ_H
#define IRQ_H

void irqHandle(int irq, void* regs);
int irqAllocVector();
void irqInstall(int vector, void (*handler)(void* regs));
void irqInit();

#endif