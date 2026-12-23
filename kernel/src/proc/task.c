#include <ll.h>
#include <log.h>
#include <paging.h>
#include <pmm.h>
#include <slab.h>
#include <stdatomic.h>
#include <stddef.h>
#include <task.h>
#include <vmm.h>

#define DEBUG(fmt, ...) dprintf("task", fmt, __VA_ARGS__)

#define STACK_SIZE_PAGES 4

static LLHead tasks;
static SlabCache taskCache;

Task* taskCreate(u64 ip, void* stackTop) {
  Task* task = slabAlloc(&taskCache);

  if (stackTop == 0) {
    /**
     * the stack grows downwards
     */
    stackTop =
        TO_HHDM(pmmAlloc(STACK_SIZE_PAGES) + (STACK_SIZE_PAGES * PAGE_SIZE));
  }

  archInitTask(task, ip, (u64)stackTop);

  llInsertFront(&tasks, &task->head);

  // DEBUG("new task ip %llx stackTop %llx\n", ip, stackTop);

  return task;
}

void taskInitializer(void* buf) {
  Task* task = (Task*)buf;

  llInitHead(&task->head);
}

void taskInit() {
  slabInitCache(&taskCache, "tasks", sizeof(Task), taskInitializer);

  llInitHead(&tasks);
}