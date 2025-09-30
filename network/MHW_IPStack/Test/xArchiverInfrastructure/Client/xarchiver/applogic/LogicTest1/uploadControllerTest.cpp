#include "stdafx.h"

#include "uploadController.h"
#include "uploadModel.h"

using namespace xArchiver;

struct UploadController_tester :  ControllerTester {
	UploadController_tester():
		ControllerTester(),
		msgUploadMetadata(SESSION_ID, MSG_UPLOAD_METADATA),
		msgUploadChunk(SESSION_ID, MSG_UPLOAD_CHUNK),
		msgAck(SESSION_ID, MSG_ACK),
		msgSessionComplete(SESSION_ID, MSG_SESSION_COMPLETE) {

			msgUploadMetadata.setULongProp(PROP_SERVER_ADDR, SERVER_ADDR);
			msgUploadMetadata.setUShortProp(PROP_SERVER_PORT, SERVER_PORT);
			msgUploadMetadata.setStringProp(PROP_SERVER_FOLDER, Message::strDuplicate(SERVER_FOLDER));

			msgUploadChunk.setULongProp(PROP_SERVER_ADDR, SERVER_ADDR);
			msgUploadChunk.setUShortProp(PROP_SERVER_PORT, SERVER_PORT);
			msgUploadChunk.setStringProp(PROP_SERVER_FOLDER, Message::strDuplicate(SERVER_FOLDER));

			BOOST_CHECK_NO_THROW(pCtr = new UploadController(*pModel, *pView));
	}

	~UploadController_tester() {
		BOOST_CHECK_NO_THROW(delete pCtr);
	}

	static const tSessionID SESSION_ID = 0x1234;
	static const unsigned long SERVER_ADDR = 0x1020304;
	static const unsigned long SERVER_PORT = 69;
	static const unsigned char SERVER_FOLDER[];

	UploadController* pCtr;

	Message msgUploadMetadata;
	Message msgUploadChunk;
	Message msgAck;
	Message msgSessionComplete;
};

const unsigned char UploadController_tester::SERVER_FOLDER[] = "test/folder";

BMOCK_TEST(UploadController_tester, testUploadController_ContentSequence) {

	BMOCK_EXPECT(pv->sendMetadataUploadAck());
	BMOCK_EXPECT(pm->startMetadataUpload(msgUploadMetadata));
	BMOCK_EXPECT(pv->sendMetadataUploadCompleteAck());

	BMOCK_EXPECT(pv->sendSessionCompleteAck());
	BMOCK_EXPECT(pm->setSessionID(0xFFFF));
	BMOCK_EXPECT(pm->setPSCStatus(E_ARCH_LOCAL));

	BMOCK_REPLAY;

	pCtr->handle(msgUploadMetadata);
	pCtr->handle(msgAck);
	pCtr->handle(msgSessionComplete);

	BMOCK_VERIFY;
}


BMOCK_TEST(UploadController_tester, testUploadController_MetadataAndContentSequence) {

	BMOCK_EXPECT(pv->sendChunkUploadAck());
	BMOCK_EXPECT(pm->startChunkUpload(msgUploadChunk));
	BMOCK_EXPECT(pv->sendChunkUploadCompleteAck());

	BMOCK_EXPECT(pv->sendChunkUploadAck());
	BMOCK_EXPECT(pm->startChunkUpload(msgUploadChunk));
	BMOCK_EXPECT(pv->sendChunkUploadCompleteAck());

	BMOCK_EXPECT(pv->sendMetadataUploadAck());
	BMOCK_EXPECT(pm->startMetadataUpload(msgUploadMetadata));
	BMOCK_EXPECT(pv->sendMetadataUploadCompleteAck());

	BMOCK_EXPECT(pv->sendSessionCompleteAck());
	BMOCK_EXPECT(pm->setSessionID(0xFFFF));
	BMOCK_EXPECT(pm->setPSCStatus(E_ARCH_LOCAL));

	BMOCK_REPLAY;

	pCtr->handle(msgUploadChunk);
	pCtr->handle(msgAck);
	pCtr->handle(msgUploadChunk);
	pCtr->handle(msgAck);
	pCtr->handle(msgUploadMetadata);
	pCtr->handle(msgAck);
	pCtr->handle(msgSessionComplete);

	BMOCK_VERIFY;
}


