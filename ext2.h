#ifndef INCLUDE_EXT2_H
#define INCLUDE_EXT2_H

#pragma once
#include "types.h"
#include "heap.h"
#include "string.h"
#include "ide.h"
#include "user_interface.h"

#define INODE_SIZE 256

typedef struct {
  uint16 mode;
  uint16 uid;
  uint32 size;
  uint32 atime;
  uint32 ctime;
  uint32 mtime;
  uint32 dtime;
  uint16 gid;
  uint16 linksCount;
  uint32 blocksCount;
  uint32 flags;
}__attribute__((packed))__ inode;

typedef struct {
  uint32 inodesCount;
  uint32 blocksCount;
  uint32 rBlocksCount;
  uint32 freeBlocksCount;
  uint32 freeInodesCount;
  uint32 firstDataBlock;
  uint8 blockSize;
  uint8 fragmentSize;
  uint32 blocksPerGroup;
  uint32 fragsPerGroup;
  uint32 inodesPerGroup;
  uint16 magic;
  uint16 state;
  uint16 blockGroupNum;
}__attribute__((packed))__ superblock;

typedef struct {
  uint32 blockBitmap;
  uint32 inodeBitmap;
  uint32 inodeTable;
  uint16 freeBlocksCount;
  uint16 freeInodesCount;
  uint16 usedDirsCount;
  uint16 pad[7];
}__attribute__((packed))__ group_descriptor;

extern superblock* sb;
superblock* readSuperblock();
group_descriptor* parseGroupDescriptor(uint32 block_group);
void ext2_init();

void ext2_firstInit();

#endif /* INCLUDE_EXT2_H */