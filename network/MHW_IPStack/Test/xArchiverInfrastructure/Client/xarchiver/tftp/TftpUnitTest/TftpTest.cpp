#include "stdafx.h"

void   X_NDS_OS_Time_Delay (unsigned long delay) {
}

unsigned long  X_NDS_OS_Get_Time_In_Ticks (void) {
	return 0;
}

unsigned long  X_NDS_OS_Time_Tick_Per_Sec (void) {
	return 0;
}


struct TFTP_tester {

	TFTP_tester() {
		XI64SetLong(&startOffset, 0, 0);
		XI64SetLong(&numBytes, 0, NUM_BYTES);
		XI64SetLong(&allocationSize, 0, ALLOCATION_SIZE);
		XI64SetLong(&fileSize, 0, FILE_SIZE);
		XI64SetLong(&lastBlockSize, 0, FILE_SIZE - ALLOCATION_SIZE);
		XI64SetLong(&fileSize, 0, FILE_SIZE);

		WSADATA wsaData;
		BOOST_CHECK_EQUAL(NO_ERROR, WSAStartup( MAKEWORD(2,2), &wsaData ));

		socket_ = socket(PF_INET, SOCK_DGRAM, IPPROTO_UDP );
		unsigned long mode = 1;
		BOOST_CHECK_EQUAL(0, ioctlsocket(socket_, FIONBIO , &mode));

		set_socket(socket_);
		set_tftp_server(SERVER_ADDR, TFTP_PORT);
		set_allocation_size(ALLOCATION_SIZE);

		memcpy(buff1, BUFF, READ_SEG_SIZE);
		memcpy(buff1+READ_SEG_SIZE, BUFF, READ_SEG_SIZE);
	}

	~TFTP_tester() {
		WSACleanup();
	}

	static const char SERVER_ADDR[];
	static const int TFTP_PORT = 69;


	static const xtvfsFile FH = 10;
	static const char FILE_NAME[];
	static const char FILE_MODE[];
	static const long NUM_BYTES = 0xFF;
	static const LBA START_LBA = 0xFFF0;
	static const LBA LAST_BLOCK_LBA = 0xA0000;
	static const long ALLOCATION_SIZE = 48 * 512;
	static const long FILE_SIZE = 2 * ALLOCATION_SIZE;
	static const short READ_SEG_SIZE = 0x2000;
	static const short WRITE_SEG_SIZE = 0x4000;
	static const short SECTOR_SIZE = 512;
	static const short READ_SECTOR_COUNT = (READ_SEG_SIZE+SECTOR_SIZE-1)/SECTOR_SIZE;
	static const short WRITE_SECTOR_COUNT = (WRITE_SEG_SIZE+SECTOR_SIZE-1)/SECTOR_SIZE;
	static char buff1[WRITE_SEG_SIZE];
	static const char BUFF[READ_SEG_SIZE];


	static XI64 startOffset;
	static XI64 numBytes;
	static XI64 allocationSize;
	static XI64 fileSize;
	static XI64 lastBlockSize;

	int socket_;
};

const char TFTP_tester::SERVER_ADDR[] = "127.0.0.1";

const char TFTP_tester::FILE_NAME[] = "sendfile.test";
const char TFTP_tester::FILE_MODE[] = "octet";
const char TFTP_tester::BUFF[] = "ABCDEF";
char TFTP_tester::buff1[];

XI64 TFTP_tester::startOffset;
XI64 TFTP_tester::numBytes;
XI64 TFTP_tester::allocationSize;
XI64 TFTP_tester::fileSize;
XI64 TFTP_tester::lastBlockSize;

struct sockaddr_in from_send;
using namespace bmock;

BMOCK_TEST(TFTP_tester, testSendfile_vfs_ok) {
	LBA lba = START_LBA;
	BMOCK_EXPECT_RETURN(XTVFS_SUCCEED, XTVFS_GetContiguousAllocatedBlocks(FH, &startOffset, in_out_raw_mem(&allocationSize, &allocationSize), &lba, 0));
	BMOCK_EXPECT_RETURN(XTVFS_SUCCEED, XTVFS_GetSize(FH, &fileSize));
	for(lba = START_LBA; (lba-START_LBA)*SECTOR_SIZE < ALLOCATION_SIZE; lba += READ_SECTOR_COUNT) {
		BMOCK_EXPECT_RETURN(XSTATUS_OK, XHddLowRead(0, lba, (void*)out_raw_mem(buff1, READ_SEG_SIZE), READ_SECTOR_COUNT));
	}

	lba = LAST_BLOCK_LBA;
	BMOCK_EXPECT_RETURN(XTVFS_SUCCEED, XTVFS_GetContiguousAllocatedBlocks(FH, &allocationSize, in_out_raw_mem(&allocationSize, &allocationSize), &lba, 0));
	BMOCK_EXPECT_RETURN(XTVFS_SUCCEED, XTVFS_GetSize(FH, &fileSize));
	for(lba = LAST_BLOCK_LBA; (lba-LAST_BLOCK_LBA)*SECTOR_SIZE < ALLOCATION_SIZE; lba += READ_SECTOR_COUNT) {
		BMOCK_EXPECT_RETURN(XSTATUS_OK, XHddLowRead(0, lba, (void*)out_raw_mem(buff1, READ_SEG_SIZE), READ_SECTOR_COUNT));
	}

	lba = -1;
	BMOCK_EXPECT_RETURN(XTVFS_E_EOF, XTVFS_GetContiguousAllocatedBlocks(FH, &fileSize, in_out_raw_mem(&allocationSize, &startOffset), &lba, 0));
	BMOCK_EXPECT_RETURN(XTVFS_SUCCEED, XTVFS_GetSize(FH, &fileSize));
	BMOCK_EXPECT_RETURN(XTVFS_E_EOF, XTVFS_GetContiguousAllocatedBlocks(FH, &fileSize, in_out_raw_mem(&allocationSize, &startOffset), &lba, 0));
	BMOCK_EXPECT_RETURN(XTVFS_SUCCEED, XTVFS_GetSize(FH, &fileSize));

	BMOCK_REPLAY;
	sendfile(FH, FILE_NAME, FILE_MODE, XTRUE);
	BMOCK_VERIFY;
}


BMOCK_TEST(TFTP_tester, testRecvfile_vfs_ok) {
	LBA lba = START_LBA;
	BMOCK_EXPECT_RETURN(XTVFS_SUCCEED, XTVFS_GetFreeContiguousBlocks(FH, &allocationSize, &lba, 0));
	for(lba = START_LBA; (lba-START_LBA)*SECTOR_SIZE < ALLOCATION_SIZE; lba += WRITE_SECTOR_COUNT) {
		BMOCK_EXPECT_RETURN(XSTATUS_OK, XHddLowWrite(0, lba, (void*)buff1, WRITE_SECTOR_COUNT));
	}

	lba = LAST_BLOCK_LBA;
	BMOCK_EXPECT_RETURN(XTVFS_SUCCEED, XTVFS_GetFreeContiguousBlocks(FH, &allocationSize, &lba, 0));
	BMOCK_EXPECT_RETURN(XSTATUS_OK, XHddLowWrite(0, lba, (void*)buff1, WRITE_SECTOR_COUNT));
	BMOCK_EXPECT_RETURN(XTVFS_SUCCEED, XTVFS_SetSize(FH, &fileSize));

	BMOCK_REPLAY;
	recvfile(FH, FILE_NAME, FILE_MODE, 0, XTRUE);
	BMOCK_VERIFY;
}




BMOCK_TEST(TFTP_tester, testXI64) {
	XI64 xi1;
	XI64 xi2;
	BOOST_CHECK_NO_THROW(XI64SetLong(&xi1, 0x1, 0x2));
	BOOST_CHECK_NO_THROW(XI64SetLong(&xi2, 0x2, 0x1));
	
	XBOOL retval;
	BOOST_CHECK_NO_THROW(retval = XI64GE(&xi2, &xi1));
	BOOST_CHECK_EQUAL(XTRUE, retval);

	BOOST_CHECK_NO_THROW(retval = XI64GE(&xi1, &xi1));
	BOOST_CHECK_EQUAL(XTRUE, retval);

}


