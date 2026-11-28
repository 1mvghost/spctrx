#include <devfs.h>
#include <ll.h>
#include <log.h>
#include <printf.h>
#include <slab.h>
#include <string.h>
#include <tmpfs.h>
#include <vfs.h>
#include <vfsops.h>

#define DEBUG(fmt, ...) dprintf("vfs", fmt, __VA_ARGS__)

static LLHead mnts;
static FsNode* root;

static SlabCache nodeCache;

FsNode* vfsAllocNode(FsMnt* mnt) {
  FsNode* node = slabAlloc(&nodeCache);

  node->mnt = mnt;

  llInsertFront(&mnt->nodes, &node->head);

  return node;
}

FsMnt* vfsFindMnt(FsNode* n) {
  if (!n) {
    return 0;
  }

  LLHead* current;

  LL_TRAVERSE(current, &mnts) {
    FsMnt* mnt = LIST_ENTRY(current, FsMnt, head);
    if (mnt->mountpoint == n) {
      return mnt;
    }
  }

  return 0;
}

FsNode* vfsLook(FsNode* current, char* name) {
  if (!current) {
    return 0;
  }
  if (current->type == TYPE_FILE) {
    return 0;
  }
  if (!current->ops || !current->ops->lookup) {
    return 0;
  }

  FsNode* currNode = current->ops->lookup(current, name);

  /* mnt check */
  FsMnt* mnt = vfsFindMnt(currNode);
  if (mnt) {
    currNode = mnt->root;
  }

  return currNode;
}

FsNode* vfsLookup(char* path) {
  if (!path) {
    return 0;
  }

  FsNode* current = root;

  FsMnt* mnt = vfsFindMnt(current);
  if (mnt) {
    current = mnt->root;
  }

  char sp[64];
  sp[0] = '\0';

  char* p = path;
  int i = 0;

  while (*p) {
    if (*p == '/') {
      if (i > 0) {
        current = vfsLook(current, sp);

        if (!current || current->type == TYPE_FILE) {
          return 0;
        }
      }

      sp[0] = '\0';
      i = 0;

    } else {
      if (i >= 63) {
        continue;
      }
      sp[i] = *p;
      i++;
      sp[i] = '\0';
    }

    ++p;
  }

  /* check if there's anything left to handle */
  if (sp[0] != '\0') {
    current = vfsLook(current, sp);
  }

  return current;
}

static SlabCache mntCache;

bool vfsMount(char* path, char* dev, char* type) {
  FsNode* lookedUp = vfsLookup(path);

  if (!lookedUp) {
    DEBUG("cannot mount on nonexistent path %s\n", path);
    return false;
  }

  FsMnt* mnt = slabAlloc(&mntCache);

  strncpy(mnt->type, type, sizeof(mnt->type) - 1);
  strncpy(mnt->dev, dev, sizeof(mnt->dev) - 1);
  strncpy(mnt->path, path, sizeof(mnt->path) - 1);

  mnt->mountpoint = lookedUp;

  if (!strcmp(type, "tmp")) {
    tmpfsMount(mnt);
  }
  if (!strcmp(type, "dev")) {
    devfsMount(mnt);
  }

  llInsertFront(&mnts, &mnt->head);

  DEBUG("mounted %s fs %s\n", path, type);

  return true;
}

void vfsDoMounts() {
  vfsMount("/", "", "tmp");

  vfsMkdir("/", "dev", 0);

  vfsMount("/dev", "", "dev");
}

/**
 * testing function
 */
void vfsTreeIterate(FsNode* current, int depth) {
  if (current == 0) {
    return;
  }

  char buffer[256];
  struct linux_dirent64* dirent = (struct linux_dirent64*)&buffer;

  u64 pos = 0;
  while (current->ops->readdir(current, pos, dirent) == 0) {
    for (int i = 0; i < depth; i++) {
      printf(" ");
    }
    printf("> %s\n", dirent->d_name);

    if (dirent->d_type == TYPE_DIR) {
      vfsTreeIterate(vfsLook(current, dirent->d_name), depth + 1);
    }
    pos++;
  }
}

void vfsMountInitializer(void* buf, size_t size) {
  UNUSED(size);

  FsMnt* mnt = (FsMnt*)buf;

  llInitHead(&mnt->head);
  llInitHead(&mnt->nodes);
}

void vfsNodeInitializer(void* buf, size_t size) {
  UNUSED(size);

  FsNode* node = (FsNode*)buf;

  llInitHead(&node->head);
}

void vfsInit() {
  slabInitCache(&nodeCache, "vfs nodes", sizeof(FsNode), vfsNodeInitializer);
  slabInitCache(&mntCache, "vfs mounts", sizeof(FsMnt), vfsMountInitializer);

  llInitHead(&mnts);

  root = slabAlloc(&nodeCache);

  tmpfsInit();

  vfsDoMounts();
}