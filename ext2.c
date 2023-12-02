#include "ext2.h"

#define DRIVE 0 // We are using drive 0, the harddisk
#define BYTE_SIZE 8
#define BLOCK_SIZE 1024
superblock_t* sb;
group_descriptor_t* gd;

superblock_t* read_superblock(){
  superblock_t* superBlock = malloc(sizeof(superblock_t));
  ide_read(0, sizeof(superblock_t), superBlock);
	return superBlock;
}

group_descriptor_t* read_group_descriptor()
{
  group_descriptor_t* group_descriptor = malloc(sizeof(group_descriptor_t));
  ide_read(BLOCK_SIZE, sizeof(group_descriptor_t), group_descriptor);
  return group_descriptor;
}

uint32 find_free_bit(char* bitmap, uint32 size)
{
  for(uint32 byte_index = 0; byte_index < size; byte_index++)
  {
    for(uint32 bit_index = 0; bit_index < BYTE_SIZE; bit_index++)
    {
      if(!((bitmap)[byte_index] & (1 << bit_index)))
      {
        return byte_index * 8 + bit_index;
      }
    }
  }
}

void mark_bit(uint32 address, char* bitmap, uint8 state)
{
  uint32 byte_pos = address / BYTE_SIZE;
  uint8 bit_pos = address % BYTE_SIZE;
  if(state)
  {
    bitmap[byte_pos] |= (1 << bit_pos);
  }
  else {
    bitmap[byte_pos] &= ~(1 << bit_pos);
  }
}

uint32 create_inode(inode_t* inode_data)
{
  uint32 bitmap_length = sb->inodesCount / BYTE_SIZE;
  uint32 inode_bitmap = (uint32)malloc(bitmap_length);
  gd->inodeBitmap = 3 * BLOCK_SIZE;

  ide_read(gd->inodeBitmap, bitmap_length, inode_bitmap);
  uint32 free_bit_addr = find_free_bit(inode_bitmap, bitmap_length);

  mark_bit(free_bit_addr, inode_bitmap, 1);
  ide_write(gd->inodeBitmap, bitmap_length, inode_bitmap);

  gd->inodeTable = 4 * BLOCK_SIZE;
  ide_write(gd->inodeTable + free_bit_addr * sizeof(inode_t), sizeof(inode_t), inode_data);

  return free_bit_addr;
}

void ext2_init(){
	sb = read_superblock();
  gd = read_group_descriptor();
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
  superBlock->state = 0;
  superBlock->blockGroupNum = 1;
  ide_write(0,sizeof(superblock_t), superBlock);

  group_descriptor_t* groupDescriptor = malloc(sizeof(group_descriptor_t));
  groupDescriptor->blockBitmap = 2 * BLOCK_SIZE;
  groupDescriptor->inodeBitmap = 3 * BLOCK_SIZE;
  groupDescriptor->inodeTable = 4 * BLOCK_SIZE;
  groupDescriptor->freeBlocksCount = 8192;
  groupDescriptor->freeInodesCount = 184;
  groupDescriptor->usedDirsCount = 0;
  groupDescriptor->pad[7];
  ide_write(BLOCK_SIZE, sizeof(group_descriptor_t), groupDescriptor);

  uint32 initial_block_bitmap = (1 << ((sizeof(inode_t) * superBlock->inodesCount) / BLOCK_SIZE + 4)) - 1; // the first 4 blocks are taken by the superblock, block_group_descriptor and the bitmaps. the taken blocks that are calculated here are the inode table blocks
  ide_write(groupDescriptor->blockBitmap, sizeof(uint32), &initial_block_bitmap);

  inode_t* root_folder_inode = malloc(sizeof(inode_t));
  root_folder_inode->mode = 0xdb20; // a folder that everyone can read/write
  root_folder_inode->user_id = 0;
  root_folder_inode->size = 0;
  // We need some way of managing "time"
  root_folder_inode->atime = 0;
  root_folder_inode->ctime = 0;
  root_folder_inode->mtime = 0;
  root_folder_inode->dtime = 0;
  root_folder_inode->gid = 0;
  root_folder_inode->hard_links = 1;
  root_folder_inode->flags = 0;

  // for the create_inode function - probably needs a better solution
  gd = groupDescriptor; 
  sb = superBlock;
  create_inode(root_folder_inode);

  free(root_folder_inode);
  free(groupDescriptor);
  free(superBlock);
}

uint32 getInodeData(inode_t inode)
{
  uint32 size = inode.size;
  uint32 data = malloc(size);
  if (data == NULL) {
    printf("Error in readig inode!\n");
    return NULL;
  }
  uint32 currentDataPtr = data;
  for (int i = 0; i < AMOUNT_OF_DATA_BLOCKS; ++i) {
    if (inode.direct_block_pointers[i] != 0) {
      ide_read(inode.direct_block_pointers[i] * BLOCK_SIZE, size < BLOCK_SIZE ? size : BLOCK_SIZE , currentDataPtr);
      currentDataPtr += BLOCK_SIZE;
      size -= BLOCK_SIZE;
    }
  }
  if (inode.single_indirect_block_pointer != 0) {
    for (int i = 0; i < AMOUNT_OF_DATA_BLOCKS; ++i) {
      if (inode.single_indirect_block_pointer[i] != 0) {
        ide_read(inode.single_indirect_block_pointer[i] * BLOCK_SIZE, size < BLOCK_SIZE ? size : BLOCK_SIZE , currentDataPtr);
        currentDataPtr += BLOCK_SIZE;
        size -= BLOCK_SIZE;
      }
    }
  }
  if (inode.double_indirect_block_pointer != 0) {
    for (int i = 0; i < AMOUNT_OF_DATA_BLOCKS; ++i) {
      for (int j = 0; j < AMOUNT_OF_DATA_BLOCKS; ++j) {
        if (inode.double_indirect_block_pointer[i][j] != 0) {
          ide_read(inode.double_indirect_block_pointer[i][j] * BLOCK_SIZE, size < BLOCK_SIZE ? size : BLOCK_SIZE , currentDataPtr);
          currentDataPtr += BLOCK_SIZE;
          size -= BLOCK_SIZE;
        }
      }
    }
  }
  if (inode.triple_indirect_block_pointer != 0) {
    for (int i = 0; i < AMOUNT_OF_DATA_BLOCKS; ++i) {
      for (int j = 0; j < AMOUNT_OF_DATA_BLOCKS; ++j) {
        for (int k = 0; k < AMOUNT_OF_DATA_BLOCKS; ++k) {
          if (inode.triple_indirect_block_pointer[i][j][k] != 0) {
            ide_read(inode.triple_indirect_block_pointer[i][j][k] * BLOCK_SIZE, BLOCK_SIZE, currentDataPtr);
            currentDataPtr += BLOCK_SIZE;
            size -= BLOCK_SIZE;
          }
        }
      }
    }
  }
  return data;
}