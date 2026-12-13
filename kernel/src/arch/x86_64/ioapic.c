#include <acpi.h>
#include <arch/x86_64/ioapic.h>
#include <log.h>
#include <paging.h>
#include <panic.h>
#include <slab.h>
#include <stdbool.h>
#include <vmm.h>

#define DEBUG(fmt, ...) dprintf("ioapic", fmt, __VA_ARGS__)

static LLHead ioApics;
static LLHead isaOverrides;

static SlabCache ioApicCache;
static SlabCache isaOverrideCache;

void ioApicWriteReg(IOAPIC* ioApic, u32 reg, u32 value) {
  *(u32 volatile*)ioApic->ioAddr = reg;
  *(u32 volatile*)(ioApic->ioAddr + 0x10) = value;
}

u32 ioApicReadReg(IOAPIC* ioApic, u32 reg) {
  *(u32 volatile*)ioApic->ioAddr = reg;
  return *(u32 volatile*)(ioApic->ioAddr + 0x10);
}

void ioApicAdd(int id, u64 ioAddr, u32 baseGsi) {
  IOAPIC* ioApic = slabAlloc(&ioApicCache);

  vmmMap(TO_HHDM(ioAddr), ioAddr, PAGE_WRITABLE | PAGE_MMIO, PAGE_SIZE);

  ioApic->ioAddr = TO_HHDM(ioAddr);
  ioApic->gsiStart = baseGsi;

  int redirEntries = (ioApicReadReg(ioApic, IOAPIC_REGVER) >> 16) + 1;
  ioApic->gsiEnd = baseGsi + redirEntries;

  ioApic->id = id;

  llInsertFront(&ioApics, &ioApic->head);

  DEBUG("new io apic ioaddr %llx gsistart %d gsiend %d\n", ioApic->ioAddr,
        ioApic->gsiStart, ioApic->gsiEnd);
}

void ioApicParseMadt() {
  MADT* madt = acpiFindTable("APIC");

  if (madt == 0) {
    panic("no i/o apics are available\n");
  }

  char* tableEnd = (char*)madt + madt->header.length;
  char* ptr = (char*)&madt->entries;

  while (ptr < tableEnd) {
    MADTEntry* ent = (MADTEntry*)ptr;

    if (ent->entryType == 1) {
      /**
       * init io apic
       */
      u8 id = *(u8*)(ptr + 2);
      u32 addr = *(u32*)(ptr + 4);
      u32 gsi = *(u32*)(ptr + 8);

      ioApicAdd(id, addr, gsi);
    } else if (ent->entryType == 2) {
      /**
       * init io apic override (isa -> gsi)
       */
      ISAOverride* override = slabAlloc(&isaOverrideCache);

      override->bus = *(u8*)(ptr + 2);
      override->isaSource = *(u8*)(ptr + 3);
      override->gsi = *(u32*)(ptr + 4);
      override->flags = *(u16*)(ptr + 8);

      llInsertFront(&isaOverrides, &override->head);

      DEBUG("new override for isa %d -> gsi %d flags %x\n", override->isaSource,
            override->gsi, override->flags);
    }

    ptr += ent->entryLength;
  }
}

void ioApicWriteRedirEntry(IOAPIC* ioApic,
                           int entryId,
                           u8 vector,
                           u8 delivery,
                           u8 destinationMode,
                           u8 deliveryStatus,
                           u8 polarity,
                           u8 trigger,
                           u8 mask,
                           u32 destination) {
  u32 low = 0;
  u32 high = 0;

  low |= vector;
  low |= (delivery & 0x3) << 8;
  low |= (destinationMode & 1) << 11;
  low |= (deliveryStatus & 1) << 12;
  low |= (polarity & 1) << 13;
  low |= (trigger & 1) << 15;
  low |= (mask & 1) << 16;

  high |= (destination << 24);

  int pos = (IOAPIC_REGREDIR + 2 * entryId);

  ioApicWriteReg(ioApic, pos, low);
  ioApicWriteReg(ioApic, pos + 1, high);
}

IOAPIC* ioApicFindForGSI(u32 gsi) {
  LLHead* curr;

  LL_TRAVERSE(curr, &ioApics) {
    IOAPIC* currIoApic = LIST_ENTRY(curr, IOAPIC, head);

    if (gsi >= currIoApic->gsiStart && gsi < currIoApic->gsiEnd) {
      return currIoApic;
    }
  }
  return 0;
}

void ioApicMap(u32 gsi, int vector, u16 polarity, u16 trigger, bool mask) {
  IOAPIC* ioApic = ioApicFindForGSI(gsi);

  if (ioApic == 0) {
    panic("couldn't find an i/o apic for gsi %d!!!\n", gsi);
  }

  ioApicWriteRedirEntry(ioApic, gsi - ioApic->gsiStart, vector, 0, 0, 0,
                        polarity, trigger, mask, 0);
  DEBUG("mapped gsi %d to vector %d mask %d\n", gsi, vector, mask);
}

void ioApicMapISA(int isa, int vector, bool mask) {
  u32 gsi = isa;

  u16 polarity = 0;
  u16 trigger = 0;

  /**
   * check for isa override
   */
  LLHead* curr;

  LL_TRAVERSE(curr, &isaOverrides) {
    ISAOverride* currOverride = LIST_ENTRY(curr, ISAOverride, head);

    if (currOverride->isaSource == isa) {
      gsi = currOverride->gsi;

      polarity = (currOverride->flags & 0x3);
      trigger = ((currOverride->flags >> 2) & 0x3);

      break;
    }
  }
  ioApicMap(gsi, vector, polarity, trigger, mask);
}

void ioApicInitializer(void* buf) {
  IOAPIC* ioApic = (IOAPIC*)buf;

  llInitHead(&ioApic->head);
}

void ioApicISAOverrideInitializer(void* buf) {
  ISAOverride* override = (ISAOverride*)buf;

  llInitHead(&override->head);
}

void ioApicInit() {
  slabInitCache(&ioApicCache, "io apics", sizeof(IOAPIC), ioApicInitializer);
  slabInitCache(&isaOverrideCache, "io apic isa overrides", sizeof(ISAOverride),
                ioApicISAOverrideInitializer);

  llInitHead(&ioApics);
  llInitHead(&isaOverrides);

  ioApicParseMadt();
}