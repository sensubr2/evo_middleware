#include "stdafx.h"
#include <XTVFSAdapter.h>

using namespace xArchiver;
using namespace bmock;

class TestListener : public TFTPProgressListener {
public:
	virtual void notify(unsigned long byteCount) {
	}
};


struct TFTPAdapter_tester {
	static char TFTP_SERVER[32];
	static int  TFTP_PORT;
	static unsigned short HOST_TFTP_PORT;
	static char CONTENT_FILENAME[XTVFSAdapter::MAX_PATH_LENGTH];
	static char TARGET_DIR[XTVFSAdapter::MAX_PATH_LENGTH];
	static char CONTENT_TARGET_FILENAME[XTVFSAdapter::MAX_PATH_LENGTH];
	static char CONTENT_FILENAME1[XTVFSAdapter::MAX_PATH_LENGTH];
	static char TARGET_DIR1[XTVFSAdapter::MAX_PATH_LENGTH];
	static tFileHandle FILE_HANDLE;
	static int TFTP_SOCKET;
	static unsigned long TFTP_SERVER_ADDRESS;
	static char METADATA_FILENAME[XTVFSAdapter::MAX_PATH_LENGTH];
	static char METADATA_TARGET_FILENAME[XTVFSAdapter::MAX_PATH_LENGTH];
	static TestListener listener;
};

int  TFTPAdapter_tester::TFTP_PORT = 1532;
unsigned short TFTPAdapter_tester::HOST_TFTP_PORT = 3215;
char TFTPAdapter_tester::TFTP_SERVER[] = "10.63.24.31";
char TFTPAdapter_tester::CONTENT_FILENAME[] = "abcde.str";
char TFTPAdapter_tester::TARGET_DIR[] = "asdas\\trun";
char TFTPAdapter_tester::CONTENT_TARGET_FILENAME[] = "asdas\\trun\\abcde.str";
char TFTPAdapter_tester::CONTENT_FILENAME1[] = "trun\\abcde.str";
char TFTPAdapter_tester::TARGET_DIR1[] = "asdas\\trun\\";
tFileHandle TFTPAdapter_tester::FILE_HANDLE = 23542;
int TFTPAdapter_tester::TFTP_SOCKET = 23452;
unsigned long TFTPAdapter_tester::TFTP_SERVER_ADDRESS = 234239;
char TFTPAdapter_tester::METADATA_FILENAME[] = "sadas\\asdas.e";
char TFTPAdapter_tester::METADATA_TARGET_FILENAME[] = "asdas\\trun\\asdas.e";
TestListener TFTPAdapter_tester::listener;

void tftpConstructorBehaviour() {
	BMOCK_EXPECT(set_tftp_server(TFTPAdapter_tester::TFTP_SERVER, 1532));
}

void check_getTargetFilename(char* filename, char* targetdir) {
	BMOCK_REPLAY;

	TFTPAdapter tftp(TFTPAdapter_tester::TFTP_SERVER, TFTPAdapter_tester::TFTP_PORT);
	char targetFilename[XTVFSAdapter::MAX_PATH_LENGTH];
	BOOST_CHECK_NO_THROW(tftp.getTargetFilename(filename, targetdir, targetFilename));
	BOOST_CHECK(!strcmp(targetFilename, TFTPAdapter_tester::CONTENT_TARGET_FILENAME));

	BMOCK_VERIFY;
}

BMOCK_TEST(TFTPAdapter_tester, testTFTPAdapter_getTargetFilename_nofiledir_noendslash) {
	BMOCK_EXPECT_RETURN((int)TFTPAdapter_tester::TFTP_SOCKET, Connection::createAsyncUdpSocket());
	BMOCK_EXPECT(set_socket(TFTPAdapter_tester::TFTP_SOCKET));
	tftpConstructorBehaviour();
	check_getTargetFilename(CONTENT_FILENAME, TARGET_DIR);
}

BMOCK_TEST(TFTPAdapter_tester, testTFTPAdapter_getTargetFilename_yesfiledir_noendslash) {
	tftpConstructorBehaviour();
	check_getTargetFilename(CONTENT_FILENAME1, TARGET_DIR);
}

BMOCK_TEST(TFTPAdapter_tester, testTFTPAdapter_getTargetFilename_nofiledir_yesendslash) {
	tftpConstructorBehaviour();
	check_getTargetFilename(CONTENT_FILENAME, TARGET_DIR1);
}

BMOCK_TEST(TFTPAdapter_tester, testTFTPAdapter_getTargetFilename_yesfiledir_yesendslash) {
	tftpConstructorBehaviour();
	check_getTargetFilename(CONTENT_FILENAME1, TARGET_DIR1);
}

void sendBehaviour(char* filename, bool isContent, char* targetfile) {
	BMOCK_EXPECT_RETURN(true, XTVFSAdapter::openFile(filename, &TFTPAdapter_tester::FILE_HANDLE));
	BMOCK_EXPECT(set_tftp_server(TFTPAdapter_tester::TFTP_SERVER, 1532));
	BMOCK_EXPECT(tftp_sendfile(TFTPAdapter_tester::FILE_HANDLE, targetfile, "octet"));
	BMOCK_EXPECT_RETURN(true, XTVFSAdapter::closeFile(TFTPAdapter_tester::FILE_HANDLE));
	
	BMOCK_REPLAY;

	bool status;
	TFTPAdapter tftp(TFTPAdapter_tester::TFTP_SERVER, TFTPAdapter_tester::TFTP_PORT);
	BOOST_CHECK_NO_THROW(status = tftp.sendfile(filename, targetfile));
	BOOST_CHECK(status);

	BMOCK_VERIFY;
}

BMOCK_TEST(TFTPAdapter_tester, testTFTPAdapter_sendContentFile_OK) {
	tftpConstructorBehaviour();
	sendBehaviour(CONTENT_FILENAME, true, CONTENT_TARGET_FILENAME);
}

BMOCK_TEST(TFTPAdapter_tester, testTFTPAdapter_sendMetadataFile_OK) {
	tftpConstructorBehaviour();
	sendBehaviour(METADATA_FILENAME, false, METADATA_TARGET_FILENAME);
}

void recvBehaviour(char* filename, bool isContent, char* targetfile) {
	BMOCK_EXPECT_RETURN(true, XTVFSAdapter::openCreateFile(filename, &TFTPAdapter_tester::FILE_HANDLE));
	BMOCK_EXPECT(set_tftp_server(TFTPAdapter_tester::TFTP_SERVER, 1532));
	BMOCK_EXPECT(tftp_recvfile(TFTPAdapter_tester::FILE_HANDLE, targetfile, "octet"));
	BMOCK_EXPECT_RETURN(true, XTVFSAdapter::closeFile(TFTPAdapter_tester::FILE_HANDLE));
	
	BMOCK_REPLAY;

	bool status;
	TFTPAdapter tftp(TFTPAdapter_tester::TFTP_SERVER, TFTPAdapter_tester::TFTP_PORT);
	BOOST_CHECK_NO_THROW(status = tftp.recvfile(filename, targetfile));
	BOOST_CHECK(status);

	BMOCK_VERIFY;
}

BMOCK_TEST(TFTPAdapter_tester, testTFTPAdapter_recvContentFile_OK) {
	tftpConstructorBehaviour();
	recvBehaviour(CONTENT_FILENAME, true, CONTENT_TARGET_FILENAME);
}

BMOCK_TEST(TFTPAdapter_tester, testTFTPAdapter_recvMetadataFile_OK) {
	tftpConstructorBehaviour();
	recvBehaviour(METADATA_FILENAME, false, METADATA_TARGET_FILENAME);
}



BMOCK_TEST(TFTPAdapter_tester, testTFTPAdapter_setProgressListener) {
	tftpConstructorBehaviour();

	BMOCK_EXPECT(set_progress_callback(&TFTPcallback, (char*)&listener));
	BMOCK_REPLAY;
		
	
	TFTPAdapter* tftp;
	BOOST_CHECK_NO_THROW(tftp = 
		new TFTPAdapter(TFTPAdapter_tester::TFTP_SERVER, TFTPAdapter_tester::TFTP_PORT));
	BOOST_CHECK_NO_THROW(tftp->setProgressListener(&listener));
	BOOST_CHECK_NO_THROW(NULL);
	BOOST_CHECK_NO_THROW(delete tftp);

	BMOCK_VERIFY;
}
