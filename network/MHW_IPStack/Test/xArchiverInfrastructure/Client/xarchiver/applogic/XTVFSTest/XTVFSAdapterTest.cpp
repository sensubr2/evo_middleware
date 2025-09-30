#include "stdafx.h"

using namespace xArchiver;
using namespace bmock;

struct XTVFSAdapter_tester {
	static char DIRECTORY_NAME[XTVFSAdapter::MAX_PATH_LENGTH];
	static char DIRECTORY_NAME_NEW[XTVFSAdapter::MAX_PATH_LENGTH];
	static int MATCH_FLAGS;
	static char MATCH_PATTERN[32];
	static int MAX_DEPTH;
	static char CONTENT_FILE_NAME[FILENAMESIZE];
	static char CONTENT_FILE_NAME_NEW[FILENAMESIZE];
	static char METADATA_FILE_NAME1[FILENAMESIZE];
	static char METADATA_FILE_NAME2[FILENAMESIZE];
	static tFileHandle FILE_HANDLE;
};

char XTVFSAdapter_tester::DIRECTORY_NAME[] = "abcde/fghij";
char XTVFSAdapter_tester::DIRECTORY_NAME_NEW[] = "llkds/sfdsfsd/rerer";
int XTVFSAdapter_tester::MATCH_FLAGS = XTVFS_MATCH_FILES;
char XTVFSAdapter_tester::MATCH_PATTERN[] = "*.*";
int XTVFSAdapter_tester::MAX_DEPTH = 1;
char XTVFSAdapter_tester::CONTENT_FILE_NAME[] = "wrtsdvc.str";
char XTVFSAdapter_tester::CONTENT_FILE_NAME_NEW[] = "YFLSLA.str";
char XTVFSAdapter_tester::METADATA_FILE_NAME1[] = "wrtsdvc.m1";
char XTVFSAdapter_tester::METADATA_FILE_NAME2[] = "str";
tFileHandle XTVFSAdapter_tester::FILE_HANDLE = 46322;

BMOCK_TEST(XTVFSAdapter_tester, testXTVFSAdapter_changeDirectory_OK) {
	BMOCK_EXPECT_RETURN((XTVFSSTATUS)0,XTVFS_Enumerate(DIRECTORY_NAME, XTVFS_MATCH_FILES, 
		MATCH_PATTERN, MAX_DEPTH, XTVFSAdapter::XTVFSAdapter_FileEnum));
	
	BMOCK_REPLAY;

	bool status;
	BOOST_CHECK_NO_THROW(status = XTVFSAdapter::changeDirectory(DIRECTORY_NAME));
	BOOST_CHECK(status);

	BMOCK_VERIFY;
}

BMOCK_TEST(XTVFSAdapter_tester, testXTVFSAdapter_changeDirectory_Failed_EmptyDir) {
	BMOCK_EXPECT_RETURN((XTVFSSTATUS)0, XTVFS_Enumerate(DIRECTORY_NAME, XTVFS_MATCH_FILES, 
		MATCH_PATTERN, MAX_DEPTH, XTVFSAdapter::XTVFSAdapter_FileEnum));

	BMOCK_REPLAY;

	bool status;
	int result;
	char* contentFilename = NULL;
	char* metadataFilename = NULL;
	BOOST_CHECK_NO_THROW(status = XTVFSAdapter::changeDirectory(DIRECTORY_NAME));
	BOOST_CHECK(status);
	BOOST_CHECK_NO_THROW(status = XTVFSAdapter::getContentFilename(&contentFilename));
	BOOST_CHECK(!status);
	BOOST_CHECK_NO_THROW(status = XTVFSAdapter::getNextMetadataFilename(&metadataFilename));
	BOOST_CHECK(!status);

	BMOCK_VERIFY;
}

BMOCK_TEST(XTVFSAdapter_tester, testXTVFSAdapter_changeDirectory_OK_times) {
	BMOCK_EXPECT_RETURN((XTVFSSTATUS)0, XTVFS_Enumerate(DIRECTORY_NAME, XTVFS_MATCH_FILES, 
		MATCH_PATTERN, MAX_DEPTH, XTVFSAdapter::XTVFSAdapter_FileEnum));
	BMOCK_EXPECT_RETURN((XTVFSSTATUS)0, XTVFS_Enumerate(DIRECTORY_NAME_NEW, XTVFS_MATCH_FILES, 
		MATCH_PATTERN, MAX_DEPTH, XTVFSAdapter::XTVFSAdapter_FileEnum));

	BMOCK_REPLAY;

	bool status;
	int result;
	char* contentFilename = NULL;
	char* metadataFilename = NULL;
	BOOST_CHECK_NO_THROW(status = XTVFSAdapter::changeDirectory(DIRECTORY_NAME));
	BOOST_CHECK(status);
	BOOST_CHECK_NO_THROW(result = XTVFSAdapter::XTVFSAdapter_FileEnum(CONTENT_FILE_NAME, NULL));
	BOOST_CHECK(!result);
	BOOST_CHECK_NO_THROW(status = XTVFSAdapter::getContentFilename(&contentFilename));
	BOOST_CHECK(status);
	BOOST_CHECK_NO_THROW(result = strcmp((char*)CONTENT_FILE_NAME, contentFilename));
	BOOST_CHECK(!result);
	BOOST_CHECK_NO_THROW(status = XTVFSAdapter::changeDirectory(DIRECTORY_NAME_NEW));
	BOOST_CHECK(status);
	BOOST_CHECK_NO_THROW(result = XTVFSAdapter::XTVFSAdapter_FileEnum(CONTENT_FILE_NAME_NEW, NULL));
	BOOST_CHECK(!result);
	BOOST_CHECK_NO_THROW(status = XTVFSAdapter::getContentFilename(&contentFilename));
	BOOST_CHECK(status);
	BOOST_CHECK_NO_THROW(result = strcmp((char*)CONTENT_FILE_NAME_NEW, contentFilename));
	BOOST_CHECK(!result);

	BMOCK_VERIFY;
}

BMOCK_TEST(XTVFSAdapter_tester, testXTVFSAdapter_getContentFilename_OK) {
	BMOCK_EXPECT_RETURN((XTVFSSTATUS)0, XTVFS_Enumerate(DIRECTORY_NAME, XTVFS_MATCH_FILES, 
		MATCH_PATTERN, MAX_DEPTH, XTVFSAdapter::XTVFSAdapter_FileEnum));

	BMOCK_REPLAY;

	bool status;
	int result;
	char* contentFilename = NULL;
	BOOST_CHECK_NO_THROW(status = XTVFSAdapter::changeDirectory(DIRECTORY_NAME));
	BOOST_CHECK(status);
	BOOST_CHECK_NO_THROW(result = XTVFSAdapter::XTVFSAdapter_FileEnum(CONTENT_FILE_NAME, NULL));
	BOOST_CHECK(!result);
	BOOST_CHECK_NO_THROW(status = XTVFSAdapter::getContentFilename(&contentFilename));
	BOOST_CHECK(status);
	BOOST_CHECK_NO_THROW(result = strcmp((char*)CONTENT_FILE_NAME, contentFilename));
	BOOST_CHECK(!result);

	BMOCK_VERIFY;
}

BMOCK_TEST(XTVFSAdapter_tester, testXTVFSAdapter_getContentFilename_Failed_OnlyMetadata) {
	BMOCK_EXPECT_RETURN((XTVFSSTATUS)0, XTVFS_Enumerate(DIRECTORY_NAME, XTVFS_MATCH_FILES, 
		MATCH_PATTERN, MAX_DEPTH, XTVFSAdapter::XTVFSAdapter_FileEnum));

	BMOCK_REPLAY;

	bool status;
	int result;
	char* contentFilename = NULL;
	BOOST_CHECK_NO_THROW(status = XTVFSAdapter::changeDirectory(DIRECTORY_NAME));
	BOOST_CHECK(status);
	BOOST_CHECK_NO_THROW(result = XTVFSAdapter::XTVFSAdapter_FileEnum(METADATA_FILE_NAME1, NULL));
	BOOST_CHECK(!result);
	BOOST_CHECK_NO_THROW(result = XTVFSAdapter::XTVFSAdapter_FileEnum(METADATA_FILE_NAME2, NULL));
	BOOST_CHECK(!result);
	BOOST_CHECK_NO_THROW(status = XTVFSAdapter::getContentFilename(&contentFilename));
	BOOST_CHECK(!status);

	BMOCK_VERIFY;
}

BMOCK_TEST(XTVFSAdapter_tester, testXTVFSAdapter_getMetadataFilename_OK) {
	BMOCK_EXPECT_RETURN((XTVFSSTATUS)0, XTVFS_Enumerate(DIRECTORY_NAME, XTVFS_MATCH_FILES, 
		MATCH_PATTERN, MAX_DEPTH, XTVFSAdapter::XTVFSAdapter_FileEnum));

	BMOCK_REPLAY;

	bool status;
	int result;
	char* metadataFilename = NULL;
	BOOST_CHECK_NO_THROW(status = XTVFSAdapter::changeDirectory(DIRECTORY_NAME));
	BOOST_CHECK(status);
	BOOST_CHECK_NO_THROW(result = XTVFSAdapter::XTVFSAdapter_FileEnum(METADATA_FILE_NAME1, NULL));
	BOOST_CHECK(!result);
	BOOST_CHECK_NO_THROW(result = XTVFSAdapter::XTVFSAdapter_FileEnum(METADATA_FILE_NAME2, NULL));
	BOOST_CHECK(!result);
	BOOST_CHECK_NO_THROW(status = XTVFSAdapter::getNextMetadataFilename(&metadataFilename));
	BOOST_CHECK(status);
	BOOST_CHECK_NO_THROW(result = strcmp((char*)METADATA_FILE_NAME1, metadataFilename));
	BOOST_CHECK(!result);
	BOOST_CHECK_NO_THROW(status = XTVFSAdapter::getNextMetadataFilename(&metadataFilename));
	BOOST_CHECK(status);
	BOOST_CHECK_NO_THROW(result = strcmp((char*)METADATA_FILE_NAME2, metadataFilename));
	BOOST_CHECK(!result);
	BOOST_CHECK_NO_THROW(status = XTVFSAdapter::getNextMetadataFilename(&metadataFilename));
	BOOST_CHECK(!status);

	BMOCK_VERIFY;
}

BMOCK_TEST(XTVFSAdapter_tester, testXTVFSAdapter_getMetadataFilename_Failed_OnlyContent) {
	BMOCK_EXPECT_RETURN((XTVFSSTATUS)0, XTVFS_Enumerate(DIRECTORY_NAME, XTVFS_MATCH_FILES, 
		MATCH_PATTERN, MAX_DEPTH, XTVFSAdapter::XTVFSAdapter_FileEnum));

	BMOCK_REPLAY;

	bool status;
	int result;
	char* metadataFilename = NULL;
	BOOST_CHECK_NO_THROW(status = XTVFSAdapter::changeDirectory(DIRECTORY_NAME));
	BOOST_CHECK(status);
	BOOST_CHECK_NO_THROW(result = XTVFSAdapter::XTVFSAdapter_FileEnum(CONTENT_FILE_NAME, NULL));
	BOOST_CHECK(!result);
	BOOST_CHECK_NO_THROW(status = XTVFSAdapter::getNextMetadataFilename(&metadataFilename));
	BOOST_CHECK(!status);

	BMOCK_VERIFY;
}

BMOCK_TEST(XTVFSAdapter_tester, testXTVFSAdapter_getMetadataAndContentFilename_OK) {
	BMOCK_EXPECT_RETURN((XTVFSSTATUS)0, XTVFS_Enumerate(DIRECTORY_NAME, XTVFS_MATCH_FILES, 
		MATCH_PATTERN, MAX_DEPTH, XTVFSAdapter::XTVFSAdapter_FileEnum));

	BMOCK_REPLAY;

	bool status;
	int result;
	char* contentFilename = NULL;
	char* metadataFilename = NULL;
	BOOST_CHECK_NO_THROW(status = XTVFSAdapter::changeDirectory(DIRECTORY_NAME));
	BOOST_CHECK(status);
	BOOST_CHECK_NO_THROW(result = XTVFSAdapter::XTVFSAdapter_FileEnum(METADATA_FILE_NAME1, NULL));
	BOOST_CHECK(!result);
	BOOST_CHECK_NO_THROW(result = XTVFSAdapter::XTVFSAdapter_FileEnum(METADATA_FILE_NAME2, NULL));
	BOOST_CHECK(!result);
	BOOST_CHECK_NO_THROW(result = XTVFSAdapter::XTVFSAdapter_FileEnum(CONTENT_FILE_NAME, NULL));
	BOOST_CHECK(!result);
	BOOST_CHECK_NO_THROW(status = XTVFSAdapter::getContentFilename(&contentFilename));
	BOOST_CHECK(status);
	BOOST_CHECK_NO_THROW(result = strcmp((char*)CONTENT_FILE_NAME, contentFilename));
	BOOST_CHECK(!result);
	BOOST_CHECK_NO_THROW(status = XTVFSAdapter::getNextMetadataFilename(&metadataFilename));
	BOOST_CHECK(status);
	BOOST_CHECK_NO_THROW(result = strcmp((char*)METADATA_FILE_NAME1, metadataFilename));
	BOOST_CHECK(!result);
	BOOST_CHECK_NO_THROW(status = XTVFSAdapter::getNextMetadataFilename(&metadataFilename));
	BOOST_CHECK(status);
	BOOST_CHECK_NO_THROW(result = strcmp((char*)METADATA_FILE_NAME2, metadataFilename));
	BOOST_CHECK(!result);
	BOOST_CHECK_NO_THROW(status = XTVFSAdapter::getNextMetadataFilename(&metadataFilename));
	BOOST_CHECK(!status);

	BMOCK_VERIFY;
}

BMOCK_TEST(XTVFSAdapter_tester, testXTVFSAdapter_getMetadataFilename_Faild_TooManyFiles) {
	BMOCK_EXPECT_RETURN((XTVFSSTATUS)0, XTVFS_Enumerate(DIRECTORY_NAME, XTVFS_MATCH_FILES, 
		MATCH_PATTERN, MAX_DEPTH, XTVFSAdapter::XTVFSAdapter_FileEnum));

	BMOCK_REPLAY;

	bool status;
	int result;
	char* contentFilename = NULL;
	char* metadataFilename = NULL;
	BOOST_CHECK_NO_THROW(status = XTVFSAdapter::changeDirectory(DIRECTORY_NAME));
	BOOST_CHECK(status);
	BOOST_CHECK_NO_THROW(result = XTVFSAdapter::XTVFSAdapter_FileEnum(METADATA_FILE_NAME1, NULL));
	BOOST_CHECK(!result);
	BOOST_CHECK_NO_THROW(result = XTVFSAdapter::XTVFSAdapter_FileEnum(METADATA_FILE_NAME2, NULL));
	BOOST_CHECK(!result);
	BOOST_CHECK_NO_THROW(result = XTVFSAdapter::XTVFSAdapter_FileEnum(CONTENT_FILE_NAME, NULL));
	BOOST_CHECK(!result);
	BOOST_CHECK_NO_THROW(result = XTVFSAdapter::XTVFSAdapter_FileEnum(METADATA_FILE_NAME1, NULL));
	BOOST_CHECK(!result);
	BOOST_CHECK_NO_THROW(result = XTVFSAdapter::XTVFSAdapter_FileEnum(METADATA_FILE_NAME1, NULL));
	BOOST_CHECK(!result);
	BOOST_CHECK_NO_THROW(result = XTVFSAdapter::XTVFSAdapter_FileEnum(METADATA_FILE_NAME1, NULL));
	BOOST_CHECK(!result);
	BOOST_CHECK_NO_THROW(result = XTVFSAdapter::XTVFSAdapter_FileEnum(METADATA_FILE_NAME1, NULL));
	BOOST_CHECK(!result);
	BOOST_CHECK_NO_THROW(result = XTVFSAdapter::XTVFSAdapter_FileEnum(METADATA_FILE_NAME1, NULL));
	BOOST_CHECK(!result);
	BOOST_CHECK_NO_THROW(result = XTVFSAdapter::XTVFSAdapter_FileEnum(METADATA_FILE_NAME1, NULL));
	BOOST_CHECK(!result);
	BOOST_CHECK_NO_THROW(result = XTVFSAdapter::XTVFSAdapter_FileEnum(METADATA_FILE_NAME1, NULL));
	BOOST_CHECK(!result);
	BOOST_CHECK_NO_THROW(status = XTVFSAdapter::getNextMetadataFilename(&metadataFilename));
	BOOST_CHECK(!status);
	BOOST_CHECK_NO_THROW(status = XTVFSAdapter::getContentFilename(&contentFilename));
	BOOST_CHECK(!status);

	BMOCK_VERIFY;
}

BMOCK_TEST(XTVFSAdapter_tester, testXTVFSAdapter_OpenFile_OK_Content) {
	BMOCK_EXPECT_RETURN(FILE_HANDLE, xar_open(CONTENT_FILE_NAME, O_RDWR));

	BMOCK_REPLAY;

	bool status;
	tFileHandle filehandle;
	BOOST_CHECK_NO_THROW(status = XTVFSAdapter::openFile(CONTENT_FILE_NAME, &filehandle));
	BOOST_CHECK(status);
	BOOST_CHECK(FILE_HANDLE == filehandle);
	
	BMOCK_VERIFY;
}

BMOCK_TEST(XTVFSAdapter_tester, testXTVFSAdapter_OpenFile_OK_Metadata) {
	BMOCK_EXPECT_RETURN(FILE_HANDLE, xar_open(METADATA_FILE_NAME1, O_RDWR));

	BMOCK_REPLAY;

	bool status;
	tFileHandle filehandle;
	BOOST_CHECK_NO_THROW(status = XTVFSAdapter::openFile(METADATA_FILE_NAME1, &filehandle));
	BOOST_CHECK(status);
	BOOST_CHECK(FILE_HANDLE == filehandle);
	
	BMOCK_VERIFY;
}

BMOCK_TEST(XTVFSAdapter_tester, testXTVFSAdapter_OpenCreateFile_OK_Metadata) {
	BMOCK_EXPECT_RETURN(FILE_HANDLE, xar_open(METADATA_FILE_NAME1, O_RDWR | O_CREAT | O_TRUNC));

	BMOCK_REPLAY;

	bool status;
	tFileHandle filehandle;
	BOOST_CHECK_NO_THROW(status = XTVFSAdapter::openCreateFile(METADATA_FILE_NAME1, &filehandle));
	BOOST_CHECK(status);
	BOOST_CHECK(FILE_HANDLE == filehandle);
	
	BMOCK_VERIFY;
}

BMOCK_TEST(XTVFSAdapter_tester, testXTVFSAdapter_OpenFile_Failed) {
	BMOCK_EXPECT_RETURN(-1, xar_open(CONTENT_FILE_NAME, O_RDWR));

	BMOCK_REPLAY;

	bool status;
	tFileHandle filehandle;
	BOOST_CHECK_NO_THROW(status = XTVFSAdapter::openFile(CONTENT_FILE_NAME, &filehandle));
	BOOST_CHECK(!status);
	
	BMOCK_VERIFY;
}

BMOCK_TEST(XTVFSAdapter_tester, testXTVFSAdapter_OpenCreateFile_Failed) {
	BMOCK_EXPECT_RETURN(-1, xar_open(CONTENT_FILE_NAME, O_RDWR | O_CREAT | O_TRUNC));

	BMOCK_REPLAY;

	bool status;
	tFileHandle filehandle;
	BOOST_CHECK_NO_THROW(status = XTVFSAdapter::openCreateFile(CONTENT_FILE_NAME, &filehandle));
	BOOST_CHECK(!status);
	
	BMOCK_VERIFY;
}


BMOCK_TEST(XTVFSAdapter_tester, testXTVFSAdapter_CloseFile_OK) {
	BMOCK_EXPECT_RETURN(0, xar_close(FILE_HANDLE));

	BMOCK_REPLAY;

	bool status;
	tFileHandle filehandle = FILE_HANDLE; 
	BOOST_CHECK_NO_THROW(status = XTVFSAdapter::closeFile(filehandle));
	BOOST_CHECK(status);
	
	BMOCK_VERIFY;
}

BMOCK_TEST(XTVFSAdapter_tester, testXTVFSAdapter_CloseFile_Failed) {
	BMOCK_EXPECT_RETURN(2, xar_close(FILE_HANDLE));

	BMOCK_REPLAY;

	bool status;
	tFileHandle filehandle = FILE_HANDLE;
	BOOST_CHECK_NO_THROW(status = XTVFSAdapter::closeFile(filehandle));
	BOOST_CHECK(!status);
	
	BMOCK_VERIFY;
}

BMOCK_TEST(XTVFSAdapter_tester, testXTVFSAdapter_OpenAndCloseFile_OK) {
	BMOCK_EXPECT_RETURN(FILE_HANDLE, xar_open(METADATA_FILE_NAME1, O_RDWR));
	BMOCK_EXPECT_RETURN(0, xar_close(FILE_HANDLE));

	BMOCK_REPLAY;

	bool status;
	tFileHandle filehandle;
	BOOST_CHECK_NO_THROW(status = XTVFSAdapter::openFile(METADATA_FILE_NAME1, &filehandle));
	BOOST_CHECK(status);
	BOOST_CHECK(FILE_HANDLE == filehandle);
	BOOST_CHECK_NO_THROW(status = XTVFSAdapter::closeFile(filehandle));
	BOOST_CHECK(status);
	
	BMOCK_VERIFY;
}
