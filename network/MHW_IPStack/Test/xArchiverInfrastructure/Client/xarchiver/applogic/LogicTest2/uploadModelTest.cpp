#include "stdafx.h"

using namespace xArchiver;

struct UploadModel_tester {
	UploadModel_tester(): 
		msgUpReq(SESSION_ID, MSG_UPLOAD_REQUEST), 
		msgUploadAck(SESSION_ID, MSG_ACK),
		msgUploadMetadataAck(SESSION_ID, MSG_ACK),
		msgUploadChunk(SESSION_ID, MSG_UPLOAD_CHUNK),
		msgUploadMetadata(SESSION_ID, MSG_UPLOAD_METADATA),
		msgDownloadChunk(SESSION_ID, MSG_DOWNLOAD_CHUNK),
		msgDownloadMetadata(SESSION_ID, MSG_DOWNLOAD_METADATA),
		cp3(NULL,0), cp4("127.0.0.1", CLIENT_UPLOAD_PORT),
		cp5("127.0.0.1", CLIENT_DOWNLOAD_PORT),
		listener(NULL) {

			msgUploadChunk.setULongProp(PROP_SERVER_ADDR, TFTP_SERVER_ADDR);
			msgUploadChunk.setUShortProp(PROP_SERVER_PORT, TFTP_SERVER_PORT);
			msgUploadChunk.setStringProp(PROP_SERVER_FOLDER, Message::strDuplicate(TFTP_FULL_PATH));

			msgUploadMetadata.setULongProp(PROP_SERVER_ADDR, TFTP_SERVER_ADDR);
			msgUploadMetadata.setUShortProp(PROP_SERVER_PORT, TFTP_SERVER_PORT);
			msgUploadMetadata.setStringProp(PROP_SERVER_FOLDER, Message::strDuplicate(TFTP_SERVER_FOLDER));

			msgDownloadChunk.setULongProp(PROP_SERVER_ADDR, TFTP_SERVER_ADDR);
			msgDownloadChunk.setUShortProp(PROP_SERVER_PORT, TFTP_SERVER_PORT);
			msgDownloadChunk.setStringProp(PROP_SERVER_FOLDER, Message::strDuplicate(TFTP_FULL_PATH));

			msgDownloadMetadata.setULongProp(PROP_SERVER_ADDR, TFTP_SERVER_ADDR);
			msgDownloadMetadata.setUShortProp(PROP_SERVER_PORT, TFTP_SERVER_PORT);
			msgDownloadMetadata.setStringProp(PROP_SERVER_FOLDER, Message::strDuplicate(METADATA1_SERVER_PATH));

	}

	static const tSessionID SESSION_ID = 0x1234;
	Message msgUpReq;
	Message msgUploadAck;
	Message msgUploadMetadataAck;
	Message msgUploadChunk;
	Message msgUploadMetadata;
	Message msgDownloadChunk;
	Message msgDownloadMetadata;

	ConnPoint cp1;
	ConnPoint cp2;

	ConnPoint cp3;
	ConnPoint cp4;
	ConnPoint cp5;

	Connection* pCon1;
	Connection* pCon2;
	Connection* pCon3;
	
	static char CONTENT_FILE_NAME[XTVFSAdapter::MAX_PATH_LENGTH];
	static char CONTENT_FOLDER[XTVFSAdapter::MAX_PATH_LENGTH];
	static char CONTENT_FULL_PATH[];
	static const unsigned char METADATA1_FULL_PATH[];
	static const unsigned char METADATA1_SERVER_PATH[];
	static const unsigned char METADATA2_FULL_PATH[];
	static const unsigned char METADATA2_SERVER_PATH[];

	static const unsigned long TFTP_SERVER_ADDR = 0x1020304;
	static const char TFTP_SERVER_ADDR_STR[];
	static const unsigned long TFTP_SERVER_PORT = 69;
	static const unsigned char TFTP_SERVER_FOLDER[];
	static const unsigned char TFTP_FULL_PATH[];
	static const unsigned long FILE_SIZE = 10000000;

	static const unsigned short SERVICE_ID = 0xABCD;
	static const unsigned long NOMINAL_TIME = 0xEF012345;
	static const unsigned char CONTENT_ID[];

	TFTPAdapter* pTftp;
	TransferMonitor* listener;
};

const char UploadModel_tester::TFTP_SERVER_ADDR_STR[] = "4.3.2.1";

//TODO: fix server paths back to / when server is ready
char UploadModel_tester::CONTENT_FILE_NAME[] = "sdfsdf.str";
char UploadModel_tester::CONTENT_FOLDER[] = "sdfdsfsd\\sdfsd";
char UploadModel_tester::CONTENT_FULL_PATH[] = "sdfdsfsd\\sdfsd\\sdfsdf.str";
const unsigned char UploadModel_tester::TFTP_SERVER_FOLDER[] = "aaa\\bbb";
const unsigned char UploadModel_tester::METADATA1_FULL_PATH[] = "sdfdsfsd\\sdfsd\\sdfsdf.xmi";
const unsigned char UploadModel_tester::METADATA1_SERVER_PATH[] = "aaa\\bbb\\sdfsdf.xmi";
const unsigned char UploadModel_tester::METADATA2_FULL_PATH[] = "sdfdsfsd\\sdfsd\\qweqwe.xmv";
const unsigned char UploadModel_tester::METADATA2_SERVER_PATH[] = "aaa\\bbb\\qweqwe.xmv";
const unsigned char UploadModel_tester::TFTP_FULL_PATH[] = "aaa\\bbb\\SHARED.str";
const unsigned char UploadModel_tester::CONTENT_ID[] = "ABCD_EF012345";

static tXCatalogHandle CATALOG_HANDLE = (tXCatalogHandle)0x1234;
static tXProgramHandle PROGRAM_HANDLE = 0x5678;

struct UploadModel_testerNew : UploadModel_tester {
	UploadModel_testerNew() {
		BOOST_CHECK_NO_THROW(pUploadListener = new TransferCompletionListenerMock());
		BOOST_CHECK_NO_THROW(pDownloadListener = new TransferCompletionListenerMock());
		BOOST_CHECK_NO_THROW(pMod = new UploadModel());
		BOOST_CHECK_NO_THROW(pMod->setUploadCompletionListener(pUploadListener));
		BOOST_CHECK_NO_THROW(pMod->setDownloadCompletionListener(pDownloadListener));
		BOOST_CHECK_NO_THROW(pMod->setSessionID(SESSION_ID));
		BOOST_CHECK_NO_THROW(pMod->setLocalFolder((unsigned char*)CONTENT_FOLDER));
		BOOST_CHECK_NO_THROW(pMod->setActiveEntry((unsigned long)CATALOG_HANDLE, PROGRAM_HANDLE));
	}
	~UploadModel_testerNew() {
		BOOST_CHECK_NO_THROW(delete listener);  
		BOOST_CHECK_NO_THROW(delete pUploadListener);	
		BOOST_CHECK_NO_THROW(delete pDownloadListener);	
		BOOST_CHECK_NO_THROW(delete pMod);
	}

	CompletionListener* pUploadListener;
	CompletionListener* pDownloadListener;
	UploadModel* pMod;
	char* tmp_ptr;
};

BMOCK_TEST(UploadModel_testerNew, testUploadModel_startChunkUpload) {
	tmp_ptr = CONTENT_FULL_PATH;

	BMOCK_EXPECT_RETURN(true, PscAdapter::setArchiveStatus(CATALOG_HANDLE, PROGRAM_HANDLE, E_UPLOADING, E_START_UPLOAD));
	BMOCK_EXPECT_RETURN(true, XTVFSAdapter::changeDirectory(CONTENT_FOLDER));
	BMOCK_EXPECT_RETURN(true, XTVFSAdapter::getContentFilename(&tmp_ptr));
	//BMOCK_EXPECT(pTftp = new TFTPAdapter(TFTP_SERVER_ADDR_STR, 69));
	//BMOCK_EXPECT(listener = new TransferMonitor(5, (unsigned long)CATALOG_HANDLE, PROGRAM_HANDLE));
	//BMOCK_EXPECT(pTftp->setProgressListener(listener));
	//BMOCK_EXPECT_RETURN(true, pTftp->sendfile(CONTENT_FULL_PATH, (const char *)TFTP_FULL_PATH));
	//BMOCK_EXPECT(delete pTftp);
	BMOCK_EXPECT(pUploadListener->notify(pMod));

	BMOCK_REPLAY;

	BOOST_CHECK_NO_THROW(pMod->setOperation(OP_UPLOAD));
	BOOST_CHECK_NO_THROW(pMod->startChunkUpload(msgUploadChunk));

	BMOCK_VERIFY;
}



BMOCK_TEST(UploadModel_testerNew, testUploadModel_startMetadataUpload) {

	BMOCK_EXPECT_RETURN(true, PscAdapter::setArchiveStatus(CATALOG_HANDLE, PROGRAM_HANDLE, E_UPLOADING, E_START_UPLOAD));
	BMOCK_EXPECT_RETURN(true, XTVFSAdapter::changeDirectory(CONTENT_FOLDER));

	char* tmp_ptr = (char*)METADATA1_FULL_PATH;
	BMOCK_EXPECT_RETURN(true, XTVFSAdapter::getNextMetadataFilename(&tmp_ptr));
	BMOCK_EXPECT(pTftp = new TFTPAdapter((char*)TFTP_SERVER_ADDR_STR, 69));

	BMOCK_EXPECT(listener = new TransferMonitor(5, (unsigned long)CATALOG_HANDLE, PROGRAM_HANDLE));
	BMOCK_EXPECT(pTftp->setProgressListener(listener));
	BMOCK_EXPECT_RETURN(true, pTftp->sendfile((char*)METADATA1_FULL_PATH, (char*)METADATA1_SERVER_PATH));
	BMOCK_EXPECT(delete pTftp);
	delete listener;  

	tmp_ptr = (char*)METADATA2_FULL_PATH;
	BMOCK_EXPECT_RETURN(true, XTVFSAdapter::getNextMetadataFilename(&tmp_ptr));
	BMOCK_EXPECT(pTftp = new TFTPAdapter((char*)TFTP_SERVER_ADDR_STR, 69));
	BMOCK_EXPECT(listener = new TransferMonitor(5, (unsigned long)CATALOG_HANDLE, PROGRAM_HANDLE));
	BMOCK_EXPECT(pTftp->setProgressListener(listener));
	BMOCK_EXPECT_RETURN(true, pTftp->sendfile((char*)METADATA2_FULL_PATH, (char*)METADATA2_SERVER_PATH));
	BMOCK_EXPECT(delete pTftp);

	tmp_ptr = NULL;
	BMOCK_EXPECT_RETURN(false, XTVFSAdapter::getNextMetadataFilename(&tmp_ptr));
	BMOCK_EXPECT(pUploadListener->notify(pMod));

	BMOCK_REPLAY;

	BOOST_CHECK_NO_THROW(pMod->setOperation(OP_UPLOAD));
	BOOST_CHECK_NO_THROW(pMod->startMetadataUpload(msgUploadMetadata));

	BMOCK_VERIFY;
}


BMOCK_TEST(UploadModel_testerNew, testUploadModel_startDownload) {

	BMOCK_EXPECT_RETURN(true, PscAdapter::setArchiveStatus(CATALOG_HANDLE, PROGRAM_HANDLE, E_DOWNLOADING, E_START_DOWNLOAD));
	
	BMOCK_EXPECT_RETURN(true, XTVFSAdapter::changeDirectory(CONTENT_FOLDER));
	char* tmp_ptr = CONTENT_FULL_PATH;
	BMOCK_EXPECT_RETURN(true, XTVFSAdapter::getContentFilename(&tmp_ptr));
	unsigned long fileSize = FILE_SIZE;
	BMOCK_EXPECT_RETURN(true, PscAdapter::getFileSize(CATALOG_HANDLE, PROGRAM_HANDLE, &fileSize));
	BMOCK_EXPECT(listener = new TransferMonitor(FILE_SIZE,5, (unsigned long)CATALOG_HANDLE, PROGRAM_HANDLE));
	//BMOCK_EXPECT(pTftp = new TFTPAdapter((char*)TFTP_SERVER_ADDR_STR, 69));
	//BMOCK_EXPECT(pTftp->setProgressListener(listener));
	//BMOCK_EXPECT_RETURN(true, pTftp->recvfile((char*)CONTENT_FULL_PATH, (char*)TFTP_FULL_PATH));
	//BMOCK_EXPECT(delete pTftp);
	BMOCK_EXPECT(pDownloadListener->notify(pMod));

	BMOCK_EXPECT(pTftp = new TFTPAdapter((char*)TFTP_SERVER_ADDR_STR, 69));
	BMOCK_EXPECT(pTftp->setProgressListener(NULL));
	BMOCK_EXPECT_RETURN(true, pTftp->recvfile((char*)METADATA1_FULL_PATH, (char*)METADATA1_SERVER_PATH));
	BMOCK_EXPECT(delete pTftp);
	BMOCK_EXPECT(pDownloadListener->notify(pMod));

	BMOCK_REPLAY;

	BOOST_CHECK_NO_THROW(pMod->setOperation(OP_DOWNLOAD));
	BOOST_CHECK_NO_THROW(pMod->startChunkDownload(msgDownloadChunk));
	BOOST_CHECK_NO_THROW(pMod->startMetadataDownload(msgDownloadMetadata));

	BMOCK_VERIFY;
}


BMOCK_TEST(UploadModel_testerNew, testUploadModel_getContentID) {
	unsigned char buff[UploadModel::MAX_CONTENT_ID_LENGTH];

	BOOST_CHECK_NO_THROW(UploadModel::getContentID(SERVICE_ID, NOMINAL_TIME, buff));
	int cmpRes;
	BOOST_CHECK_NO_THROW(cmpRes = strcmp((char*)CONTENT_ID, (char*)buff));
	BOOST_CHECK_EQUAL(0, cmpRes);
}