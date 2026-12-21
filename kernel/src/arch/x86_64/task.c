#include <arch/x86_64/task.h>
#include <task.h>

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