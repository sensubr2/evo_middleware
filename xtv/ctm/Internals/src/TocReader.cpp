#include "config.h"

#include "InStream.hpp"
#include "TocReader.hpp"
#include "TocData.hpp"
#include <stdio.h>
#include <string.h>

using namespace NDS_NS;

//Sizes to skip in buffer, in bytes
#define MPEGNULLPacketSkipSize	4
#define FileHeaderSkipSize		3
#define TocSkipSize				10
#define AssetDescSkipSize		3
#define MediaObjSkipSize		4
#define IndexObjSkipSize		4

#define NFFIdString				"NDS File Format"
#define NFFIdStringSize			16

TocReader::TocReader(TocData* tocdata):
TocData_(tocdata)
{
	lastErrorMsg[0] = '\0';
}

XSTATUS TocReader::parse(InStream* stream)
{
	stream_ = stream;
	lastErrorMsg[0] = '\0';

	XSTATUS stat = XSTATUS_OK;
	stat = parseMPEGNullPacket();
	if (stat == XSTATUS_OK)
		stat = parseFileHeader();
	if (stat == XSTATUS_OK)
		stat = parseToc();
	if (stat == XSTATUS_OK)
		stat = parseAssetDescriptor();
	if (stat == XSTATUS_OK)
		stat = parseMediaDescriptor();
	if (stat == XSTATUS_OK)
		stat = parseIndexDescriptor();

	return stat;
}

XSTATUS TocReader::parseMPEGNullPacket()
{
	if(!stream_->skip(MPEGNULLPacketSkipSize)) {
		sprintf(lastErrorMsg, "parseMPEGNullPacket: failed to skip MPEG-NULL packet");
		return XSTATUS_IP_IMPORT_BAD_FILE;
	}
	return XSTATUS_OK;
}
XSTATUS TocReader::parseFileHeader()
{
	char c;

	//read NFF identification string
	char buff[NFFIdStringSize];
	for (int i=0; i<NFFIdStringSize; i++) {
		*stream_>>c;
		buff[i] = c;
	}
	//check validity of the string
	if (strcmp(buff, NFFIdString) != 0) {
		sprintf(lastErrorMsg, "parseFileHeader: Wrong NFF identification string. buff=%s", buff);
		return XSTATUS_IP_IMPORT_BAD_FILE;
	}

	//read and validate NFF version
	*stream_>>c;
	if(c != 0x01) { 
		//current version of the file format specification should be 0x01
		sprintf(lastErrorMsg, "parseFileHeader: Wrong NFF version. version=%c", c);
		return XSTATUS_IP_IMPORT_BAD_FILE;
	}
	if(!stream_->skip(FileHeaderSkipSize)) {
		sprintf(lastErrorMsg, "parseFileHeader: skip failed");
		return XSTATUS_IP_IMPORT_BAD_FILE;
	}
	return XSTATUS_OK;
}
XSTATUS TocReader::parseToc()
{
	char c;
	//read and validate object type
	*stream_>>c;
	if(c != 0x00) {
		//object type != TOC_OBJ
		sprintf(lastErrorMsg, "parseToc: Wrong object type. type=%c", c);
		return XSTATUS_IP_IMPORT_BAD_FILE;
	}

	//read and validate object format version 
	stream_->skip(2);
	*stream_>>c;
	if(c != 0x01) {
		//version of TOC format specification
		sprintf(lastErrorMsg, "parseToc: Wrong TOC version. version=%c", c);
		return XSTATUS_IP_IMPORT_BAD_FILE;
	}

	stream_->skip(TocSkipSize);
	return XSTATUS_OK;
}
XSTATUS TocReader::parseAssetDescriptor()
{
	//read and validate descriptor's tag
	unsigned short s = 0;
	*stream_>>s;
	if (s != 0x0001) {
		//tag of asset descriptor should be 0x0001
		sprintf(lastErrorMsg, "parseAssetDescriptor: Wrong tag. tag=%hd", s);
		return XSTATUS_IP_IMPORT_BAD_FILE;
	}

	stream_->skip(AssetDescSkipSize);

	char buff[188];
	*stream_>>buff;//read first char as the size of the string, and then the string

	unsigned long descCount = 0;
	*stream_>>descCount;
	if(descCount != 2) {
		sprintf(lastErrorMsg, "parseAssetDescriptor: Wrong descriptors count. descCount=%lu", descCount);	
		return XSTATUS_IP_IMPORT_BAD_FILE;
	}

	return XSTATUS_OK;
}
XSTATUS TocReader::parseMediaDescriptor()
{
	stream_->skip(MediaObjSkipSize);

	//read and validate object-type
	char c;
	*stream_>>c;
	if ((c != 0x01) && (c != 0x02)) {
		//object type should be MEDIA_OBJECT or DSS_MEDIA_OBJECT
		sprintf(lastErrorMsg, "parseMediaDescriptor: Wrong object type. type=%c", c);
		return XSTATUS_IP_IMPORT_BAD_FILE;
	}

	//skip object-id
	stream_->skip(2);

	unsigned long highOffset = 0, lowOffset = 0, highLength = 0, lowLength = 0;
	*stream_>> highOffset >> lowOffset >> highLength >> lowLength; //offset and length are 64 length.

	//unsigned long offset = 0, length = 0, dummy = 0;
	//*stream_>> dummy >> offset >> dummy >> length; //offset and length are 64 length, therefore use of dummy.

       if (((highOffset==0)?(lowOffset != 0):((highOffset<=0x7FFFFFFF))) && 
                                 ((highLength==0)?(lowLength != 0):(highLength<=0x7FFFFFFF)))
	       TocData_->SetMediaObjectInfo(highOffset, lowOffset, highLength, lowLength);
	else {
		sprintf(lastErrorMsg, "parseIndexDescriptor: Wrong object Length/offset. highOffset=%lu, lowOffset=%lu, highLength=%lu, lowLength=%lu\n", highOffset, lowOffset, highLength, lowLength);
		return XSTATUS_IP_IMPORT_BAD_FILE;
	}

	return XSTATUS_OK;
}
XSTATUS TocReader::parseIndexDescriptor()
{
	stream_->skip(IndexObjSkipSize);

	//read and validate object-type
	char c;
	*stream_>>c;
	if (c != 0x03) {
		//object type should be INDEX_OBJECT
		sprintf(lastErrorMsg, "parseIndexDescriptor: Wrong object type. type=%c", c);
		return XSTATUS_IP_IMPORT_BAD_FILE;
	}

	//skip object-id
	stream_->skip(2);

	unsigned long highOffset = 0, lowOffset = 0, highLength = 0, lowLength = 0;
	*stream_>> highOffset >> lowOffset >> highLength >> lowLength; //offset and length are 64 length.

       if (((highOffset==0)?(lowOffset != 0):((highOffset<=0x7FFFFFFF))) && 
                                 ((highLength==0)?(lowLength != 0):(highLength<=0x7FFFFFFF)))
	       TocData_->SetIndexObjectInfo(highOffset, lowOffset, highLength, lowLength);
	else {
		sprintf(lastErrorMsg, "parseIndexDescriptor: Wrong object Length/offset. highOffset=%lu, lowOffset=%lu, highLength=%lu, lowLength=%lu\n", highOffset, lowOffset, highLength, lowLength);
		return XSTATUS_IP_IMPORT_BAD_FILE;
	}

	return XSTATUS_OK;

}

bool TocReader::getErrorMsg(char* msg)
{
	if (lastErrorMsg[0] != '\0') {
		strcpy(msg, lastErrorMsg);
		return true;
	}
	return false;
}
