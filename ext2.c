#include "ext2.h"

#define DRIVE 0 // We are using drive 0, the harddisk

superblock* read_superblock(){
    uint32* superblock = malloc(sizeof(*superblock));
	ide_read_sectors(DRIVE, 1, 2, *superblock);      
	return superblock;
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
		//panic("Filesystem is Not EXT2!\n"); LOL 
        printf("Error! Filesystem is NOT EXT2!\n");
	}
	else {
		printf("Filesystem is EXT2!\n");
	}
}

void ext2_firstInit()
{
  superblock* superblock = malloc(sizeof(*superblock));
  superblock->inodesCount = 184;
  superblock->blocksCount = 8192;
  superblock->rBlocksCount = 72;
  superblock->freeBlocksCount = 8192;
  superblock->freeInodesCount = 184;
  superblock->firstDataBlock = 0;
  superblock->blockSize = 1024;
  superblock->fragmentSize = 1024;
  superblock->blocksPerGroup = 8192;
  superblock->fragsPerGroup = 0;
  superblock->inodesPerGroup = 184;
  superblock->magic = 0xEF53;
  superblock->state;
  superblock->blockGroupNum = 1;
  ide_write_sectors(DRIVE, 1, 2, (uint32*)superblock);
  free(superblock);
  group_descriptor* groupDescriptor = malloc(sizeof(*groupDescriptor));
  groupDescriptor->blockBitmap;
  groupDescriptor->inodeBitmap;
  groupDescriptor->inodeTable;
  groupDescriptor->freeBlocksCount = 0;
  groupDescriptor->freeInodesCount = 8192;
  groupDescriptor->usedDirsCount = 0;
  groupDescriptor->pad[7];
  ide_write_sectors(DRIVE, 1, 3, (uint32*)groupDescriptor);
  free(groupDescriptor);
}