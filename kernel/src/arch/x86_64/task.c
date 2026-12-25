#include <arch.h>
#include <arch/x86_64/isr.h>
#include <arch/x86_64/task.h>
#include <string.h>
#include <task.h>

/**
 * only to be called from an interrupt context
 */
void archSwitchTask(Task* task, void* regs) {
  Task* current = archGetCPUData()->currentTask;

  TaskData* data = (TaskData*)task->archData;

  /**
   * save the current state
   */
  if (current != 0) {
    TaskData* currentData = (TaskData*)current->archData;

    memcpy(&currentData->regs, regs, sizeof(Regs));
  }

  /**
   * load the next's task state
   */
  memcpy(regs, &data->regs, sizeof(Regs));
}

void archInitTask(Task* task, u64 ip, u64 stackTop) {
  TaskData* data = (TaskData*)task->archData;

  /**
   * TODO: user mode segments
   */
  data->regs.cs = 0x08;
  data->regs.ss = 0x10;

  data->regs.rbp = stackTop;
  data->regs.rsp = stackTop;

  data->regs.rip = ip;

  data->regs.rFlags = 0x202;
}