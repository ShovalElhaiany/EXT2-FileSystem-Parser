#ifndef __EXT2_H__
#define __EXT2_H__

#include "linux_ext2_fs.h"
#include <stddef.h> /* size_t */

typedef struct ext2 ext2_t;

/*
Description: Opens the file system located at the given device path in RAW
format. Return value: A pointer to the opened file system on success, or NULL on
failure. Arguments: device - The path of the device.
*/
ext2_t* EXT2OpenFS(const char* device);

/*
Description: Closes the given file system.
Return value: 0 on success, or -1 on failure.
Arguments:
    file_sys - The file system to close.
*/
int EXT2CloseFS(ext2_t* file_sys);

/*
Description: Retrieves the inode number of the file located at the given path in
the specified file system. Return value: The inode number of the file on
success, or -1 on failure. Arguments: file_sys - The file system to search for
the file. path - The path of the file to find. format:"/xx/xx/xx".
*/
int EXT2GetFileInode(ext2_t* file_sys, const char* path);

/*
Description: Reads the specified number of bytes from the file with the given
inode number in the specified file system. Return value: A pointer to the buffer
containing the file contents on success, or NULL on failure. Arguments: file_sys
- The file system containing the file. inode_num - The inode number of the file
to read from. buffer - The buffer to read the file contents into. bytes_to_read
- The number of bytes to read from the file.
*/
void* EXT2ReadBytes(const ext2_t* file_sys, int inode_num, void* buffer,
                    size_t bytes_to_read);

/*
Description: Returns the size of the file with the given inode number in the
specified EXT2 file system. Return value: The size of the file in bytes on
success, or -1 on failure. Arguments: file_sys - The EXT2 file system containing
the file. inode_num - The inode number of the file to retrieve the size of.
*/
int EXT2GetFileSize(const ext2_t* file_sys, const int inode_num);

/*
Description: Changes the mode of the specified file in the specified file
system. Return value: 0 on success, or -1 on failure. Arguments: file_sys - The
file system containing the file. inode_num - The inode number of the file to
modify. new_mod - The new mode for the file. format:"xxx" or "xxxx".
*/
int EXT2Chmod(ext2_t* file_sys, int inode_num, size_t new_mode);

/*
Description: Reads the inode with the specified inode number from the given EXT2
file system and stores it in the provided inode structure. Return value: 0 on
success, or -1 on failure. Arguments: file_sys - The EXT2 file system to read
the inode from. inode_num - The inode number of the inode to read. inode - A
pointer to a structure where the read inode will be stored.
*/
extern int EXT2ReadInode(const ext2_t* file_sys, int inode_num,
                         struct ext2_inode* inode);

#endif /* __EXT2_H__ */
