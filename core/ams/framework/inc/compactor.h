#ifndef SSP_COMPACTOR_H
#define SSP_COMPACTOR_H

#include "ssfMngr.h"
#include "outBuffer.h"
#include "eventProcessor.h"
#include "outRecords.h"
#include "configParams.h"


#define MAX_RECORD_TO_SAVE_IN_COMP_BUFF  20
#define COMP_BUFF_SIZE (LARGEST_RECORD * MAX_RECORD_TO_SAVE_IN_COMP_BUFF)

class CompBuffer 
{
public:
	static CompBuffer* GetInstance();	
	void CopyDataToBuff(unsigned char *data, short dataLen);
	short GetLen(){return buffLen_;}
	void SetLen(short len){buffLen_ = len;}
	void ResetBuff();
	unsigned char *GetBuff() {return buff_;}
	
private:
	CompBuffer(){}
	unsigned char		buff_[COMP_BUFF_SIZE];
	short				buffLen_;
};


class Compactor 
{
public:
	Compactor(EventProcessor *e);
	virtual void   Send(const char *descriptor);
	virtual void   Store(const char *){}
	virtual void   WriteData(OutBufferBe &){}
	virtual void   ResetData();
	void           Write();
	void           WriteToMngr(short len, bool checkState = true);
	void           SetTimeStamp();
	void		   SetTimeStamp(long timeStamp);
	long           GetTimeStamp(){return timeStamp_;}
	unsigned short WriteTimeStamp(OutBufferBe &b);
	RecordType     GetRecordType(){return recType_;}
	void           SetRecordType(RecordType rt){recType_ = rt;}
	short          GetEventClass(){return evClass_;}
	void           SetEventClass(short ec){evClass_ = ec;}
	unsigned char* GetRecord()  {return record_;}
	bool IsCompBuffReady()      {return IsCompBufReadyToWrite_;}
	CompBuffer*	   compBuff_;
	
	
protected:
	unsigned char     record_[LARGEST_RECORD];
	long	          timeStamp_;
	static long       lastDateTimeRec_;
	RecordType		  recType_;
	short			  evClass_;
	bool              IsCompBufReadyToWrite_;
	
	
		
};


#endif
