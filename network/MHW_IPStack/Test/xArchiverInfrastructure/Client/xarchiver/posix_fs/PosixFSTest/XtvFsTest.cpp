#include "stdafx.h"

using namespace xArchiver;
using namespace bmock;

extern PosixFile* getFile(int handle);
extern void resetXtvfs();

struct PosixFileSystem_tester {
	static char VFS_FILE_NAME_SHORT[];
	static char VFS_FILE_NAME_LONG[];
	static char DFS_FILE_NAME_SHORT[];
	static char DFS_FILE_NAME_LONG[];
	static char SEGMENT_FILE_NAME_SHORT[];
	static char SEGMENT_FILE_NAME_LONG[];
	static const int READ_WRITE_BUFFER_SIZE = 123;
	static const int READ_WRITE_COUNT = 23;
	static char buffer[READ_WRITE_BUFFER_SIZE];
};

char PosixFileSystem_tester::VFS_FILE_NAME_SHORT[] = "fil1.str";
char PosixFileSystem_tester::VFS_FILE_NAME_LONG[] = "asdas\\trun\\sdfd\\long.STR";
char PosixFileSystem_tester::DFS_FILE_NAME_SHORT[] = "fil1.f1";
char PosixFileSystem_tester::DFS_FILE_NAME_LONG[] = "asdas\\trun\\sdfd\\long.l2";
char PosixFileSystem_tester::SEGMENT_FILE_NAME_SHORT[] = "fil1.f1#90,456456";
char PosixFileSystem_tester::SEGMENT_FILE_NAME_LONG[] = "asdas\\trun\\sdfd\\long.l2#2341,456";
char PosixFileSystem_tester::buffer[];

void openHelper(PosixFile* file, const char* filename) {
	BMOCK_EXPECT_RETURN(0, file->open());
	BMOCK_EXPECT(delete file);
	BMOCK_REPLAY;
	int handle;
	BOOST_CHECK_NO_THROW(handle = xar_open(filename, O_RDONLY));
	BOOST_CHECK(handle >= 0);
	resetXtvfs();
	BMOCK_VERIFY;
}

BMOCK_TEST(PosixFileSystem_tester, testOpen_DfsFile_ok) { 
	PosixFile* file = 0;
	BMOCK_EXPECT(file = new DFSFile(DFS_FILE_NAME_LONG, O_RDONLY));
	openHelper(file, DFS_FILE_NAME_LONG);
}

BMOCK_TEST(PosixFileSystem_tester, testOpen_VfsFile_ok) {
	PosixFile* file = 0;
	BMOCK_EXPECT(file = new VFSFile(VFS_FILE_NAME_LONG, O_RDONLY));
	openHelper(file, VFS_FILE_NAME_LONG);
}

BMOCK_TEST(PosixFileSystem_tester, testOpen_SegmentFile_ok) {
	PosixFile* file = 0;
	BMOCK_EXPECT(file = new FileSegment(SEGMENT_FILE_NAME_LONG, O_RDONLY));
	openHelper(file, SEGMENT_FILE_NAME_LONG);
}

BMOCK_TEST(PosixFileSystem_tester, testClose_ok) {
	PosixFile* file = 0;
	BMOCK_EXPECT(file = new DFSFile(DFS_FILE_NAME_SHORT, O_RDONLY));
	BMOCK_EXPECT_RETURN(0, file->open());
	BMOCK_EXPECT_RETURN(0, file->close());
	BMOCK_EXPECT(delete file);
	BMOCK_REPLAY;
	int handle;
	int ret;
	BOOST_CHECK_NO_THROW(handle = xar_open(DFS_FILE_NAME_SHORT, O_RDONLY));
	BOOST_CHECK(handle >= 0);
	BOOST_CHECK_NO_THROW(ret = xar_close(handle));
	BOOST_CHECK(0 == ret);
	resetXtvfs();
	BMOCK_VERIFY;
}

BMOCK_TEST(PosixFileSystem_tester, testTwoFileClose_ok) {
	PosixFile* file1 = 0;
	PosixFile* file2 = 0;
	BMOCK_EXPECT(file1 = new DFSFile(DFS_FILE_NAME_SHORT, O_RDONLY));
	BMOCK_EXPECT_RETURN(0, file1->open());
	BMOCK_EXPECT(file2 = new FileSegment(SEGMENT_FILE_NAME_SHORT, O_RDONLY));
	BMOCK_EXPECT_RETURN(0, file2->open());
	BMOCK_EXPECT_RETURN(0, file1->close());
	BMOCK_EXPECT(delete file1);
	BMOCK_EXPECT_RETURN(0, file2->close());
	BMOCK_EXPECT(delete file2);
	BMOCK_REPLAY;
	int handle1, handle2;
	int ret;
	BOOST_CHECK_NO_THROW(handle1 = xar_open(DFS_FILE_NAME_SHORT, O_RDONLY));
	BOOST_CHECK(handle1 >= 0);
	BOOST_CHECK_NO_THROW(handle2 = xar_open(SEGMENT_FILE_NAME_SHORT, O_RDONLY));
	BOOST_CHECK(handle2 >= 0);
	BOOST_CHECK_NO_THROW(ret = xar_close(handle1));
	BOOST_CHECK(0 == ret);
	BOOST_CHECK_NO_THROW(ret = xar_close(handle2));
	BOOST_CHECK(0 == ret);
	resetXtvfs();
	BMOCK_VERIFY;
}

BMOCK_TEST(PosixFileSystem_tester, testRead_ok) {
	PosixFile* file = 0;
	BMOCK_EXPECT(file = new DFSFile(DFS_FILE_NAME_SHORT, O_RDONLY));
	BMOCK_EXPECT_RETURN(0, file->open());
	BMOCK_EXPECT_RETURN(READ_WRITE_COUNT, 
		file->read((void*)out_raw_mem(buffer, READ_WRITE_COUNT), READ_WRITE_COUNT));
	BMOCK_EXPECT(delete file);
	BMOCK_REPLAY;
	int handle;
	int ret;
	BOOST_CHECK_NO_THROW(handle = xar_open(DFS_FILE_NAME_SHORT, O_RDONLY));
	BOOST_CHECK(handle >= 0);
	BOOST_CHECK_NO_THROW(ret = xar_read(handle, buffer, READ_WRITE_COUNT));
	BOOST_CHECK(READ_WRITE_COUNT == ret);
	resetXtvfs();
	BMOCK_VERIFY;
}

BMOCK_TEST(PosixFileSystem_tester, testWrite_ok) {
	PosixFile* file = 0;
	BMOCK_EXPECT(file = new DFSFile(DFS_FILE_NAME_SHORT, O_RDONLY));
	BMOCK_EXPECT_RETURN(0, file->open());
	BMOCK_EXPECT_RETURN(READ_WRITE_COUNT, file->write(buffer, READ_WRITE_COUNT));
	BMOCK_EXPECT(delete file);
	BMOCK_REPLAY;
	int handle;
	int ret;
	BOOST_CHECK_NO_THROW(handle = xar_open(DFS_FILE_NAME_SHORT, O_RDONLY));
	BOOST_CHECK(handle >= 0);
	BOOST_CHECK_NO_THROW(ret = xar_write(handle, buffer, READ_WRITE_COUNT));
	BOOST_CHECK(READ_WRITE_COUNT == ret);
	resetXtvfs();
	BMOCK_VERIFY;
}

BMOCK_TEST(PosixFileSystem_tester, testSeek_ok) {
	PosixFile* file = 0;
	BMOCK_EXPECT(file = new DFSFile(DFS_FILE_NAME_SHORT, O_RDONLY));
	BMOCK_EXPECT_RETURN(0, file->open());
	BMOCK_EXPECT_RETURN(123L, file->lseek(1234, SEEK_CUR));
	BMOCK_EXPECT(delete file);
	BMOCK_REPLAY;
	int handle;
	int ret;
	BOOST_CHECK_NO_THROW(handle = xar_open(DFS_FILE_NAME_SHORT, O_RDONLY));
	BOOST_CHECK(handle >= 0);
	BOOST_CHECK_NO_THROW(ret = xar_lseek(handle, 1234, SEEK_CUR));
	BOOST_CHECK(123L == ret);
	resetXtvfs();
	BMOCK_VERIFY;
}

BMOCK_TEST(PosixFileSystem_tester, testTell_ok) {
	PosixFile* file = 0;
	BMOCK_EXPECT(file = new DFSFile(DFS_FILE_NAME_SHORT, O_RDONLY));
	BMOCK_EXPECT_RETURN(0, file->open());
	BMOCK_EXPECT_RETURN(123L, file->tell());
	BMOCK_EXPECT(delete file);
	BMOCK_REPLAY;
	int handle;
	int ret;
	BOOST_CHECK_NO_THROW(handle = xar_open(DFS_FILE_NAME_SHORT, O_RDONLY));
	BOOST_CHECK(handle >= 0);
	BOOST_CHECK_NO_THROW(ret = xar_tell(handle));
	BOOST_CHECK(123L == ret);
	resetXtvfs();
	BMOCK_VERIFY;
}

BMOCK_TEST(PosixFileSystem_tester, testEof_ok) {
	PosixFile* file = 0;
	BMOCK_EXPECT(file = new DFSFile(DFS_FILE_NAME_LONG, O_RDONLY));
	BMOCK_EXPECT_RETURN(0, file->open());
	BMOCK_EXPECT_RETURN(1, file->eof());
	BMOCK_EXPECT(delete file);
	BMOCK_REPLAY;
	int handle;
	int ret;
	BOOST_CHECK_NO_THROW(handle = xar_open(DFS_FILE_NAME_LONG, O_RDONLY));
	BOOST_CHECK(handle >= 0);
	BOOST_CHECK_NO_THROW(ret = xar_eof(handle));
	BOOST_CHECK(1 == ret);
	resetXtvfs();
	BMOCK_VERIFY;
}

BMOCK_TEST(PosixFileSystem_tester, testHandleNotExist_fail) {
	int ret;
	BOOST_CHECK_NO_THROW(ret = xar_close(1234));
	BOOST_CHECK(-1 == ret);
	resetXtvfs();
}

