/*
Ofir Cohen
Code Reviewed by:
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include "ext2.h" /* Your parser header */

#define TEST_IMAGE "test_filesystem.ext2"
#define TEST_PATH "/"

static void TestOpenCloseFS(void)
{
	ext2_t* fs;
	fs = EXT2OpenFS(TEST_IMAGE);
	assert(fs != NULL);
	assert(EXT2CloseFS(fs) == 0);
}

static void TestResolveRoot(ext2_t* fs)
{
	int inode;
	inode = EXT2GetFileInode(fs, "/");
	assert(inode == 2);
}

static void TestResolveFile(ext2_t* fs)
{
	int inode;
	inode = EXT2GetFileInode(fs, TEST_PATH);
	assert(inode > 0);
}

static void TestReadFilePrefix(ext2_t* fs)
{
	int inode;
	char buffer[33];
	void* result;

	inode = EXT2GetFileInode(fs, TEST_PATH);
	assert(inode > 0);

	memset(buffer, 0, sizeof(buffer));
	result = EXT2ReadBytes(fs, inode, buffer, 32);
	assert(result == buffer);

	/* Adjust based on actual content */
	assert(strncmp(buffer, "root:", 5) == 0);
}

static void TestGetFileSize(ext2_t* fs)
{
	int inode, size;

	inode = EXT2GetFileInode(fs, TEST_PATH);
	assert(inode > 0);

	size = EXT2GetFileSize(fs, inode);
	assert(size > 0 && size < 8192);
}

static void TestRejectNonExistent(ext2_t* fs)
{
	int inode;
	inode = EXT2GetFileInode(fs, "/nonexistent/path");
	assert(inode == -1);
}

static void TestRejectReadDirectory(ext2_t* fs)
{
	int inode;
	char buffer[128];
	void* result;

	inode = EXT2GetFileInode(fs, "/etc");
	assert(inode > 0);

	result = EXT2ReadBytes(fs, inode, buffer, sizeof(buffer));
	assert(result == NULL);
}

static void TestReadPastEOF(ext2_t* fs)
{
	int inode, size;
	char buffer[8192];
	void* result;

	inode = EXT2GetFileInode(fs, TEST_PATH);
	assert(inode > 0);

	size = EXT2GetFileSize(fs, inode);
	assert(size > 0);

	memset(buffer, 0xAA, sizeof(buffer));
	result = EXT2ReadBytes(fs, inode, buffer, sizeof(buffer));
	assert(result == buffer);

	/* Ensure read didn't write past end */
	assert(buffer[size] == (char) 0xAA);
}

int main(void)
{
	ext2_t* fs;
	TestOpenCloseFS();
	printf("[+] Opening filesystem: %s\n", TEST_IMAGE);
	fs = EXT2OpenFS(TEST_IMAGE);
	if (!fs)
	{
		fprintf(stderr, "[-] Failed to open %s\n", TEST_IMAGE);
		return 1;
	}

	printf("[+] Running EXT2 tests on RAM disk...\n");
	TestResolveRoot(fs);
	TestResolveFile(fs);
	TestReadFilePrefix(fs);
	TestGetFileSize(fs);
	TestRejectNonExistent(fs);
	TestRejectReadDirectory(fs);
	TestReadPastEOF(fs);

	printf("[+] All tests passed.\n");

	EXT2CloseFS(fs);
	return 0;
}
