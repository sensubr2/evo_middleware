#include "stdafx.h"

#include "msgformat.h"

using namespace xArchiver;

static const unsigned long SESSION_ID = 0x12345678;
static const unsigned short ACK_OP_CODE = MSG_ERROR;
static const unsigned short ACK_DETAILS = 0x1122;

static const int ACK_MSG_LENGTH = 9;
static unsigned char ackBuffer[ACK_MSG_LENGTH];

static unsigned char expectedAckMessage[] = {0, 0x12, 0x34, 0x56, 0x78, 0, 1, 0x11, 0x22};
static unsigned char expectedAckMessageNoDefaults[] = {0, 0x12, 0x34, 0x56, 0x78, 0, 0, 0, 0};

BOOST_AUTO_UNIT_TEST(MessageWriter_writeAck_test) {
	Message msgAck(SESSION_ID, MSG_ACK);
	msgAck.setUShortProp(PROP_ACK_OPCODE, ACK_OP_CODE);
	msgAck.setUShortProp(PROP_ACK_DETAILS, ACK_DETAILS);

	OutputBuff oBuff(ackBuffer, ACK_MSG_LENGTH);
	BuffWriter writer(oBuff);

	bool writeStatus;
	BOOST_CHECK_NO_THROW(writeStatus = MessageWriter::writeMessage(msgAck, writer));
	BOOST_CHECK(writeStatus);
	BOOST_CHECK_EQUAL(ACK_MSG_LENGTH, oBuff.currPos());

	BOOST_CHECK_EQUAL(0, memcmp(ackBuffer, expectedAckMessage, ACK_MSG_LENGTH));

}

BOOST_AUTO_UNIT_TEST(MessageWriter_writeAck_noOptional_test) {
	Message msgAck(SESSION_ID, MSG_ACK);

	OutputBuff oBuff(ackBuffer, ACK_MSG_LENGTH);
	BuffWriter writer(oBuff);

	bool writeStatus;
	BOOST_CHECK_NO_THROW(writeStatus = MessageWriter::writeMessage(msgAck, writer));
	BOOST_CHECK(writeStatus);
	BOOST_CHECK_EQUAL(ACK_MSG_LENGTH, oBuff.currPos());

	BOOST_CHECK_EQUAL(0, memcmp(ackBuffer, expectedAckMessageNoDefaults, ACK_MSG_LENGTH));
}

BOOST_AUTO_UNIT_TEST(MessageWriter_writeAck_smallBuff_test) {
	Message msgAck(SESSION_ID, MSG_ACK);

	OutputBuff oBuff(ackBuffer, ACK_MSG_LENGTH - 3);
	BuffWriter writer(oBuff);

	bool writeStatus;
	BOOST_CHECK_NO_THROW(writeStatus = MessageWriter::writeMessage(msgAck, writer));
	BOOST_CHECK(!writeStatus);
}


static const int UPLOAD_REQ_MSG_LENGTH = 60;
static unsigned char uploadReqBuffer[UPLOAD_REQ_MSG_LENGTH];

BOOST_AUTO_UNIT_TEST(MessageWriter_writeUploadRequest_missingProp_test) {
	Message msgUpReq(SESSION_ID, MSG_UPLOAD_REQUEST);

	OutputBuff oBuff(uploadReqBuffer, UPLOAD_REQ_MSG_LENGTH);
	BuffWriter writer(oBuff);

	bool writeStatus;
	BOOST_CHECK_NO_THROW(writeStatus = MessageWriter::writeMessage(msgUpReq, writer));
	BOOST_CHECK(!writeStatus);
}

static const unsigned short CLIENT_REQ = 0xEEFF;
static const unsigned long NOMINAL_TIME = 0x11223344;
static const unsigned short SERVICE_KEY = 0x5566;
static const unsigned short START_GUARD_TIME = 0x7788;
static const unsigned short END_GUARD_TIME = 0x99AA;
static const unsigned char CONTENT_ID[]="322-223";
static const unsigned char REC_TITLE[]="Matrix";

static unsigned char EXPECTED_UPLOAD_REQ_MSG[] = {
	/* opCode */ 0x10, /* client id */0x12, 0x34, 0x56, 0x78,
	/* client req. id */ 0xEE, 0xFF, 
	/* content id */ 0x7, '3', '2', '2', '-', '2', '2','3',
	/* nominal time*/ 0x11, 0x22, 0x33, 0x44,
	/* service key */ 0x55, 0x66, /* start guard time */ 0x77, 0x88,
	/* end guard time */ 0x99, 0xAA, /* strlen("Matrix") */ 0x6,
	/* "Matrix" */ 'M', 'a', 't', 'r', 'i', 'x',
	/* chunk number */ 0x0, 0x1, 
	/* chunk id */ 0x0, 0x0,
	/* is complete */ 0x0, 0x1
};

static void setUploadRequestProperties(Message& msgUpReq) {
	msgUpReq.setUShortProp(PROP_CLIENT_REQ, CLIENT_REQ);
	msgUpReq.setULongProp(PROP_NOMINAL_TIME, NOMINAL_TIME);
	msgUpReq.setUShortProp(PROP_SERVICE_KEY, SERVICE_KEY);
	msgUpReq.setUShortProp(PROP_START_GUARD_TIME, START_GUARD_TIME);
	msgUpReq.setUShortProp(PROP_END_GUARD_TIME, END_GUARD_TIME);
	msgUpReq.setStringProp(PROP_REC_TITLE, Message::strDuplicate(REC_TITLE));
}

BOOST_AUTO_UNIT_TEST(MessageWriter_writeUploadRequest_OK_test) {
	Message msgUpReq(SESSION_ID, MSG_UPLOAD_REQUEST);
	setUploadRequestProperties(msgUpReq);
	msgUpReq.setUShortProp(PROP_CHUNK_NUM, 1);
	msgUpReq.setUShortProp(PROP_CHUNK_ID, 0);
	msgUpReq.setUShortProp(PROP_CHUNK_COMPLETE, 1);
	msgUpReq.setStringProp(PROP_CONTENT_ID, Message::strDuplicate(CONTENT_ID));

	OutputBuff oBuff(uploadReqBuffer, UPLOAD_REQ_MSG_LENGTH);
	BuffWriter writer(oBuff);

	bool writeStatus;
	BOOST_CHECK_NO_THROW(writeStatus = MessageWriter::writeMessage(msgUpReq, writer));
	BOOST_CHECK(writeStatus);

	unsigned int pos;
	BOOST_CHECK_NO_THROW(pos = oBuff.currPos());
	BOOST_CHECK_EQUAL(sizeof(EXPECTED_UPLOAD_REQ_MSG), pos);

	BOOST_CHECK_EQUAL(0, memcmp(uploadReqBuffer, EXPECTED_UPLOAD_REQ_MSG, pos));
}

static unsigned char DOWNLOAD_REQ_MSG[] = {
	/* opCode */ MSG_DOWNLOAD_REQUEST, 
	/* client id */0x12, 0x34, 0x56, 0x78,
	/* client req. id */ 0xEE, 0xFF, 
	/* content id */ 0x7, '3', '2', '2', '-', '2', '2','3'
};


BOOST_AUTO_UNIT_TEST(MessageWriter_writeDownloadRequest_OK_test) {
	Message msgDownReq(SESSION_ID, MSG_DOWNLOAD_REQUEST);
	msgDownReq.setUShortProp(PROP_CLIENT_REQ, CLIENT_REQ);
	msgDownReq.setStringProp(PROP_CONTENT_ID, Message::strDuplicate(CONTENT_ID));

	OutputBuff oBuff(uploadReqBuffer, UPLOAD_REQ_MSG_LENGTH);
	BuffWriter writer(oBuff);

	bool writeStatus;
	BOOST_CHECK_NO_THROW(writeStatus = MessageWriter::writeMessage(msgDownReq, writer));
	BOOST_CHECK(writeStatus);

	unsigned int pos;
	BOOST_CHECK_NO_THROW(pos = oBuff.currPos());
	BOOST_CHECK_EQUAL(sizeof(DOWNLOAD_REQ_MSG), pos);

	BOOST_CHECK_EQUAL(0, memcmp(uploadReqBuffer, DOWNLOAD_REQ_MSG, pos));
}


static const unsigned char LOCAL_FOLDER[]="testFolder";
static const unsigned long CATALOG_HANDLE = 0xAABBCCDD;
static const unsigned short PROGRAM_HANDLE = 0xEEFF;

static unsigned char EXPECTED_UPLOAD_TRIGGER_MSG[] = {
	/* opCode */ MSG_UPLOAD_TRIGGER, /* client id */0x12, 0x34, 0x56, 0x78,
	/* clent req. id */ 0xEE, 0xFF, /* nominal time*/ 0x11, 0x22, 0x33, 0x44,
	/* service key */ 0x55, 0x66, /* start guard time */ 0x77, 0x88,
	/* end guard time */ 0x99, 0xAA, /* strlen("Matrix") */ 0x6,
	/* "Matrix" */ 0x4D, 0x61, 0x74, 0x72, 0x69, 0x78,
	/* strlen("testFolder") */ 0xA,
	't', 'e', 's', 't', 'F', 'o', 'l', 'd', 'e', 'r',
	/* catalog handle */ 0xAA, 0xBB, 0xCC, 0xDD,
	/* program handle */ 0xEE, 0xFF
};



static void setTriggerProperties(Message& msg) {
	setUploadRequestProperties(msg);
	msg.setStringProp(PROP_LOCAL_FOLDER, Message::strDuplicate(LOCAL_FOLDER));
	msg.setULongProp(PROP_CATALOG_HANDLE, CATALOG_HANDLE);
	msg.setUShortProp(PROP_PROGRAM_HANDLE, PROGRAM_HANDLE);
}

BOOST_AUTO_UNIT_TEST(MessageWriter_writeUploadTrigger_OK_test) {
	Message msgUpTrg(SESSION_ID, MSG_UPLOAD_TRIGGER);
	setTriggerProperties(msgUpTrg);

	OutputBuff oBuff(uploadReqBuffer, UPLOAD_REQ_MSG_LENGTH);
	BuffWriter writer(oBuff);

	bool writeStatus;
	BOOST_CHECK_NO_THROW(writeStatus = MessageWriter::writeMessage(msgUpTrg, writer));
	BOOST_CHECK(writeStatus);

	unsigned int pos;
	BOOST_CHECK_NO_THROW(pos = oBuff.currPos());
	BOOST_CHECK_EQUAL(sizeof(EXPECTED_UPLOAD_TRIGGER_MSG), pos);
	
	BOOST_CHECK_EQUAL(0, memcmp(uploadReqBuffer, EXPECTED_UPLOAD_TRIGGER_MSG, pos));
}

static unsigned char EXPECTED_DOWNLOAD_TRIGGER_MSG[] = {
	/* opCode */ MSG_DOWNLOAD_TRIGGER, /* client id */0x12, 0x34, 0x56, 0x78,
	/* clent req. id */ 0xEE, 0xFF, /* nominal time*/ 0x11, 0x22, 0x33, 0x44,
	/* service key */ 0x55, 0x66, /* start guard time */ 0x77, 0x88,
	/* end guard time */ 0x99, 0xAA, /* strlen("Matrix") */ 0x6,
	/* "Matrix" */ 0x4D, 0x61, 0x74, 0x72, 0x69, 0x78,
	/* strlen("testFolder") */ 0xA,
	't', 'e', 's', 't', 'F', 'o', 'l', 'd', 'e', 'r',
	/* catalog handle */ 0xAA, 0xBB, 0xCC, 0xDD,
	/* program handle */ 0xEE, 0xFF
};

BOOST_AUTO_UNIT_TEST(MessageWriter_writeDownloadTrigger_OK_test) {
	Message msgTrg(SESSION_ID, MSG_DOWNLOAD_TRIGGER);
	setTriggerProperties(msgTrg);

	OutputBuff oBuff(uploadReqBuffer, UPLOAD_REQ_MSG_LENGTH);
	BuffWriter writer(oBuff);

	bool writeStatus;
	BOOST_CHECK_NO_THROW(writeStatus = MessageWriter::writeMessage(msgTrg, writer));
	BOOST_CHECK(writeStatus);

	unsigned int pos;
	BOOST_CHECK_NO_THROW(pos = oBuff.currPos());
	BOOST_CHECK_EQUAL(sizeof(EXPECTED_DOWNLOAD_TRIGGER_MSG), pos);

	BOOST_CHECK_EQUAL(0, memcmp(uploadReqBuffer, EXPECTED_DOWNLOAD_TRIGGER_MSG, pos));
}



static unsigned char SESSION_START_BUFF[] = { 0x2, 0x12, 0x34, 0x56, 0x78, 0xEE, 0xFF };

BOOST_AUTO_UNIT_TEST(MessageReader_readSessionStart_OK_test) {
	Message msg(0, MSG_ACK);

	InputBuff iBuff(SESSION_START_BUFF, sizeof(SESSION_START_BUFF));
	BuffReader reader(iBuff);

	bool status;
	BOOST_CHECK_NO_THROW(status = MessageReader::readMessage(msg, reader));
	BOOST_CHECK_EQUAL(true, status);

	BOOST_CHECK_EQUAL(MSG_SESSION_START, msg.getOpCode());
	BOOST_CHECK_EQUAL(SESSION_ID, msg.getSessionID());

	unsigned short sh;
	BOOST_CHECK_NO_THROW(status = msg.getUShortProp(PROP_CLIENT_REQ, sh));
	BOOST_CHECK_EQUAL(true, status);
	BOOST_CHECK_EQUAL(CLIENT_REQ, sh);
}

BOOST_AUTO_UNIT_TEST(MessageReader_readSessionStart_Incomplete_test) {
	Message msg(0, MSG_ACK);

	InputBuff iBuff(SESSION_START_BUFF, sizeof(SESSION_START_BUFF)-1);
	BuffReader reader(iBuff);

	bool status;
	BOOST_CHECK_NO_THROW(status = MessageReader::readMessage(msg, reader));
	BOOST_CHECK_EQUAL(false, status);
}

void checkUploadRequestFields(Message& msg) {
	bool status;
	unsigned short sh;
	unsigned long l;
	
	BOOST_CHECK_NO_THROW(status = msg.getUShortProp(PROP_CLIENT_REQ, sh));
	BOOST_CHECK_EQUAL(true, status);
	BOOST_CHECK_EQUAL(CLIENT_REQ, sh);

	BOOST_CHECK_NO_THROW(status = msg.getULongProp(PROP_NOMINAL_TIME, l));
	BOOST_CHECK_EQUAL(true, status);
	BOOST_CHECK_EQUAL(NOMINAL_TIME, l);

	BOOST_CHECK_NO_THROW(status = msg.getUShortProp(PROP_SERVICE_KEY, sh));
	BOOST_CHECK_EQUAL(true, status);
	BOOST_CHECK_EQUAL(SERVICE_KEY, sh);

	BOOST_CHECK_NO_THROW(status = msg.getUShortProp(PROP_START_GUARD_TIME, sh));
	BOOST_CHECK_EQUAL(true, status);
	BOOST_CHECK_EQUAL(START_GUARD_TIME, sh);

	BOOST_CHECK_NO_THROW(status = msg.getUShortProp(PROP_END_GUARD_TIME, sh));
	BOOST_CHECK_EQUAL(true, status);
	BOOST_CHECK_EQUAL(END_GUARD_TIME, sh);

	const unsigned char* str;
	BOOST_CHECK_NO_THROW(status = msg.getStringProp(PROP_REC_TITLE, str));
	BOOST_CHECK_EQUAL(true, status);
	BOOST_CHECK_EQUAL(0, strcmp((const char*)REC_TITLE, (const char*)str));

}

static void checkTriggerFields(Message& msg) {
	checkUploadRequestFields(msg);

	bool status;
	const unsigned char* str;
	BOOST_CHECK_NO_THROW(status = msg.getStringProp(PROP_LOCAL_FOLDER, str));
	BOOST_CHECK_EQUAL(true, status);
	BOOST_CHECK_EQUAL(0, strcmp((const char*)LOCAL_FOLDER, (const char*)str));

	unsigned long l;
	BOOST_CHECK_NO_THROW(status = msg.getULongProp(PROP_CATALOG_HANDLE, l));
	BOOST_CHECK_EQUAL(true, status);
	BOOST_CHECK_EQUAL(CATALOG_HANDLE, l);

	unsigned short sh;
	BOOST_CHECK_NO_THROW(status = msg.getUShortProp(PROP_PROGRAM_HANDLE, sh));
	BOOST_CHECK_EQUAL(true, status);
	BOOST_CHECK_EQUAL(PROGRAM_HANDLE, sh);

}

BOOST_AUTO_UNIT_TEST(MessageReader_readUploadTrigger_OK_test) {
	Message msg(0, MSG_ACK);

	InputBuff iBuff(EXPECTED_UPLOAD_TRIGGER_MSG, sizeof(EXPECTED_UPLOAD_TRIGGER_MSG));
	BuffReader reader(iBuff);

	bool status;
	BOOST_CHECK_NO_THROW(status = MessageReader::readMessage(msg, reader));
	BOOST_CHECK_EQUAL(true, status);

	BOOST_CHECK_EQUAL(MSG_UPLOAD_TRIGGER, msg.getOpCode());
	BOOST_CHECK_EQUAL(SESSION_ID, msg.getSessionID());
	checkTriggerFields(msg);
}

BOOST_AUTO_UNIT_TEST(MessageReader_readDownloadTrigger_OK_test) {
	Message msg(0, MSG_ACK);

	InputBuff iBuff(EXPECTED_DOWNLOAD_TRIGGER_MSG, sizeof(EXPECTED_DOWNLOAD_TRIGGER_MSG));
	BuffReader reader(iBuff);

	bool status;
	BOOST_CHECK_NO_THROW(status = MessageReader::readMessage(msg, reader));
	BOOST_CHECK_EQUAL(true, status);

	BOOST_CHECK_EQUAL(MSG_DOWNLOAD_TRIGGER, msg.getOpCode());
	BOOST_CHECK_EQUAL(SESSION_ID, msg.getSessionID());
	checkTriggerFields(msg);
}

static const unsigned long SERVER_ADDR = 0x1020304;
static const unsigned short SERVER_PORT = 0xAABB;
static const char SERVER_PATH[] = "/ABC";

void checkTransferDetails(Message& msg) {
	bool status;
	unsigned short sh;
	unsigned long l;

	BOOST_CHECK_NO_THROW(status = msg.getULongProp(PROP_SERVER_ADDR, l));
	BOOST_CHECK_EQUAL(true, status);
	BOOST_CHECK_EQUAL(SERVER_ADDR, l);

	BOOST_CHECK_NO_THROW(status = msg.getUShortProp(PROP_SERVER_PORT, sh));
	BOOST_CHECK_EQUAL(true, status);
	BOOST_CHECK_EQUAL(SERVER_PORT, sh); 

	const unsigned char* str;
	BOOST_CHECK_NO_THROW(status = msg.getStringProp(PROP_SERVER_FOLDER, str));
	BOOST_CHECK_EQUAL(true, status);

	BOOST_CHECK_NO_THROW(sh = strcmp(SERVER_PATH, (const char*)str));
	BOOST_CHECK_EQUAL(0, sh);
}

static unsigned char UPLOAD_CHUNK_MSG[] = { 
	/* opcode*/ MSG_UPLOAD_CHUNK, 
	/* session id */ 0x12, 0x34, 0x56, 0x78,
	/* chunk id */ 0x0, 0x1,
	/* server addr */ 0x1, 0x2, 0x3, 0x4, 
	/* server port */ 0xAA, 0xBB,
	/* path '/ABC' */ 0x4, '/', 'A', 'B', 'C'
};

BOOST_AUTO_UNIT_TEST(MessageReader_readUploadChunk_OK_test) {
	Message msg(0, MSG_ACK);

	InputBuff iBuff(UPLOAD_CHUNK_MSG, sizeof(UPLOAD_CHUNK_MSG));
	BuffReader reader(iBuff);

	bool status;
	BOOST_CHECK_NO_THROW(status = MessageReader::readMessage(msg, reader));
	BOOST_CHECK_EQUAL(true, status);

	BOOST_CHECK_EQUAL(MSG_UPLOAD_CHUNK, msg.getOpCode());
	BOOST_CHECK_EQUAL(SESSION_ID, msg.getSessionID());

	unsigned short sh;
	BOOST_CHECK_NO_THROW(status = msg.getUShortProp(PROP_CHUNK_ID, sh));
	BOOST_CHECK(status);
	BOOST_CHECK_EQUAL(1, sh);

	checkTransferDetails(msg);
}


static unsigned char UPLOAD_METADATA_MSG[] = { 
	/* opcode*/ 0x11, 
	/* session id */ 0x12, 0x34, 0x56, 0x78,
	/* server addr */ 0x1, 0x2, 0x3, 0x4, 
	/* server port */ 0xAA, 0xBB,
	/* path '/ABC' */ 0x4, '/', 'A', 'B', 'C'
};

BOOST_AUTO_UNIT_TEST(MessageReader_readUploadMetadata_OK_test) {
	Message msg(0, MSG_ACK);

	InputBuff iBuff(UPLOAD_METADATA_MSG, sizeof(UPLOAD_METADATA_MSG));
	BuffReader reader(iBuff);

	bool status;
	BOOST_CHECK_NO_THROW(status = MessageReader::readMessage(msg, reader));
	BOOST_CHECK_EQUAL(true, status);

	BOOST_CHECK_EQUAL(MSG_UPLOAD_METADATA, msg.getOpCode());
	BOOST_CHECK_EQUAL(SESSION_ID, msg.getSessionID());

	checkTransferDetails(msg);
}


static unsigned char DOWNLOAD_METADATA_MSG[] = { 
	/* opcode*/ MSG_DOWNLOAD_METADATA, 
	/* session id */ 0x12, 0x34, 0x56, 0x78,
	/* server addr */ 0x1, 0x2, 0x3, 0x4, 
	/* server port */ 0xAA, 0xBB,
	/* path '/ABC' */ 0x4, '/', 'A', 'B', 'C'
};

BOOST_AUTO_UNIT_TEST(MessageReader_readDownloadMetadata_OK_test) {
	Message msg(0, MSG_ACK);

	InputBuff iBuff(DOWNLOAD_METADATA_MSG, sizeof(DOWNLOAD_METADATA_MSG));
	BuffReader reader(iBuff);

	bool status;
	BOOST_CHECK_NO_THROW(status = MessageReader::readMessage(msg, reader));
	BOOST_CHECK_EQUAL(true, status);

	BOOST_CHECK_EQUAL(MSG_DOWNLOAD_METADATA, msg.getOpCode());
	BOOST_CHECK_EQUAL(SESSION_ID, msg.getSessionID());

	checkTransferDetails(msg);
}

static unsigned char DOWNLOAD_CHUNK_MSG[] = { 
	/* opcode*/ MSG_DOWNLOAD_CHUNK, 
	/* session id */ 0x12, 0x34, 0x56, 0x78,
	/* chunk id */ 0x0, 0x1,
	/* server addr */ 0x1, 0x2, 0x3, 0x4, 
	/* server port */ 0xAA, 0xBB,
	/* path '/ABC' */ 0x4, '/', 'A', 'B', 'C'
};

BOOST_AUTO_UNIT_TEST(MessageReader_readDownloadChunk_OK_test) {
	Message msg(0, MSG_ACK);

	InputBuff iBuff(DOWNLOAD_CHUNK_MSG, sizeof(DOWNLOAD_CHUNK_MSG));
	BuffReader reader(iBuff);

	bool status;
	BOOST_CHECK_NO_THROW(status = MessageReader::readMessage(msg, reader));
	BOOST_CHECK_EQUAL(true, status);

	BOOST_CHECK_EQUAL(MSG_DOWNLOAD_CHUNK, msg.getOpCode());
	BOOST_CHECK_EQUAL(SESSION_ID, msg.getSessionID());
	
	unsigned short sh;
	BOOST_CHECK_NO_THROW(status = msg.getUShortProp(PROP_CHUNK_ID, sh));
	BOOST_CHECK(status);
	BOOST_CHECK_EQUAL(1, sh);

	checkTransferDetails(msg);
}


static unsigned char SESSION_COMPLETE_MSG[] = { 
	/* opcode*/ 0x3, 
	/* session id */ 0x12, 0x34, 0x56, 0x78
};

BOOST_AUTO_UNIT_TEST(MessageReader_readSessionComplete_OK_test) {
	Message msg(0, MSG_ACK);

	InputBuff iBuff(SESSION_COMPLETE_MSG, sizeof(SESSION_COMPLETE_MSG));
	BuffReader reader(iBuff);

	bool status;
	BOOST_CHECK_NO_THROW(status = MessageReader::readMessage(msg, reader));
	BOOST_CHECK_EQUAL(true, status);

	BOOST_CHECK_EQUAL(MSG_SESSION_COMPLETE, msg.getOpCode());
	BOOST_CHECK_EQUAL(SESSION_ID, msg.getSessionID());
}