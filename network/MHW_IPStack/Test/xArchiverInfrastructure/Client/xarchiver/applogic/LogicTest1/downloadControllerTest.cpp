#include "stdafx.h"

using namespace xArchiver;

struct DownloadController_tester: public ControllerTester {
	DownloadController_tester(): 
		msgDownloadChunk(SESSION_ID, MSG_DOWNLOAD_CHUNK),
		msgDownloadMetadata(SESSION_ID, MSG_DOWNLOAD_METADATA),
		msgAck(SESSION_ID, MSG_ACK),
		msgSessionComplete(SESSION_ID, MSG_SESSION_COMPLETE) {

		msgDownloadChunk.setULongProp(PROP_SERVER_ADDR, SERVER_ADDR);
		msgDownloadChunk.setUShortProp(PROP_SERVER_PORT, SERVER_PORT);
		msgDownloadChunk.setStringProp(PROP_SERVER_FOLDER, Message::strDuplicate(SERVER_PATH1));

		msgDownloadMetadata.setULongProp(PROP_SERVER_ADDR, SERVER_ADDR);
		msgDownloadMetadata.setUShortProp(PROP_SERVER_PORT, SERVER_PORT);
		msgDownloadMetadata.setStringProp(PROP_SERVER_FOLDER, Message::strDuplicate(SERVER_PATH1));

		BOOST_CHECK_NO_THROW(pCtr = new DownloadController(*pModel, *pView));
	}

	~DownloadController_tester() {
		BOOST_CHECK_NO_THROW(delete pCtr);
	}

	static const tSessionID SESSION_ID = 0x1234;
	static const unsigned long SERVER_ADDR = 0x1020304;
	static const unsigned long SERVER_PORT = 69;
	static const unsigned char SERVER_PATH1[];

	DownloadController* pCtr;

	Message msgDownloadChunk;
	Message msgDownloadMetadata;
	Message msgAck;
	Message msgSessionComplete;
};

const unsigned char DownloadController_tester::SERVER_PATH1[] = "test/folder/file.str";

BMOCK_TEST(DownloadController_tester, testDownloadController_NormalSequence) {

	BMOCK_EXPECT(pv->sendMetadataDownloadAck());
	BMOCK_EXPECT(pm->startMetadataDownload(msgDownloadMetadata));
	BMOCK_EXPECT(pv->sendMetadataDownloadCompleteAck());

	BMOCK_EXPECT(pv->sendMetadataDownloadAck());
	BMOCK_EXPECT(pm->startMetadataDownload(msgDownloadMetadata));
	BMOCK_EXPECT(pv->sendMetadataDownloadCompleteAck());

	BMOCK_EXPECT(pv->sendChunkDownloadAck());
	BMOCK_EXPECT(pm->startChunkDownload(msgDownloadChunk));
	BMOCK_EXPECT(pv->sendChunkDownloadCompleteAck());

	BMOCK_EXPECT(pv->sendChunkDownloadAck());
	BMOCK_EXPECT(pm->startChunkDownload(msgDownloadChunk));
	BMOCK_EXPECT(pv->sendChunkDownloadCompleteAck());

	BMOCK_EXPECT(pv->sendSessionCompleteAck());
	BMOCK_EXPECT(pm->setSessionID(0xFFFF));
	BMOCK_EXPECT(pm->setPSCStatus(E_ARCH_LOCAL));
	
	BMOCK_REPLAY;

	pCtr->handle(msgDownloadMetadata);
	pCtr->handle(msgAck);
	pCtr->handle(msgDownloadMetadata);
	pCtr->handle(msgAck);
	pCtr->handle(msgDownloadChunk);
	pCtr->handle(msgAck);
	pCtr->handle(msgDownloadChunk);
	pCtr->handle(msgAck);
	pCtr->handle(msgSessionComplete);

	BMOCK_VERIFY;
}
