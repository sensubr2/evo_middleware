#ifndef CFF_COMPACTOR_H
#define CFF_COMPACTOR_H

#include "compactor.h"
#include "amsData.h"
#include "outBuffer.h"
#include "sysInfoData.h"
#include "ssfAdapter.h"

#define CF_DATA_SIZE  (HEADER_SIZE + DATE_TIME_REC_SIZE + 5)
#define CF_FILE_NAME "CF"
#define CF_HEADER_FLAG     0
#define CF_CLIENT		   0
#define CF_DATA_POSITION   24

class CFCompactor :public Compactor{
public:
	CFCompactor(EventProcessor *e);
	virtual void  Send(const char *descriptor);
	virtual void  Store(const char *descriptor);
	virtual void  WriteData(OutBufferBe &b);
	void          ReadData();
	bool          IsInClass();


private:
	SsfAdapter  *ssfAdapter_;
	unsigned char CFData_[CF_DATA_SIZE];
	int           fileHandle_;
	unsigned short CFCounter_;
	SysInfoData			data_;
};

#endif




