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
#include <smp.h>
#include <task.h>
#include <util.h>

static int timerVector;

void archDisableInterrupts() {
  asm volatile("cli");
}

void archEnableInterrupts() {
  asm volatile("sti");
}

void archWaitForInterrupt() {
  asm volatile("hlt");
}

void archWait() {
  asm volatile("pause");
}

void archHcf() {
  archDisableInterrupts();

  for (;;) {
    archWaitForInterrupt();
  }
}

CPUData* archGetCPUData() {
  CPUData* ptr;
  asm volatile("movq %%gs:0, %%rax" : "=a"(ptr));

  return ptr;
}

void archSetCPUData(CPUData* data) {
  wrmsr(0xC0000102, (u64)data);
  asm volatile("swapgs");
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

// void testTaskEntry() {
//   printf("printf from task\n");
//   for (;;) {
//     archWaitForInterrupt();
//   }
// }

void archTimerTick(void* regs) {
  UNUSED(regs);
  // printf("timer tick from cpu with lapic regid %x\n",
  //        lapicReadReg(LAPIC_REGID));

  // Task* test = taskCreate((u64)testTaskEntry, 0);
  // archSwitchTask(test, 0, regs);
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
  lapicCalibrateTimer();

  timerVector = irqAllocVector();

  irqInstall(timerVector, archTimerTick);
}

void archApInit() {
  gdtFlush();
  idtFlush();

  lapicInit();
}

void archFinishInit() {
  lapicStartTimer(timerVector);

  archEnableInterrupts();

  for (;;) {
    archWaitForInterrupt();
  }
}