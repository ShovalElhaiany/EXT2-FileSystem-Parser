#define _GNU_SOURCE
#define SUPERBLOCK_OFFSET 1024

#include <unistd.h>   /* pread, close */
#include <string.h>   /* strlen, strcmp, strdup, strtok, memcpy */
#include <fcntl.h>    /* open, O_RDWR */
#include <stdlib.h>   /* malloc, free */
#include <stdint.h>   /* u_int32_t */
#include <sys/stat.h> /* !S_ISDIR */
#include <stdio.h>    /* sprintf */
#include <math.h>     /* pow */
#include "ext2.h"

/* ext2 definition */
struct ext2
{
	int file_desc;                       /* Raw device file descriptor */
	struct ext2_super_block super_block; /* On-disk superblock */
	struct ext2_group_desc* groups;      /* Block group descriptors */
	uint32_t block_size;                 /* Computed block size */
	uint32_t inodes_per_group;           /* From superblock */
	uint32_t num_groups;                 /* Calculated from block counts */
};

/* ======================== HELPER FUNCS SIGNATURES ======================== */

extern int EXT2ReadInode(const ext2_t* file_sys, int inode_num,
                         struct ext2_inode* inode);
static int FindDirEntry(const ext2_t* file_sys, int dir_ino, const char* name);
static int DecimalToOctal(int decimal_num);
static int OctalToDecimal(int octal_num);
static int EXT2WriteInode(ext2_t* file_sys, int inode_num,
                          const struct ext2_inode* inode);

/* ================================== OPEN ================================== */

/* Open and parse superblock + group descriptors */
ext2_t* EXT2OpenFS(const char* device)
{
	size_t group_desc_size = 0;
	off_t group_desc_offset = 0;

	/* Allocate filesystem struct */
	ext2_t* file_sys = malloc(sizeof(ext2_t));
	if (!file_sys)
		return NULL;

	/* Open the block device or image */
	file_sys->file_desc = open(device, O_RDWR);
	if (file_sys->file_desc < 0)
	{
		free(file_sys);
		return NULL;
	}

	/* Read superblock */
	if (pread(file_sys->file_desc, &file_sys->super_block,
	          sizeof(file_sys->super_block),
	          SUPERBLOCK_OFFSET) != sizeof(file_sys->super_block))
	{
		close(file_sys->file_desc);
		free(file_sys);
		return NULL;
	}

	/* Compute parameters from superblock */
	file_sys->block_size = EXT2_BLOCK_SIZE(&file_sys->super_block);
	file_sys->inodes_per_group = file_sys->super_block.s_inodes_per_group;
	file_sys->num_groups = (file_sys->super_block.s_blocks_count +
	                        file_sys->super_block.s_blocks_per_group - 1) /
	                       file_sys->super_block.s_blocks_per_group;

	/* Allocate array for group descriptors */
	file_sys->groups = malloc(sizeof(*file_sys->groups) * file_sys->num_groups);
	if (!file_sys->groups)
	{
		close(file_sys->file_desc);
		free(file_sys);
		return NULL;
	}

	/* Compute where the group descriptor table lives:
	 *   - if block_size == 1KiB, it starts at block #2 (offset = 2*1024)
	 *   - otherwise it starts at block #1 (offset = block_size)
	 */
	group_desc_size = sizeof(*file_sys->groups) * file_sys->num_groups;
	if (file_sys->block_size == 1024)
		group_desc_offset = 2 * file_sys->block_size;
	else
		group_desc_offset = file_sys->block_size;

	/* Read the group descriptors */
	if (pread(file_sys->file_desc, file_sys->groups, group_desc_size,
	          group_desc_offset) != (ssize_t) group_desc_size)
	{
		free(file_sys->groups);
		close(file_sys->file_desc);
		free(file_sys);
		return NULL;
	}

	return file_sys;
}

/* ================================= CLOSE ================================= */

/* Clean up */
int EXT2CloseFS(ext2_t* file_sys)
{
	if (!file_sys)
		return -1;
	close(file_sys->file_desc);
	free(file_sys->groups);
	free(file_sys);
	return 0;
}

/* ============================= GET FILE SIZE ============================= */

/* Get size of a file by reading its inode */
int EXT2GetFileSize(const ext2_t* file_sys, const int inode_num)
{
	struct ext2_inode inode;

	if (!file_sys || inode_num <= 0)
		return -1;

	if (EXT2ReadInode(file_sys, inode_num, &inode) < 0)
		return -1;
	return inode.i_size;
}

/* ============================= GET FILE INODE ============================= */

/*
 * Split the given path into components and resolve each component
 * by repeatedly calling FindDirEntry.
 */
int EXT2GetFileInode(ext2_t* file_sys, const char* path)
{

	char* tmp = NULL;
	char* token = NULL;
	int current_ino = 0;

	/* Validate input: path must start with '/' */
	if (!file_sys || !path || path[0] != '/')
		return -1;

	current_ino = EXT2_ROOT_INO;
	/* Duplicate the path without the leading slash */
	tmp = strdup(path + 1);
	if (!tmp)
		return -1;

	/* Split the path by '/' and resolve each component */
	for (token = strtok(tmp, "/"); token; token = strtok(NULL, "/"))
	{
		current_ino = FindDirEntry(file_sys, current_ino, token);
		if (current_ino <= 0)
		{
			free(tmp);
			return -1;
		}
	}

	free(tmp);
	return current_ino;
}

/* =============================== READ BYTES =============================== */

/* Read up to bytes_to_read from the file's direct blocks */
void* EXT2ReadBytes(const ext2_t* file_sys, int inode_num, void* buffer,
                    size_t bytes_to_read)
{
	int i = 0;
	off_t off = 0;
	size_t total = 0;
	struct ext2_inode inode;

	if (!file_sys || !buffer || inode_num <= 0)
		return NULL;

	if (EXT2ReadInode(file_sys, inode_num, &inode) < 0)
		return NULL;

	for (i = 0; i < EXT2_NDIR_BLOCKS && bytes_to_read > 0; i++)
	{
		size_t chunk = bytes_to_read < file_sys->block_size
		                   ? bytes_to_read
		                   : file_sys->block_size;
		uint32_t blk = inode.i_block[i];
		if (!blk)
			break;
		off = (off_t) blk * file_sys->block_size;
		if (pread(file_sys->file_desc, (char*) buffer + total, chunk, off) !=
		    (ssize_t) chunk)
			return NULL;
		total += chunk;
		bytes_to_read -= chunk;
	}
	return buffer;
}

int EXT2Chmod(ext2_t* file_sys, int inode_num, size_t new_mode)
{
	int file_type = 0;
	struct ext2_inode inode;

	if (!file_sys || inode_num <= 0 ||
	    (uint32_t) inode_num > file_sys->super_block.s_inodes_count)
		return -1;

	if (EXT2ReadInode(file_sys, inode_num, &inode) < 0)
		return -1;

	file_type = DecimalToOctal(inode.i_mode) / 10000;
	inode.i_mode = OctalToDecimal(file_type * 10000 + new_mode);
	EXT2WriteInode(file_sys, inode_num, &inode);
	return 0;
}

/* ============================== HELPER FUNC ============================== */

/* Helper: read an inode from disk into `inode` */
extern int EXT2ReadInode(const ext2_t* file_sys, int inode_num,
                         struct ext2_inode* inode)
{
	off_t offset = 0;
	uint32_t idx = 0;
	uint32_t group = 0;
	uint32_t index = 0;
	uint32_t inode_size = 0;
	uint32_t table_block = 0;

	if (!file_sys || inode_num <= 0 ||
	    (uint32_t) inode_num > file_sys->super_block.s_inodes_count)
		return -1;
	/* Figure out group and index */
	idx = inode_num - 1;
	group = idx / file_sys->inodes_per_group;
	index = idx % file_sys->inodes_per_group;
	/* Inode size (handles old vs dynamic formats) */
	inode_size = EXT2_INODE_SIZE(&file_sys->super_block);
	/* Locate the inode table */
	table_block = file_sys->groups[group].bg_inode_table;
	offset = (off_t) table_block * file_sys->block_size + index * inode_size;
	if (pread(file_sys->file_desc, inode, sizeof(*inode), offset) !=
	    sizeof(*inode))
		return -1;
	return 0;
}

/*
 * Helper: Locate an entry named 'name' in directory 'dir_ino'
 * and return its inode number, or -1 on failure.
 */
static int FindDirEntry(const ext2_t* file_sys, int dir_ino, const char* name)
{
	int i = 0;
	int found_ino = 0;
	uint32_t blk = 0;
	uint32_t offset = 0;
	void* buf = NULL;
	struct ext2_inode dir_inode;

	/* Read the directory inode and verify it is a directory */
	if (EXT2ReadInode(file_sys, dir_ino, &dir_inode) < 0 ||
	    !S_ISDIR(dir_inode.i_mode))
		return -1;

	/* Iterate over each direct block of the directory */
	for (i = 0; i < EXT2_NDIR_BLOCKS && dir_inode.i_block[i]; i++)
	{
		blk = dir_inode.i_block[i];
		buf = malloc(file_sys->block_size);
		if (!buf)
			return -1;
		/* Read the block into memory */
		if (pread(file_sys->file_desc, buf, file_sys->block_size,
		          (off_t) blk * file_sys->block_size) != file_sys->block_size)
		{
			free(buf);
			return -1;
		}

		/* Scan through the block for the desired directory entry */
		offset = 0;
		while (offset < file_sys->block_size)
		{
			struct ext2_dir_entry_2* de =
			    (struct ext2_dir_entry_2*) ((char*) buf + offset);
			if (de->inode && de->name_len == strlen(name) &&
			    memcmp(de->name, name, de->name_len) == 0)
			{
				found_ino = de->inode;
				free(buf);
				return found_ino;
			}
			offset += de->rec_len;
		}
		free(buf);
	}
	return -1;
}

/* Helper: Function to convert a decimal number to octal */
static int DecimalToOctal(int decimal_num)
{
	int octal_num = 0;
	int i = 1;

	while (decimal_num != 0)
	{
		int remainder = decimal_num % 8;
		octal_num += remainder * i;
		decimal_num /= 8;
		i *= 10;
	}
	return octal_num;
}

/* Helper: convert an octal number to decimal */
static int OctalToDecimal(int octal_num)
{
	int decimal_num = 0;
	int i = 0;

	while (octal_num != 0)
	{
		int digit = octal_num % 10;
		decimal_num += digit * pow(8, i);
		octal_num /= 10;
		i++;
	}
	return decimal_num;
}

/* Helper: write an inode from disk into `inode` */
static int EXT2WriteInode(ext2_t* file_sys, int inode_num,
                          const struct ext2_inode* inode)
{
	off_t offset = 0;
	uint32_t idx = 0;
	uint32_t group = 0;
	uint32_t index = 0;
	uint32_t inode_size = 0;
	uint32_t table_block = 0;

	if (!file_sys || !inode || inode_num <= 0 ||
	    (uint32_t) inode_num > file_sys->super_block.s_inodes_count)
		return -1;

	idx = inode_num - 1;
	group = idx / file_sys->inodes_per_group;
	index = idx % file_sys->inodes_per_group;

	inode_size = EXT2_INODE_SIZE(&file_sys->super_block);
	table_block = file_sys->groups[group].bg_inode_table;

	offset = (off_t) table_block * file_sys->block_size + index * inode_size;

	if (pwrite(file_sys->file_desc, inode, sizeof(struct ext2_inode), offset) !=
	    sizeof(struct ext2_inode))
		return -1;

	return 0;
}
