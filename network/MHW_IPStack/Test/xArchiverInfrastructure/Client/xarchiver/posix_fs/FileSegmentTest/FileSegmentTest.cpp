#include "stdafx.h"

using namespace xArchiver;
using namespace bmock;


struct FileSegment_tester {
	static char FILE_NAME_SHORT[];
	static char FILE_NAME_LONG[];
	static char SEGMENT_FILE_NAME_SHORT[];
	static char SEGMENT_FILE_NAME_LONG[];
	static char SEGMENT_FILE_NAME_WRONG1[];
	static char SEGMENT_FILE_NAME_WRONG2[];
	static char SEGMENT_FILE_NAME_WRONG3[];
	static const __int64 OFFSET_SHORT = 456456;
	static const __int64 SIZE_SHORT = 90;
	static const __int64 OFFSET_LONG = 2341;
	static const __int64 SIZE_LONG = 456;
	static const int READ_WRITE_BUFFER_SIZE = 123;
	static const int READ_WRITE_COUNT = 23;
	static const int FILE_HANDLE = 23;
	static char buffer[READ_WRITE_BUFFER_SIZE];
	FileSegment file;
	
	FileSegment_tester() : file(SEGMENT_FILE_NAME_LONG, O_RDONLY) {
	}
};

char FileSegment_tester::FILE_NAME_SHORT[] = "fil1.f1";
char FileSegment_tester::FILE_NAME_LONG[] = "asdas\\trun\\sdfd\\long.l2";
char FileSegment_tester::SEGMENT_FILE_NAME_SHORT[] = "fil1.f1#456456,90";
char FileSegment_tester::SEGMENT_FILE_NAME_LONG[] = "asdas\\trun\\sdfd\\long.l2#2341,456";
char FileSegment_tester::SEGMENT_FILE_NAME_WRONG1[] = "fil1.f1#12312";
char FileSegment_tester::SEGMENT_FILE_NAME_WRONG2[] = "fil1.f1#2242sf";
char FileSegment_tester::SEGMENT_FILE_NAME_WRONG3[] = "fil1.f1#456456,3exc43";
char FileSegment_tester::buffer[];

BMOCK_TEST(FileSegment_tester, testParseFilename_ok) { 
	FileSegment fileShort(SEGMENT_FILE_NAME_SHORT, O_RDONLY);
	BOOST_CHECK(!strcmp(FILE_NAME_SHORT, fileShort.getFilename()));
	BOOST_CHECK_EQUAL(OFFSET_SHORT, fileShort.getOffset());
	BOOST_CHECK_EQUAL(SIZE_SHORT, fileShort.getSize());

	FileSegment fileLong(SEGMENT_FILE_NAME_LONG, O_RDONLY);
	BOOST_CHECK(!strcmp(FILE_NAME_LONG, fileLong.getFilename()));
	BOOST_CHECK_EQUAL(OFFSET_LONG, fileLong.getOffset());
	BOOST_CHECK_EQUAL(SIZE_LONG, fileLong.getSize());

	FileSegment fileWrong1(SEGMENT_FILE_NAME_WRONG1, O_RDONLY);
	BOOST_CHECK(!strcmp(FILE_NAME_SHORT, fileWrong1.getFilename()));
	BOOST_CHECK_EQUAL(0, fileWrong1.getOffset());
	BOOST_CHECK_EQUAL(0, fileWrong1.getSize());

	FileSegment fileWrong2(SEGMENT_FILE_NAME_WRONG2, O_RDONLY);
	BOOST_CHECK(!strcmp(FILE_NAME_SHORT, fileWrong2.getFilename()));
	BOOST_CHECK_EQUAL(0, fileWrong2.getOffset());
	BOOST_CHECK_EQUAL(0, fileWrong2.getSize());

	FileSegment fileWrong3(SEGMENT_FILE_NAME_WRONG3, O_RDONLY);
	BOOST_CHECK(!strcmp(FILE_NAME_SHORT, fileWrong3.getFilename()));
	BOOST_CHECK_EQUAL(OFFSET_SHORT, fileWrong3.getOffset());
	BOOST_CHECK_EQUAL(0, fileWrong3.getSize());

	FileSegment fileWrong4(FILE_NAME_LONG, O_RDONLY);
	BOOST_CHECK(!strcmp("", fileWrong4.getFilename()));
	BOOST_CHECK_EQUAL(0, fileWrong4.getOffset());
	BOOST_CHECK_EQUAL(0, fileWrong4.getSize());
}

void expectOpen() {
	BMOCK_EXPECT_RETURN(FileSegment_tester::FILE_HANDLE, xar_open(FileSegment_tester::FILE_NAME_LONG, O_RDONLY));
	BMOCK_EXPECT_RETURN(123L, xar_lseek(FileSegment_tester::FILE_HANDLE, FileSegment_tester::OFFSET_LONG, SEEK_SET));
}

BMOCK_TEST(FileSegment_tester, testOpen_ok) { 
	expectOpen();
	BMOCK_REPLAY;
	int ret;
	BOOST_CHECK_NO_THROW(ret = file.open());
	BOOST_CHECK_EQUAL(0, ret);
	BMOCK_VERIFY;
}

BMOCK_TEST(FileSegment_tester, testOpen_fail) { 
	BMOCK_EXPECT_RETURN(-1, xar_open(FILE_NAME_LONG, O_RDONLY));
	BMOCK_REPLAY;
	int ret;
	BOOST_CHECK_NO_THROW(ret = file.open());
	BOOST_CHECK_EQUAL(-1, ret);

	FileSegment fileWrong1(SEGMENT_FILE_NAME_WRONG1, O_RDONLY);
	BOOST_CHECK_NO_THROW(ret = fileWrong1.open());
	BOOST_CHECK_EQUAL(-1, ret);
	BOOST_CHECK_NO_THROW(ret = fileWrong1.close());
	BOOST_CHECK_EQUAL(-1, ret);

	BMOCK_VERIFY;
}

BMOCK_TEST(FileSegment_tester, testClose_ok) { 
	expectOpen();
	BMOCK_EXPECT_RETURN(0, xar_close(FILE_HANDLE));
	BMOCK_REPLAY;
	int ret;
	BOOST_CHECK_NO_THROW(ret = file.open());
	BOOST_CHECK_EQUAL(0, ret);
	BOOST_CHECK_NO_THROW(ret = file.close());
	BOOST_CHECK_EQUAL(0, ret);
	BMOCK_VERIFY;
}

BMOCK_TEST(FileSegment_tester, testTell_ok) { 
	expectOpen();
	BMOCK_EXPECT_RETURN(1234567L, xar_tell(FILE_HANDLE));
	BMOCK_REPLAY;
	int ret;
	BOOST_CHECK_NO_THROW(ret = file.open());
	BOOST_CHECK_EQUAL(0, ret);
	BOOST_CHECK_NO_THROW(ret = file.tell());
	BOOST_CHECK_EQUAL(1234567L-OFFSET_LONG, ret);
	BMOCK_VERIFY;
}

BMOCK_TEST(FileSegment_tester, testLseekSet_ok) { 
	expectOpen();
	BMOCK_EXPECT_RETURN(OFFSET_LONG+123, xar_lseek(FILE_HANDLE, OFFSET_LONG+123, SEEK_SET));
	BMOCK_EXPECT_RETURN(OFFSET_LONG+SIZE_LONG, xar_lseek(FILE_HANDLE, OFFSET_LONG+SIZE_LONG, SEEK_SET));
	BMOCK_EXPECT_RETURN(OFFSET_LONG, xar_lseek(FILE_HANDLE, OFFSET_LONG, SEEK_SET));
	BMOCK_REPLAY;
	int ret;
	BOOST_CHECK_NO_THROW(ret = file.open());
	BOOST_CHECK_EQUAL(0, ret);
	BOOST_CHECK_NO_THROW(ret = file.lseek(123, SEEK_SET));
	BOOST_CHECK_EQUAL(123L, ret);
	BOOST_CHECK_NO_THROW(ret = file.lseek(SIZE_LONG, SEEK_SET));
	BOOST_CHECK_EQUAL(SIZE_LONG, ret);
	BOOST_CHECK_NO_THROW(ret = file.lseek(0, SEEK_SET));
	BOOST_CHECK_EQUAL(0L, ret);
	BMOCK_VERIFY;
}

BMOCK_TEST(FileSegment_tester, testLseekSet_fail) { 
	expectOpen();
	BMOCK_REPLAY;
	int ret;
	BOOST_CHECK_NO_THROW(ret = file.open());
	BOOST_CHECK_EQUAL(0, ret);
	BOOST_CHECK_NO_THROW(ret = file.lseek(SIZE_LONG+1, SEEK_SET));
	BOOST_CHECK_EQUAL(-1, ret);
	BOOST_CHECK_NO_THROW(ret = file.lseek(2*SIZE_LONG, SEEK_SET));
	BOOST_CHECK_EQUAL(-1, ret);
	BOOST_CHECK_NO_THROW(ret = file.lseek(-20, SEEK_SET));
	BOOST_CHECK_EQUAL(-1, ret);
	BMOCK_VERIFY;
}

BMOCK_TEST(FileSegment_tester, testLseekCur_ok) { 
	expectOpen();
	BMOCK_EXPECT_RETURN(OFFSET_LONG, xar_tell(FILE_HANDLE));
	BMOCK_EXPECT_RETURN(OFFSET_LONG+123, xar_lseek(FILE_HANDLE, 123, SEEK_CUR));
	BMOCK_EXPECT_RETURN(OFFSET_LONG+123, xar_tell(FILE_HANDLE));
	BMOCK_EXPECT_RETURN(OFFSET_LONG+123+321, xar_lseek(FILE_HANDLE, 321, SEEK_CUR));
	BMOCK_EXPECT_RETURN(OFFSET_LONG+123+321, xar_tell(FILE_HANDLE));
	BMOCK_EXPECT_RETURN(OFFSET_LONG+321, xar_lseek(FILE_HANDLE, -123, SEEK_CUR));
	BMOCK_REPLAY;
	int ret;
	BOOST_CHECK_NO_THROW(ret = file.open());
	BOOST_CHECK_EQUAL(0, ret);
	BOOST_CHECK_NO_THROW(ret = file.lseek(123, SEEK_CUR));
	BOOST_CHECK_EQUAL(123L, ret);
	BOOST_CHECK_NO_THROW(ret = file.lseek(321, SEEK_CUR));
	BOOST_CHECK_EQUAL(123L+321L, ret);
	BOOST_CHECK_NO_THROW(ret = file.lseek(-123, SEEK_CUR));
	BOOST_CHECK_EQUAL(321L, ret);
	BMOCK_VERIFY;
}

BMOCK_TEST(FileSegment_tester, testLseekCur_fail) { 
	expectOpen();
	BMOCK_EXPECT_RETURN(OFFSET_LONG, xar_tell(FILE_HANDLE));
	BMOCK_EXPECT_RETURN(OFFSET_LONG+123, xar_lseek(FILE_HANDLE, 123, SEEK_CUR));
	BMOCK_EXPECT_RETURN(OFFSET_LONG+123, xar_tell(FILE_HANDLE));
	BMOCK_EXPECT_RETURN(OFFSET_LONG+123, xar_tell(FILE_HANDLE));
	BMOCK_REPLAY;
	int ret;
	BOOST_CHECK_NO_THROW(ret = file.open());
	BOOST_CHECK_EQUAL(0, ret);
	BOOST_CHECK_NO_THROW(ret = file.lseek(123, SEEK_CUR));
	BOOST_CHECK_EQUAL(123L, ret);
	BOOST_CHECK_NO_THROW(ret = file.lseek(SIZE_LONG-123+1, SEEK_CUR));
	BOOST_CHECK_EQUAL(-1, ret);
	BOOST_CHECK_NO_THROW(ret = file.lseek(-124, SEEK_CUR));
	BOOST_CHECK_EQUAL(-1, ret);
	BMOCK_VERIFY;
}

BMOCK_TEST(FileSegment_tester, testLseekEnd_ok) { 
	expectOpen();
	BMOCK_EXPECT_RETURN(OFFSET_LONG+SIZE_LONG-123, xar_lseek(FILE_HANDLE, -123, SEEK_END));
	BMOCK_EXPECT_RETURN(OFFSET_LONG+SIZE_LONG-321, xar_lseek(FILE_HANDLE, -321, SEEK_END));
	BMOCK_EXPECT_RETURN(OFFSET_LONG+SIZE_LONG, xar_lseek(FILE_HANDLE, 0, SEEK_END));
	BMOCK_REPLAY;
	int ret;
	BOOST_CHECK_NO_THROW(ret = file.open());
	BOOST_CHECK_EQUAL(0, ret);
	BOOST_CHECK_NO_THROW(ret = file.lseek(-123, SEEK_END));
	BOOST_CHECK_EQUAL(SIZE_LONG-123L, ret);
	BOOST_CHECK_NO_THROW(ret = file.lseek(-321, SEEK_END));
	BOOST_CHECK_EQUAL(SIZE_LONG-321L, ret);
	BOOST_CHECK_NO_THROW(ret = file.lseek(0, SEEK_END));
	BOOST_CHECK_EQUAL(SIZE_LONG, ret);
	BMOCK_VERIFY;
}

BMOCK_TEST(FileSegment_tester, testLseekEnd_fail) { 
	expectOpen();
	BMOCK_REPLAY;
	int ret;
	BOOST_CHECK_NO_THROW(ret = file.open());
	BOOST_CHECK_EQUAL(0, ret);
	BOOST_CHECK_NO_THROW(ret = file.lseek(1, SEEK_END));
	BOOST_CHECK_EQUAL(-1, ret);
	BOOST_CHECK_NO_THROW(ret = file.lseek(-SIZE_LONG-1, SEEK_END));
	BOOST_CHECK_EQUAL(-1, ret);
	BMOCK_VERIFY;
}

BMOCK_TEST(FileSegment_tester, testEof_ok) { 
	expectOpen();
	BMOCK_EXPECT_RETURN(OFFSET_LONG, xar_tell(FILE_HANDLE));
	BMOCK_EXPECT_RETURN(OFFSET_LONG+SIZE_LONG, xar_lseek(FILE_HANDLE, 0, SEEK_END));
	BMOCK_EXPECT_RETURN(OFFSET_LONG+SIZE_LONG, xar_tell(FILE_HANDLE));
	BMOCK_REPLAY;
	int ret;
	BOOST_CHECK_NO_THROW(ret = file.open());
	BOOST_CHECK_EQUAL(0, ret);
	BOOST_CHECK_NO_THROW(ret = file.eof());
	BOOST_CHECK_EQUAL(0, ret);
	BOOST_CHECK_NO_THROW(ret = file.lseek(0, SEEK_END));
	BOOST_CHECK_EQUAL(SIZE_LONG, ret);
	BOOST_CHECK_NO_THROW(ret = file.eof());
	BOOST_CHECK_EQUAL(1, ret);
	BMOCK_VERIFY;
}

BMOCK_TEST(FileSegment_tester, testRead_ok) { 
	expectOpen();
	BMOCK_EXPECT_RETURN(OFFSET_LONG, xar_tell(FILE_HANDLE));
	BMOCK_EXPECT_RETURN(READ_WRITE_COUNT, 
		xar_read(FILE_HANDLE, (void*)out_raw_mem(buffer, READ_WRITE_COUNT), READ_WRITE_COUNT));
	BMOCK_EXPECT_RETURN(OFFSET_LONG+READ_WRITE_COUNT, xar_tell(FILE_HANDLE));
	BMOCK_EXPECT_RETURN(READ_WRITE_COUNT*2, 
		xar_read(FILE_HANDLE, (void*)out_raw_mem(buffer, READ_WRITE_COUNT*2), READ_WRITE_COUNT*2));
	BMOCK_REPLAY;
	int ret;
	BOOST_CHECK_NO_THROW(ret = file.open());
	BOOST_CHECK_EQUAL(0, ret);
	BOOST_CHECK_NO_THROW(ret = file.read(buffer, READ_WRITE_COUNT));
	BOOST_CHECK_EQUAL(READ_WRITE_COUNT, ret);
	BOOST_CHECK_NO_THROW(ret = file.read(buffer, READ_WRITE_COUNT*2));
	BOOST_CHECK_EQUAL(READ_WRITE_COUNT*2, ret);
	BMOCK_VERIFY;
}

BMOCK_TEST(FileSegment_tester, testReadPartial_ok) { 
	expectOpen();
	BMOCK_EXPECT_RETURN(OFFSET_LONG+READ_WRITE_COUNT-12, xar_lseek(FILE_HANDLE, -READ_WRITE_COUNT+12, SEEK_END));
	BMOCK_EXPECT_RETURN(OFFSET_LONG, xar_tell(FILE_HANDLE));
	BMOCK_EXPECT_RETURN(READ_WRITE_COUNT-12, 
		xar_read(FILE_HANDLE, (void*)out_raw_mem(buffer, READ_WRITE_COUNT), READ_WRITE_COUNT));
	BMOCK_REPLAY;
	int ret;
	BOOST_CHECK_NO_THROW(ret = file.open());
	BOOST_CHECK_EQUAL(0, ret);
	BOOST_CHECK_NO_THROW(ret = file.lseek(-READ_WRITE_COUNT+12, SEEK_END));
	BOOST_CHECK_EQUAL(READ_WRITE_COUNT-12, ret);
	BOOST_CHECK_NO_THROW(ret = file.read(buffer, READ_WRITE_COUNT));
	BOOST_CHECK_EQUAL(READ_WRITE_COUNT-12, ret);
	BMOCK_VERIFY;
}

BMOCK_TEST(FileSegment_tester, testRead_fail) { 
	expectOpen();
	BMOCK_EXPECT_RETURN(OFFSET_LONG, xar_tell(FILE_HANDLE));
	BMOCK_EXPECT_RETURN(-1, 
		xar_read(FILE_HANDLE, (void*)out_raw_mem(buffer, READ_WRITE_COUNT), READ_WRITE_COUNT));
	BMOCK_REPLAY;
	int ret;
	BOOST_CHECK_NO_THROW(ret = file.open());
	BOOST_CHECK_EQUAL(0, ret);
	BOOST_CHECK_NO_THROW(ret = file.read(buffer, READ_WRITE_COUNT));
	BOOST_CHECK_EQUAL(-1, ret);
	BMOCK_VERIFY;
}

BMOCK_TEST(FileSegment_tester, testWrite_ok) { 
	expectOpen();
	BMOCK_EXPECT_RETURN(OFFSET_LONG, xar_tell(FILE_HANDLE));
	BMOCK_EXPECT_RETURN(READ_WRITE_COUNT, xar_write(FILE_HANDLE, buffer, READ_WRITE_COUNT));
	BMOCK_EXPECT_RETURN(OFFSET_LONG+READ_WRITE_COUNT, xar_tell(FILE_HANDLE));
	BMOCK_EXPECT_RETURN(READ_WRITE_COUNT*2, xar_write(FILE_HANDLE,  buffer, READ_WRITE_COUNT*2));
	BMOCK_REPLAY;
	int ret;
	BOOST_CHECK_NO_THROW(ret = file.open());
	BOOST_CHECK_EQUAL(0, ret);
	BOOST_CHECK_NO_THROW(ret = file.write(buffer, READ_WRITE_COUNT));
	BOOST_CHECK_EQUAL(READ_WRITE_COUNT, ret);
	BOOST_CHECK_NO_THROW(ret = file.write(buffer, READ_WRITE_COUNT*2));
	BOOST_CHECK_EQUAL(READ_WRITE_COUNT*2, ret);
	BMOCK_VERIFY;
}

BMOCK_TEST(FileSegment_tester, testWritePartial_ok) { 
	expectOpen();
	BMOCK_EXPECT_RETURN(OFFSET_LONG+READ_WRITE_COUNT-12, xar_lseek(FILE_HANDLE, -READ_WRITE_COUNT+12, SEEK_END));
	BMOCK_EXPECT_RETURN(OFFSET_LONG, xar_tell(FILE_HANDLE));
	BMOCK_EXPECT_RETURN(READ_WRITE_COUNT-12, xar_write(FILE_HANDLE, buffer, READ_WRITE_COUNT));
	BMOCK_REPLAY;
	int ret;
	BOOST_CHECK_NO_THROW(ret = file.open());
	BOOST_CHECK_EQUAL(0, ret);
	BOOST_CHECK_NO_THROW(ret = file.lseek(-READ_WRITE_COUNT+12, SEEK_END));
	BOOST_CHECK_EQUAL(READ_WRITE_COUNT-12, ret);
	BOOST_CHECK_NO_THROW(ret = file.write(buffer, READ_WRITE_COUNT));
	BOOST_CHECK_EQUAL(READ_WRITE_COUNT-12, ret);
	BMOCK_VERIFY;
}

BMOCK_TEST(FileSegment_tester, testWrite_fail) { 
	expectOpen();
	BMOCK_EXPECT_RETURN(OFFSET_LONG, xar_tell(FILE_HANDLE));
	BMOCK_EXPECT_RETURN(-1, xar_write(FILE_HANDLE, buffer, READ_WRITE_COUNT));
	BMOCK_REPLAY;
	int ret;
	BOOST_CHECK_NO_THROW(ret = file.open());
	BOOST_CHECK_EQUAL(0, ret);
	BOOST_CHECK_NO_THROW(ret = file.write(buffer, READ_WRITE_COUNT));
	BOOST_CHECK_EQUAL(-1, ret);
	BMOCK_VERIFY;
}

