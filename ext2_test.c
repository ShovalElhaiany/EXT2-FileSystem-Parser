#include <stdio.h>  /* printf */
#include <unistd.h> /* access, R_OK */
#include "ext2.h"

/* Test counter */
static int test_count = 0;
static int pass_count = 0;

/* Test macros */
#define TEST(name)                                                             \
	printf("Testing %s... ", name);                                            \
	test_count++;
#define PASS()                                                                 \
	printf("PASS\n");                                                          \
	pass_count++;
#define FAIL() printf("FAIL\n");

#define ASSERT_NULL(ptr)                                                       \
	if (ptr == NULL)                                                           \
	{                                                                          \
		PASS();                                                                \
	}                                                                          \
	else                                                                       \
	{                                                                          \
		FAIL();                                                                \
	}
#define ASSERT_NOT_NULL(ptr)                                                   \
	if (ptr != NULL)                                                           \
	{                                                                          \
		PASS();                                                                \
	}                                                                          \
	else                                                                       \
	{                                                                          \
		FAIL();                                                                \
	}
#define ASSERT_EQ(a, b)                                                        \
	if (a == b)                                                                \
	{                                                                          \
		PASS();                                                                \
	}                                                                          \
	else                                                                       \
	{                                                                          \
		FAIL();                                                                \
	}
#define ASSERT_GE(a, b)                                                        \
	if (a >= b)                                                                \
	{                                                                          \
		PASS();                                                                \
	}                                                                          \
	else                                                                       \
	{                                                                          \
		FAIL();                                                                \
	}

/* Test filesystem path */
static const char* TEST_FS = "test_filesystem.ext2";

/* Check if test filesystem exists */
int has_test_fs(void)
{
	return access(TEST_FS, R_OK) == 0;
}

/* Test EXT2OpenFS */
void test_open_fs(void)
{
	printf("\n=== Testing EXT2OpenFS ===\n");

	/* Failure cases */
	TEST("NULL path");
	ASSERT_NULL(EXT2OpenFS(NULL));

	TEST("empty path");
	ASSERT_NULL(EXT2OpenFS(""));

	TEST("invalid path");
	ASSERT_NULL(EXT2OpenFS("/nonexistent"));

	/* Success case */
	if (has_test_fs())
	{
		ext2_t* fs = EXT2OpenFS(TEST_FS);

		TEST("valid filesystem");
		ASSERT_NOT_NULL(fs);

		if (fs)
			EXT2CloseFS(fs);
	}
}

/* Test EXT2CloseFS */
void test_close_fs(void)
{
	printf("\n=== Testing EXT2CloseFS ===\n");

	TEST("NULL filesystem");
	ASSERT_EQ(EXT2CloseFS(NULL), -1);

	if (has_test_fs())
	{
		ext2_t* fs = EXT2OpenFS(TEST_FS);
		TEST("valid filesystem");
		if (fs)
		{
			ASSERT_EQ(EXT2CloseFS(fs), 0);
		}
		else
		{
			FAIL();
		}
	}
}

/* Test EXT2GetFileInode */
void test_get_inode(void)
{
	ext2_t* fs = EXT2OpenFS("/dev/null");

	printf("\n=== Testing EXT2GetFileInode ===\n");

	/* Failure cases */
	TEST("NULL filesystem");
	ASSERT_EQ(EXT2GetFileInode(NULL, "/test"), -1);

	TEST("NULL path");
	ASSERT_EQ(EXT2GetFileInode(fs, NULL), -1);

	TEST("empty path");
	ASSERT_EQ(EXT2GetFileInode(fs, ""), -1);

	if (fs)
		EXT2CloseFS(fs);

	/* Success cases */
	if (has_test_fs())
	{
		fs = EXT2OpenFS(TEST_FS);
		if (fs)
		{
			TEST("hello.txt file");
			ASSERT_EQ((EXT2GetFileInode(fs, "/hello.txt") > 0), 1);

			TEST("nonexistent file");
			ASSERT_EQ(EXT2GetFileInode(fs, "/nonexistent"), -1);

			EXT2CloseFS(fs);
		}
	}
}

/* Test EXT2ReadBytes */
void test_read_bytes(void)
{
	char buffer[100];
	ext2_t* fs = EXT2OpenFS("/dev/null");

	printf("\n=== Testing EXT2ReadBytes ===\n");

	/* Failure cases */
	TEST("NULL filesystem");
	ASSERT_NULL(EXT2ReadBytes(NULL, 1, buffer, 100));

	TEST("NULL buffer");
	ASSERT_NULL(EXT2ReadBytes(fs, 1, NULL, 100));

	TEST("invalid inode");
	ASSERT_NULL(EXT2ReadBytes(fs, -1, buffer, 100));

	if (fs)
		EXT2CloseFS(fs);

	/* Success case */
	if (has_test_fs())
	{
		fs = EXT2OpenFS(TEST_FS);
		if (fs)
		{
			int inode = EXT2GetFileInode(fs, "/hello.txt");
			void* result = EXT2ReadBytes(fs, inode, buffer, sizeof(buffer));

			TEST("read hello.txt file");
			ASSERT_NOT_NULL(result);

			EXT2CloseFS(fs);
		}
	}
}

/* Test EXT2GetFileSize */
void test_get_size(void)
{
	ext2_t* fs = EXT2OpenFS("/dev/null");

	printf("\n=== Testing EXT2GetFileSize ===\n");

	/* Failure cases */
	TEST("NULL filesystem");
	ASSERT_EQ(EXT2GetFileSize(NULL, 1), -1);

	TEST("invalid inode");
	ASSERT_EQ(EXT2GetFileSize(fs, -1), -1);

	if (fs)
		EXT2CloseFS(fs);

	/* Success case */
	if (has_test_fs())
	{
		fs = EXT2OpenFS(TEST_FS);
		if (fs)
		{
			int inode = EXT2GetFileInode(fs, "/hello.txt");
			int size = EXT2GetFileSize(fs, inode);

			TEST("hello.txt file size");
			ASSERT_GE(size, 0);

			printf("(size: %d bytes)\n", size);

			EXT2CloseFS(fs);
		}
	}
}

/* Test EXT2Chmod */
void test_change_mode(void)
{
	int mode = 777;
	ext2_t* fs = EXT2OpenFS("/dev/null");

	printf("\n=== Testing EXT2Chmod ===\n");

	/* Failure cases */
	TEST("NULL filesystem");
	ASSERT_EQ(EXT2Chmod(NULL, 1, mode), -1);

	TEST("invalid inode");
	ASSERT_EQ(EXT2Chmod(fs, -1, mode), -1);

	if (fs)
		EXT2CloseFS(fs);

	/* Success case */
	if (has_test_fs())
	{
		fs = EXT2OpenFS(TEST_FS);
		if (fs)
		{
			struct ext2_inode inode;
			int inode_num = EXT2GetFileInode(fs, "/hello.txt");

			EXT2Chmod(fs, inode_num, mode);
			EXT2ReadInode(fs, inode_num, &inode);

			TEST("hello.txt file mode");
			ASSERT_GE(inode.i_mode, 33279); /* 100777 in decimal */

			EXT2CloseFS(fs);
		}
	}
}

/* Main */
int main(void)
{
	printf("============ EXT2 Compact Tests ============\n");

	test_open_fs();
	test_close_fs();
	test_get_inode();
	test_read_bytes();
	test_get_size();
	test_change_mode();

	printf("\n============ Results ============\n");
	printf("Tests run: %d\n", test_count);
	printf("Passed: %d\n", pass_count);
	printf("Failed: %d\n", test_count - pass_count);

	if (pass_count == test_count)
	{
		printf("✅ All tests passed!\n");
		return 0;
	}
	else
	{
		printf("❌ Some tests failed!\n");
		return 1;
	}
}
