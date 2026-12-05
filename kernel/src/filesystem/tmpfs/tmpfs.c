#include <assert.h>
#include <log.h>
#include <paging.h>
#include <pmm.h>
#include <slab.h>
#include <string.h>
#include <tmpfs.h>
#include <vmm.h>

#define DEBUG(fmt, ...) dprintf("tmpfs", fmt, __VA_ARGS__)

#define GET_TMPFS_NODE(node) (TmpfsNode*)(node)->fsData

static SlabCache tmpfsNodeCache;
static FsHandler tmpfsHandler = {.read = tmpfsRead,
                                 .write = tmpfsWrite,
                                 .create = tmpfsCreate,
                                 .lookup = tmpfsLookup,
                                 .mkdir = tmpfsMkdir,
                                 .readdir = tmpfsReaddir};

FsNode* tmpfsAllocNode(FsMnt* mnt, int type) {
  FsNode* node = vfsAllocNode(mnt);

  node->ops = &tmpfsHandler;
  node->type = type;

  TmpfsNode* tmpfsNode = slabAlloc(&tmpfsNodeCache);

  if (type == TYPE_DIR) {
    hashmapInit(&tmpfsNode->children);
  }

  node->fsData = tmpfsNode;

  // DEBUG("new node for %s type %d\n", mnt->path, type);

  return node;
}

int tmpfsAddChild(FsNode* n, FsNode* child, char* name) {
  if (n->type != TYPE_DIR) {
    return -1;
  }

  TmpfsNode* tmpfsNode = GET_TMPFS_NODE(n);

  hashmapPut(&tmpfsNode->children, name, child);

  return 0;
}

int tmpfsRead(FsNode* n, u64 pos, void* buf, size_t size) {
  if (n->type == TYPE_DIR) {
    return -1;
  }

  if ((pos + size) >= n->size) {
    return -1;
  }

  TmpfsNode* node = GET_TMPFS_NODE(n);

  char* buffer = (char*)buf;
  memcpy(buffer, node->data + pos, size);

  return 0;
}

int tmpfsWrite(FsNode* n, u64 pos, void* buf, size_t size) {
  if (n->type == TYPE_DIR) {
    return -1;
  }

  TmpfsNode* node = GET_TMPFS_NODE(n);

  if ((pos + size) >= n->size) {
    /**
     * reallocate the file's data
     */

    size_t newSize = pos + size + 1;
    size_t pages = DIV_ROUND_UP(newSize, PAGE_SIZE);

    u8* data = TO_HHDM(pmmAlloc(pages));
    memset(data, 0, PAGE_SIZE * pages);

    if (node->data != 0) {
      memcpy(data, node->data, n->size);
      pmmFree(FROM_HHDM(node->data), DIV_ROUND_UP(n->size, PAGE_SIZE));
    }

    n->size = newSize;
    node->data = data;

    // DEBUG("resized node %llx newSize %lld data %llx\n", n, newSize, data);

    /**
     * retry the write
     */

    return tmpfsWrite(n, pos, buf, size);
  } else {
    char* buffer = (char*)buf;
    memcpy(node->data + pos, buffer, size);
  }

  return 0;
}

int tmpfsReaddir(FsNode* n, u64 pos, struct linux_dirent64* buf) {
  if (n->type != TYPE_DIR) {
    return -1;
  }

  TmpfsNode* tmpfsNode = GET_TMPFS_NODE(n);

  char* name = hashmapGetItem(&tmpfsNode->children, pos);
  if (name == 0) {
    return -1;
  }

  FsNode* child = hashmapGet(&tmpfsNode->children, name);

  buf->d_ino = 0;
  strcpy(buf->d_name, name);
  buf->d_off = 0;
  buf->d_reclen = sizeof(struct linux_dirent64) + strlen(name) + 1;
  buf->d_type = child->type;

  return 0;
}

int tmpfsCreate(FsNode* n, char* name, FsNode** out) {
  if (n->type != TYPE_DIR) {
    return -1;
  }

  FsNode* node = tmpfsAllocNode(n->mnt, TYPE_FILE);
  if (out != 0) {
    *out = node;
  }
  return tmpfsAddChild(n, node, name);
}

int tmpfsMkdir(FsNode* n, char* name, FsNode** out) {
  if (n->type != TYPE_DIR) {
    return -1;
  }

  FsNode* node = tmpfsAllocNode(n->mnt, TYPE_DIR);
  if (out != 0) {
    *out = node;
  }
  return tmpfsAddChild(n, node, name);
}

FsNode* tmpfsLookup(FsNode* n, char* name) {
  if (n->type != TYPE_DIR) {
    return 0;
  }

  TmpfsNode* tmpfsNode = GET_TMPFS_NODE(n);

  return hashmapGet(&tmpfsNode->children, name);
}

void tmpfsMount(FsMnt* mnt) {
  mnt->root = tmpfsAllocNode(mnt, TYPE_DIR);

  DEBUG("new mnt %s\n", mnt->path);
}

void tmpfsInit() {
  slabInitCache(&tmpfsNodeCache, "tmpfs nodes", sizeof(TmpfsNode), 0);
}