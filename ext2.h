#ifndef INCLUDE_EXT2_H
#define INCLUDE_EXT2_H

#pragma once
#include "types.h"
#include "heap.h"
#include "string.h"
#include "ide.h"
#include "user_interface.h"

#define INODE_SIZE 256

typedef struct inode {
  uint16 mode;
  uint16 user_id;
  uint32 size;
  uint32 atime;
  uint32 ctime;
  uint32 mtime;
  uint32 dtime;
  uint16 gid;
  uint16 hard_links;
  uint32 blocksCount;
  uint32 flags;
  uint32 direct_block_pointers[12];
  uint32 single_indirect_block_pointer;
  uint32 double_indirect_block_pointer;
  uint32 triple_indirect_block_pointer;
} __attribute__((packed)) inode_t;

typedef struct superblock {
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
} __attribute__((packed))__ superblock_t;

typedef struct {
  uint32 blockBitmap;
  uint32 inodeBitmap;
  uint32 inodeTable;
  uint16 freeBlocksCount;
  uint16 freeInodesCount;
  uint16 usedDirsCount;
  uint16 pad[7];
}__attribute__((packed))__ group_descriptor_t;

extern superblock* sb;
superblock_t* readSuperblock();
group_descriptor_t* parseGroupDescriptor(uint32 block_group);
uint8 find_free_bit(uint32 address, uint32 bitmap, uint32 size); 
uint8 mark_bit(uint32 address, uint32 bitmap, uint32 size, uint8 state); // state is either 0 or 1 
void ext2_init();

void ext2_firstInit();

#endif /* INCLUDE_EXT2_H */