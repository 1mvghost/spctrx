#include <arch.h>
#include <boot.h>
#include <limine.h>
#include <log.h>
#include <smp.h>
#include <stdatomic.h>

#define DEBUG(fmt, ...) dprintf("smp", fmt, __VA_ARGS__)

static CPUData cpuData[MAX_CPUS];

__attribute__((
    used,
    section(".limine_requests"))) static volatile struct limine_mp_request
    mpRequest = {.id = LIMINE_MP_REQUEST_ID, .revision = 4};

void smpApEntry(struct limine_mp_info* info) {
  archDisableInterrupts();

  DEBUG("now initializing cpu id %lld\n", info->processor_id);

  archApInit();

  archSetCPUData(&cpuData[info->processor_id]);

  archFinishInit();
}

void smpInitData() {
  for (u64 cpu = 0; cpu < MAX_CPUS; cpu++) {
    cpuData[cpu].self = &cpuData[cpu];
  }
}

void smpInit() {
  smpInitData();

  archSetCPUData(&cpuData[0]);

  if (mpRequest.response == 0) {
    DEBUG("no extra cpus!\n", "");
    return;
  }

  struct limine_mp_response* m = mpRequest.response;

  size_t count = m->cpu_count;

  /**
   * make sure we load at most MAX_CPUS cpus
   */
  if (count > MAX_CPUS) {
    DEBUG("found more than %d cpus\n", MAX_CPUS);
    count = MAX_CPUS;
  }

  DEBUG("found %d cpus\n", m->cpu_count);

  for (u64 cpu = 1; cpu < count; cpu++) {
    m->cpus[cpu]->goto_address = smpApEntry;
  }
}