#include <arch.h>
#include <ll.h>
#include <log.h>
#include <spinlock.h>
#include <task.h>

#define DEBUG(fmt, ...) dprintf("scheduler", fmt, __VA_ARGS__)

static LLHead schedulerQueue;
static SPINLOCK(schedulerQueueLock);
static SPINLOCK(schedulerTickLock);

void schedulerEnqueue(Task* task) {
  spinlockAcquire(&schedulerQueueLock);

  LLHead* current = &schedulerQueue;

  while (current->next != &schedulerQueue) {
    current = current->next;
  }

  llInsertFront(current, &task->schedulerHead);

  spinlockDrop(&schedulerQueueLock);
}

void schedulerDequeue(Task* task) {
  spinlockAcquire(&schedulerQueueLock);

  llDelete(&task->schedulerHead);

  spinlockDrop(&schedulerQueueLock);
}

Task* schedulerGetNextTask() {
  if (llEmpty(&schedulerQueue)) {
    return 0;
  }
  spinlockAcquire(&schedulerQueueLock);

  LLHead* next = schedulerQueue.next;
  Task* nextTask = LIST_ENTRY(next, Task, schedulerHead);

  spinlockDrop(&schedulerQueueLock);

  schedulerDequeue(nextTask);

  return nextTask;
}

void schedulerTick(void* regs) {
  spinlockAcquire(&schedulerTickLock);

  if (archGetCPUData()->currentTask != 0) {
    schedulerEnqueue(archGetCPUData()->currentTask);
  }

  Task* nextTask = schedulerGetNextTask();

  if (nextTask == 0) {
    spinlockDrop(&schedulerTickLock);
    return;
  }

  archSwitchTask(nextTask, regs);

  archGetCPUData()->currentTask = nextTask;

  spinlockDrop(&schedulerTickLock);
}

void schedulerInit() {
  llInitHead(&schedulerQueue);
}