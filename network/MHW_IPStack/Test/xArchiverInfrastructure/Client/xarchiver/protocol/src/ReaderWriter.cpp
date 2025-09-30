#include "stdafx.h"
#include "encoding.h"


#include <assert.h>

using namespace xArchiver;

BuffReader::BuffReader(InputBuff& buff) : buff_(buff) {
}

BufferStatus BuffReader::readUByte(unsigned char &value) {
	return (buff_.getByte(value)) ? BUFFER_OK : BUFFER_EOF;
}

bool BuffReader::readBytes(unsigned char* buff, unsigned int count) {
	if (!buff_.canRead(count)) return false;
	for(unsigned int i=0; i < count; i++) 
		assert(buff_.getByte(buff[i]));
	return true;
}


BufferStatus BuffReader::readUShort(unsigned short &value) {
	static const unsigned int SHORT_SIZE = sizeof(unsigned short);
	union {
		unsigned char ch[SHORT_SIZE];
		unsigned short value;
	} tempBuff;
	
	if (!readBytes(tempBuff.ch, SHORT_SIZE)) return BUFFER_EOF;
	value = ntohs(tempBuff.value);
	return BUFFER_OK;
}

BufferStatus BuffReader::readULong(unsigned long &value) {
	static const unsigned int LONG_SIZE = sizeof(unsigned long);
	union {
		unsigned char ch[LONG_SIZE];
		unsigned long value;
	} tempBuff;
	
	if (!readBytes(tempBuff.ch, LONG_SIZE)) return BUFFER_EOF;
	value = ntohl(tempBuff.value);
	return BUFFER_OK;
}

BufferStatus BuffReader::readString(const unsigned char* &value) {
	unsigned char c;
	if (readUByte(c) != BUFFER_OK) return BUFFER_EOF;
	// TODO: remove dynamic memory allocation
	//TODO: verify length paraemter
	unsigned char* st = new unsigned char[c+1]; 
	if (!readBytes(st, c)) return BUFFER_EOF;
	st[c] = 0;
	value = st;
	return BUFFER_OK;
}

bool BuffReader::isEOF() {
	return buff_.isEOF();
}



BuffWriter::BuffWriter(OutputBuff& buff) : buff_(buff) {
}

BufferStatus BuffWriter::writeUByte(unsigned char value) {
	return (buff_.putByte(value)) ? BUFFER_OK : BUFFER_EOF;
}

bool BuffWriter::writeBytes(const unsigned char* buff, unsigned int count) {
	if (!buff_.canWrite(count)) return false;
	for(unsigned int i=0; i < count; i++) 
		assert(buff_.putByte(buff[i]));
	return true;
}


BufferStatus BuffWriter::writeUShort(unsigned short value) {
	static const unsigned int SHORT_SIZE = sizeof(unsigned short);
	union {
		unsigned char ch[SHORT_SIZE];
		unsigned short value;
	} tempBuff;

	tempBuff.value = htons(value);
	if (!writeBytes(tempBuff.ch, SHORT_SIZE)) return BUFFER_EOF;
	return BUFFER_OK;
}

BufferStatus BuffWriter::writeULong(unsigned long value) {
	static const unsigned int LONG_SIZE = sizeof(unsigned long);
	union {
		unsigned char ch[LONG_SIZE];
		unsigned long value;
	} tempBuff;
	
	tempBuff.value = htonl(value);
	if (!writeBytes(tempBuff.ch, LONG_SIZE)) return BUFFER_EOF;
	return BUFFER_OK;
}

BufferStatus BuffWriter::writeString(const unsigned char* value) {
	int len = strlen((const char*)value);
	BufferStatus status = writeUByte(len);
	if (status != BUFFER_OK) return status;
	if (!writeBytes(value, len)) return BUFFER_EOF;
	return BUFFER_OK;		
}


bool BuffWriter::isEOF() {
	return buff_.isEOF();
}

