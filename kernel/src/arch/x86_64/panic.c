#include <arch.h>
#include <arch/x86_64/panic.h>
#include <log.h>
#include <panic.h>

#define DEBUG(fmt, ...) dprintf("panic", fmt, __VA_ARGS__)

static const char* exceptions[32] = {"Div By Zero",
                                     "Debug",
                                     "NMI",
                                     "Breakpoint",
                                     "Overflow",
                                     "Bound Range Exceeded",
                                     "Invalid Opcode",
                                     "Device Not Available",
                                     "Double Fault",
                                     "Coprocessor Segment Overrun",
                                     "Bad TSS",
                                     "Segment Not Present",
                                     "Stack-Segment Fault",
                                     "General Protection Fault",
                                     "Page Fault",
                                     "Unknown",
                                     "x87 Floating-Point",
                                     "Alignment Check",
                                     "Machine Check",
                                     "Unknown",
                                     "Unknown",
                                     "Unknown",
                                     "Unknown",
                                     "Unknown",
                                     "Unknown",
                                     "Unknown",
                                     "Unknown",
                                     "Unknown",
                                     "Unknown",
                                     "Unknown"};

void panicIsr(Regs* regs) {
  archDisableInterrupts();

  DEBUG("kernel exception!\n", "");
  DEBUG("%s\n", exceptions[regs->intId]);
  DEBUG("err %016llx int %016llx\n", regs->errId, regs->intId);
  DEBUG("rax %016llx r8  %016llx\n", regs->rax, regs->r8);
  DEBUG("rbx %016llx r9  %016llx\n", regs->rbx, regs->r9);
  DEBUG("rcx %016llx r10 %016llx\n", regs->rcx, regs->r10);
  DEBUG("rdx %016llx r11 %016llx\n", regs->rdx, regs->r11);
  DEBUG("rsi %016llx r12 %016llx\n", regs->rsi, regs->r12);
  DEBUG("rdi %016llx r13 %016llx\n", regs->rdi, regs->r13);
  DEBUG("rbp %016llx r14 %016llx\n", regs->rbp, regs->r14);
  DEBUG("rip %016llx r15 %016llx\n", regs->rip, regs->r15);
  DEBUG("rfl %016llx\n", regs->rFlags);
  DEBUG("cs  %016llx ss  %016llx\n", regs->cs, regs->ss);
  DEBUG("rsp %016llx\n", regs->rsp);

  panic("");
}

void archStacktrace() {
  struct Stacktrace* stk;
  asm volatile("movq %%rbp,%0" : "=r"(stk)::);

  for (u64 fr = 0; stk && fr < 10; ++fr) {
    if (stk->rip == 0) {
      break;
    }
    DEBUG("%llx\n", stk->rip);
    stk = stk->rbp;
  }
}