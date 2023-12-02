#include "ext2.h"

#define DRIVE 0 // We are using drive 0, the harddisk
#define BYTE_SIZE 8
superblock_t* sb;

superblock_t* read_superblock(){
  superblock_t* superBlock = malloc(sizeof(superblock_t));
  ide_read(0, sizeof(superblock_t), superBlock);
	return superBlock;
}

group_descriptor_t* parseGroupDescriptor(uint32 block_group) {
	sb = read_superblock();
	group_descriptor_t* groupDescriptor = malloc(sizeof(*groupDescriptor)); 
	uint32 blk_group_start_block = (block_group - 1) * sb->blocksPerGroup + 1;
	ide_read_sectors(DRIVE, 1, blk_group_start_block + 3, *(uint32*)groupDescriptor);
	return groupDescriptor;
}

uint32 find_free_bit(uint32 bitmap, uint32 size)
{
  for(int byte_index = 0; byte_index < size; byte_index++)
  {
    for(int bit_index = 0; bit_index < BYTE_SIZE; bit_index++)
    {
      if(!((bitmap)[byte_index] & (1 << bit_index)))
      {
        return byte_index * 8 + bit_index;
      }
    }
  }
}

void mark_bit(uint32 address, uint32 bitmap, uint32 size, uint8 state)
{
  uint32 byte_pos = address / BYTE_SIZE;
  uint8 bit_pos = number % BYTE_SIZE;
  if(state)
  {
    bitmap[byte_pos] |= (1 << bit_pos);
  }
  else {
    bitmap[byte_pos] &= ~(1 << bit_pos);
  }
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
  superblock_t* superBlock = malloc(sizeof(superblock_t));
  superBlock->inodesCount = 184;
  superBlock->blocksCount = 8192;
  superBlock->rBlocksCount = 72;
  superBlock->freeBlocksCount = 8192;
  superBlock->freeInodesCount = 184;
  superBlock->firstDataBlock = 0;
  superBlock->blockSize = 0;
  superBlock->fragmentSize = 0;
  superBlock->blocksPerGroup = 8192;
  superBlock->fragsPerGroup = 0;
  superBlock->inodesPerGroup = 184;
  superBlock->magic = 0xEF53;
  superBlock->state;
  superBlock->blockGroupNum = 1;
  ide_write(0,sizeof(superblock_t), superBlock);
  free(superBlock);

  group_descriptor_t* groupDescriptor = malloc(sizeof(group_descriptor_t));
  groupDescriptor->blockBitmap;
  groupDescriptor->inodeBitmap;
  groupDescriptor->inodeTable;
  groupDescriptor->freeBlocksCount = 0;
  groupDescriptor->freeInodesCount = 8192;
  groupDescriptor->usedDirsCount = 0;
  groupDescriptor->pad[7];
  ide_write(1024, sizeof(group_descriptor_t), groupDescriptor);
  free(groupDescriptor);
}