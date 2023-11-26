#include "ext2.h"

#define DRIVE 0 // We are using drive 0, the harddisk
superblock* sb;

superblock* read_superblock(){
  superblock* superBlock = malloc(sizeof(superblock));
  ide_read(0, sizeof(superblock), superBlock);
	return superBlock;
}

group_descriptor* parseGroupDescriptor(uint32 block_group) {
	sb = read_superblock();
	group_descriptor* groupDescriptor = malloc(sizeof(*groupDescriptor)); 
	uint32 blk_group_start_block = (block_group - 1) * sb->blocksPerGroup + 1;
	ide_read_sectors(DRIVE, 1, blk_group_start_block + 3, *(uint32*)groupDescriptor);
	return groupDescriptor;
}

void ext2_init(){
	sb = read_superblock();
	if(sb->magic != 0xEF53){
    printf("Error! Filesystem is NOT EXT2!\n");
	}
	else {
		printf("Filesystem is EXT2!\n");
	}
}

void ext2_firstInit()
{
  superblock* superBlock = malloc(sizeof(superblock));
  superBlock->inodesCount = 184;
  superBlock->blocksCount = 8192;
  superBlock->rBlocksCount = 72;
  superBlock->freeBlocksCount = 8192;
  superBlock->freeInodesCount = 184;
  superBlock->firstDataBlock = 0;
  superBlock->blockSize = 1024;
  superBlock->fragmentSize = 1024;
  superBlock->blocksPerGroup = 8192;
  superBlock->fragsPerGroup = 0;
  superBlock->inodesPerGroup = 184;
  superBlock->magic = 0xEF53;
  superBlock->state;
  superBlock->blockGroupNum = 1;
  ide_write(0,sizeof(superblock), superBlock);
  free(superBlock);

  group_descriptor* groupDescriptor = malloc(sizeof(group_descriptor));
  groupDescriptor->blockBitmap;
  groupDescriptor->inodeBitmap;
  groupDescriptor->inodeTable;
  groupDescriptor->freeBlocksCount = 0;
  groupDescriptor->freeInodesCount = 8192;
  groupDescriptor->usedDirsCount = 0;
  groupDescriptor->pad[7];
  ide_write(1024, sizeof(group_descriptor), groupDescriptor);
  free(groupDescriptor);
}