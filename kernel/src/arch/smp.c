#include <arch.h>
#include <boot.h>
#include <limine.h>
#include <log.h>
#include <smp.h>

#define DEBUG(fmt, ...) dprintf("smp", fmt, __VA_ARGS__)

__attribute__((
    used,
    section(".limine_requests"))) static volatile struct limine_mp_request
    mpRequest = {.id = LIMINE_MP_REQUEST_ID, .revision = 4};

void smpApEntry(struct limine_mp_info* info) {
  archDisableInterrupts();

  DEBUG("now initializing cpu id %lld\n", info->processor_id);

  INIT_CPU_DATA(data);

  archApInit();
  archSetCPUData(&data);

  archFinishInit();
}

void smpInit() {
  if (mpRequest.response == 0) {
    DEBUG("no extra cpus!\n", "");
    return;
  }

  struct limine_mp_response* m = mpRequest.response;

  size_t count = m->cpu_count;

  DEBUG("found %d cpus\n", m->cpu_count);

  for (u64 cpu = 1; cpu < count; cpu++) {
    m->cpus[cpu]->goto_address = smpApEntry;
  }
}