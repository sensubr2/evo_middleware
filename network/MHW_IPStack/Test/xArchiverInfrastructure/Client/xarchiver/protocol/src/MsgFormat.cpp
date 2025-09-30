#include "stdafx.h"

#include "msgformat.h"

using namespace xArchiver;

bool MessageWriter::writeMessage(Message& msg, BuffWriter& writer) {
	switch (msg.getOpCode()) {
		case MSG_ACK: 
			return writeAck(msg, writer);
		case MSG_UPLOAD_REQUEST:
			return writeUploadRequest(msg, writer);
		case MSG_DOWNLOAD_REQUEST:
			return writeDownloadRequest(msg, writer);
		case MSG_UPLOAD_TRIGGER:
			return writeUploadTrigger(msg, writer);
		case MSG_DOWNLOAD_TRIGGER:
			return writeDownloadTrigger(msg, writer);
		default:
			return false;
	}
}

#define CHK_STATUS(op)   if ((op) != BUFFER_OK) return false
#define CHK_VALUE(op)   if (!(op)) return false


bool MessageWriter::writeHeader(Message& msg, BuffWriter& writer) {
	CHK_STATUS(writer.writeUByte(msg.getOpCode()));
	CHK_STATUS(writer.writeULong(msg.getSessionID()));
	return true;
}

inline bool writeByteField(Message& msg, BuffWriter& writer, tPropID prop) {
	unsigned short sh;
	CHK_VALUE(msg.getUShortProp(prop, sh));
	CHK_STATUS(writer.writeUShort(sh));
	return true;
}


inline bool writeShortField(Message& msg, BuffWriter& writer, tPropID prop) {
	unsigned short sh;
	CHK_VALUE(msg.getUShortProp(prop, sh));
	CHK_STATUS(writer.writeUShort(sh));
	return true;
}

inline bool writeShortField(Message& msg, BuffWriter& writer, tPropID prop, unsigned short defValue) {
	unsigned short sh;
	if (!msg.getUShortProp(prop, sh)) sh = defValue;
	CHK_STATUS(writer.writeUShort(sh));
	return true;
}

inline bool writeLongField(Message& msg, BuffWriter& writer, tPropID prop) {
	unsigned long l;
	CHK_VALUE(msg.getULongProp(prop, l));
	CHK_STATUS(writer.writeULong(l));
	return true;
}

inline bool writeLongField(Message& msg, BuffWriter& writer, tPropID prop, unsigned long defValue) {
	unsigned long l;
	if (!msg.getULongProp(prop, l)) l = defValue;
	CHK_STATUS(writer.writeULong(l));
	return true;
}

inline bool writeStringField(Message& msg, BuffWriter& writer, tPropID prop) {
	const unsigned char* str;
	CHK_VALUE(msg.getStringProp(prop, str));
	CHK_STATUS(writer.writeString(str));
	return true;
}

inline bool writeStringField(Message& msg, BuffWriter& writer, tPropID prop, unsigned char* defValue) {
	const unsigned char* str;
	if (!msg.getStringProp(prop, str)) str = defValue;
	CHK_STATUS(writer.writeString(str));
	return true;
}

bool MessageWriter::writeAck(Message& msg, BuffWriter& writer) {
	CHK_VALUE(writeHeader(msg, writer));
	CHK_VALUE(writeShortField(msg, writer, PROP_ACK_OPCODE, 0));
	CHK_VALUE(writeShortField(msg, writer, PROP_ACK_DETAILS, 0));

	return true;
}

static bool writeRecordingData(Message& msg, BuffWriter& writer) {
	CHK_VALUE(writeLongField(msg, writer, PROP_NOMINAL_TIME));
	CHK_VALUE(writeShortField(msg, writer, PROP_SERVICE_KEY));
	CHK_VALUE(writeShortField(msg, writer, PROP_START_GUARD_TIME));
	CHK_VALUE(writeShortField(msg, writer, PROP_END_GUARD_TIME));
	CHK_VALUE(writeStringField(msg, writer, PROP_REC_TITLE));
	return true;
}

static bool writeUploadReqBody(Message& msg, BuffWriter& writer) {
	CHK_VALUE(writeShortField(msg, writer, PROP_CLIENT_REQ));
	CHK_VALUE(writeStringField(msg, writer, PROP_CONTENT_ID));
	CHK_VALUE(writeRecordingData(msg, writer));
	return true;
}

bool MessageWriter::writeUploadRequest(Message& msg, BuffWriter& writer) {
	CHK_VALUE(writeHeader(msg, writer));
	CHK_VALUE(writeUploadReqBody(msg, writer));
	CHK_VALUE(writeShortField(msg, writer, PROP_CHUNK_NUM));
	CHK_VALUE(writeShortField(msg, writer, PROP_CHUNK_ID));
	CHK_VALUE(writeShortField(msg, writer, PROP_CHUNK_COMPLETE));
	return true;
}

bool MessageWriter::writeDownloadRequest(Message& msg, BuffWriter& writer) {
	CHK_VALUE(writeHeader(msg, writer));
	CHK_VALUE(writeShortField(msg, writer, PROP_CLIENT_REQ));
	CHK_VALUE(writeStringField(msg, writer, PROP_CONTENT_ID));
	return true;
}

static bool writeTriggerBody(Message& msg, BuffWriter& writer) {
	CHK_VALUE(writeShortField(msg, writer, PROP_CLIENT_REQ));
	CHK_VALUE(writeRecordingData(msg, writer));
	CHK_VALUE(writeStringField(msg, writer, PROP_LOCAL_FOLDER));
	CHK_VALUE(writeLongField(msg, writer, PROP_CATALOG_HANDLE));
	CHK_VALUE(writeShortField(msg, writer, PROP_PROGRAM_HANDLE));
	return true;
}

bool MessageWriter::writeUploadTrigger(Message& msg, BuffWriter& writer) {
	CHK_VALUE(writeHeader(msg, writer));
	CHK_VALUE(writeTriggerBody(msg, writer));
	return true;
}

bool MessageWriter::writeDownloadTrigger(Message& msg, BuffWriter& writer) {
	CHK_VALUE(writeHeader(msg, writer));
	CHK_VALUE(writeTriggerBody(msg, writer));
	return true;
}


bool MessageReader::readMessage(Message& msg, BuffReader& reader) {
	msg.clear();
	CHK_VALUE(readHeader(msg, reader));
	switch (msg.getOpCode()) {
		case MSG_SESSION_START:
			return readSessionStart(msg, reader);
		case MSG_UPLOAD_TRIGGER:
			return readUploadTrigger(msg, reader);
		case MSG_DOWNLOAD_TRIGGER:
			return readDownloadTrigger(msg, reader);
		case MSG_UPLOAD_CHUNK:
			return readUploadChunk(msg, reader);
		case MSG_UPLOAD_METADATA:
			return readUploadMetadata(msg, reader);
		case MSG_DOWNLOAD_METADATA:
			return readDownloadMetadata(msg, reader);
		case MSG_DOWNLOAD_CHUNK:
			return readDownloadChunk(msg, reader);
		case MSG_SESSION_COMPLETE:
			return readSessionComplete(msg, reader);
		case MSG_ACK:
			return readAck(msg, reader);
		default:
			return false;
	}
}

bool MessageReader::readHeader(Message& msg, BuffReader& reader) {
	unsigned char oc;
	unsigned long sid;
	CHK_STATUS(reader.readUByte(oc));
	msg.setOpCode(oc);
	CHK_STATUS(reader.readULong(sid));
	msg.setSessionID(sid);
	return true;
}


inline bool readShortField(Message& msg, BuffReader& reader, tPropID prop) {
	unsigned short sh;
	CHK_STATUS(reader.readUShort(sh));
	CHK_VALUE(msg.setUShortProp(prop, sh));
	return true;
}

inline bool readLongField(Message& msg, BuffReader& reader, tPropID prop) {
	unsigned long l;
	CHK_STATUS(reader.readULong(l));
	CHK_VALUE(msg.setULongProp(prop, l));
	return true;
}

inline bool readStringField(Message& msg, BuffReader& reader, tPropID prop) {
	const unsigned char* str;
	CHK_STATUS(reader.readString(str));
	CHK_VALUE(msg.setStringProp(prop, str));
	return true;
}


bool MessageReader::readSessionStart(Message& msg, BuffReader& reader) {
	CHK_VALUE(readShortField(msg, reader, PROP_CLIENT_REQ));
	return true;
}


static bool readUploadRequestBody(Message& msg, BuffReader& reader) {
	CHK_VALUE(readShortField(msg, reader, PROP_CLIENT_REQ));
	CHK_VALUE(readLongField(msg, reader, PROP_NOMINAL_TIME));
	CHK_VALUE(readShortField(msg, reader, PROP_SERVICE_KEY));
	CHK_VALUE(readShortField(msg, reader, PROP_START_GUARD_TIME));
	CHK_VALUE(readShortField(msg, reader, PROP_END_GUARD_TIME));
	CHK_VALUE(readStringField(msg, reader, PROP_REC_TITLE));
	return true;
}

static bool readTriggerBody(Message& msg, BuffReader& reader) {
	CHK_VALUE(readUploadRequestBody(msg, reader));
	CHK_VALUE(readStringField(msg, reader, PROP_LOCAL_FOLDER));
	CHK_VALUE(readLongField(msg, reader, PROP_CATALOG_HANDLE));
	CHK_VALUE(readShortField(msg, reader, PROP_PROGRAM_HANDLE));
	return true;
}

bool MessageReader::readUploadTrigger(Message& msg, BuffReader& reader) {
	return readTriggerBody(msg, reader);
}

bool MessageReader::readDownloadTrigger(Message& msg, BuffReader& reader) {
	return readTriggerBody(msg, reader);
}

static bool readTransferDetails(Message& msg, BuffReader& reader) {
	CHK_VALUE(readLongField(msg, reader, PROP_SERVER_ADDR));
	CHK_VALUE(readShortField(msg, reader, PROP_SERVER_PORT));
	CHK_VALUE(readStringField(msg, reader, PROP_SERVER_FOLDER));
	return true;

}

bool MessageReader::readUploadChunk(Message& msg, BuffReader& reader) {
	CHK_VALUE(readShortField(msg, reader, PROP_CHUNK_ID));
	return readTransferDetails(msg, reader);
}

bool MessageReader::readUploadMetadata(Message& msg, BuffReader& reader) {
	return readTransferDetails(msg, reader);
}

bool MessageReader::readDownloadMetadata(Message& msg, BuffReader& reader) {
	return readTransferDetails(msg, reader);
}

bool MessageReader::readDownloadChunk(Message& msg, BuffReader& reader) {
	CHK_VALUE(readShortField(msg, reader, PROP_CHUNK_ID));
	return readTransferDetails(msg, reader);
}


bool MessageReader::readAck(Message& msg, BuffReader& reader) {
	CHK_VALUE(readShortField(msg, reader, PROP_ACK_OPCODE));
	CHK_VALUE(readShortField(msg, reader, PROP_ACK_DETAILS));
	return true;
}

bool MessageReader::readSessionComplete(Message& msg, BuffReader& reader) {
	return true;
}
