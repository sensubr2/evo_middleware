

#ifndef _FILE_TRANSFER_H_INC
#define _FILE_TRANSFER_H_INC


void FTPrintVer(void);
XSTATUS FileTransferMessageParser(HARM_MSG *item);

enum
{
	START_TRANSFERRING	=			0x1000,
	LAST_CHUNK			=			0x2000,
	ERROR_TRANSFERRING	=			0x4000,
	FILE_CLOSED			=			0x8000
};


#endif
