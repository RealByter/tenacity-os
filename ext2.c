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

inode_t read_inode(uint32_t inode_number) {
  inode_t result;
  ide_read(gd->inodeTable + inode_number * sizeof(inode_t), sizeof(inode_t), &inode);
  return inode;
}

void write_inode(uint32_t inode_number, const inode_t* inode) {
  ide_write(gd->inodeTable + inode_number * sizeof(inode_t), sizeof(inode_t), inode);
  return inode;
}

uint32 create_folder_inode(const char* folder_name)
{
  inode_t* folder_inode = malloc(sizeof(inode_t));
  folder_inode->mode = 0xdb20; // a folder that everyone can read/write
  folder_inode->user_id = 0;
  folder_inode->size = 0;
  // We need some way of managing "time"
  folder_inode->atime = 0;
  folder_inode->ctime = 0;
  folder_inode->mtime = 0;
  folder_inode->dtime = 0;
  folder_inode->gid = 0;
  folder_inode->hard_links = 1;
  folder_inode->flags = 0;

  uint32 inode_number = create_inode(folder_inode);
  free(folder_inode);

  dirent_t directory_entry;
  directory_entry.inode = inode_number; // The inode number of the new directory
  directory_entry.entry_size = sizeof(dirent_t) + strlen(folder_name);
  directory_entry.name_len = strlen(folder_name);
  directory_entry.type = EXT2_FT_DIR;  // Assuming a directory entry type
  strcpy(directory_entry.name, folder_name);

  // Append the new directory entry to the parent directory's data blocks
  uint32 parent_inode_number = get_parent_inode_number(); // Implement this function to get the parent inode number
  inode_t parent_inode = read_inode(parent_inode_number);

  append_data_to_inode(parent_inode, (uint8*)&directory_entry, directory_entry.entry_size);
  parent_inode.size += directory_entry.entry_size;
  write_inode(parent_inode_number, parent_inode);
 
  if(folder_name != "\\"){
    dirent_t current_entry;
    current_entry.inode = inode_number;
    current_entry.entry_size = sizeof(dirent_t) + 1;
    current_entry.name_len = 1;
    current_entry.type = EXT2_FT_DIR;
    strcpy(current_entry.name, ".");
  }

  dirent_t parent_entry;
  parent_entry.inode = parent_inode_number;
  parent_entry.entry_size = sizeof(dirent_t) + 2;  // 2 for ".." and the null terminator
  parent_entry.name_len = 2;
  parent_entry.type = EXT2_FT_DIR;
  strcpy(parent_entry.name, "..");

  return inode_number;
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

 // the first 4 blocks are taken by the superblock, block_group_descriptor and the bitmaps. the taken blocks that are calculated here are the inode table blocks
  uint32 initial_block_bitmap = (1 << ((sizeof(inode_t) * superBlock->inodesCount) / BLOCK_SIZE + 4)) - 1;
  ide_write(groupDescriptor->blockBitmap, sizeof(uint32), &initial_block_bitmap);

  // for the create_inode function - probably needs a better solution
  gd = groupDescriptor; 
  sb = superBlock;
  create_folder_inode("\\");

  free(groupDescriptor);
  free(superBlock);
}

uint32 getInodeData(inode_t inode)
{
  uint32 size = inode.size;
  uint32 data = malloc(size + size % BLOCK_SIZE);
  if (data == NULL) {
    printf("Error in readig inode!\n");
    return NULL;
  }
  uint32 currentDataPtr = data;
  for (int i = 0; size > 0 && i < AMOUNT_OF_DATA_BLOCKS; ++i) {
    if (inode.direct_block_pointers[i] != 0) {
      ide_read(inode.direct_block_pointers[i] * BLOCK_SIZE, BLOCK_SIZE, currentDataPtr);
      currentDataPtr += BLOCK_SIZE;
      size -= BLOCK_SIZE;
    }
  }
  if (inode.single_indirect_block_pointer != 0) {
    uint32* blockData = malloc(BLOCK_SIZE);
    ide_read(inode.single_indirect_block_pointer * BLOCK_SIZE, BLOCK_SIZE, blockData);
    for (int i = 0; size > 0 && i < BLOCK_SIZE / sizeof(uint32); ++i) {
      if (blockData[i] != NULL) {
        ide_read(blockData[i] * BLOCK_SIZE, BLOCK_SIZE, currentDataPtr);
        currentDataPtr += BLOCK_SIZE;
        size -= BLOCK_SIZE;
      }
    }
    free(blockData);
  }
  return data;
}