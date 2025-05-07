#include "System.h"
#include "Timer.h"
#include "compactor.h"
#include "outBuffer.h"
#include "ssfMngr.h"
#include "config.h"
#include "amsDebug.h"

AMS_DEBUG_DEFINE_FILE_INFO("scheduler.cpp");

long Compactor::lastDateTimeRec_ = 0;
/******************************************************
*
******************************************************/
Compactor::Compactor(EventProcessor *e)
   :timeStamp_(0),recType_(NO_CHANGE), evClass_(0), IsCompBufReadyToWrite_(false)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("Compactor::Compactor");
	compBuff_ = CompBuffer::GetInstance();
	compBuff_->ResetBuff();
	e->AddCompactor(this);
}

/******************************************************
*
******************************************************/
void Compactor::Send(const char *descriptor)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("Compactor::Send");
	
	Store(descriptor);
	
	short recSize = LARGEST_RECORD + compBuff_->GetLen();


	AMS_DEBUG_TRACE(("Record size + temp buff size = %d\n", recSize));	
	
	if (recType_ == NO_CHANGE)								  return;
	if (SsfMngr::GetInstance()->IsFileReadyToWrite(recSize) != 0)    return;     
	if (Config::GetInstance()->GetPanelId() == 0)			  return;
	if (!(evClass_ & Config::GetInstance()->GetEventClass())) return;
	
	Write();
}

/******************************************************
*
******************************************************/
void Compactor::Write()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("Compactor::Write");
	OutBufferBe b(record_);
	short compBuffLen = compBuff_->GetLen();

	if( IsCompBufReadyToWrite_ == true)
	{
		bool checkState = true;
		SsfMngr::GetInstance()->Write(compBuffLen, (char *)compBuff_->GetBuff(), checkState);
		compBuff_->ResetBuff();
		IsCompBufReadyToWrite_ = false;
		lastDateTimeRec_ = 0;
		AMS_DEBUG_TRACE(("Write comp buffer size =%d lastDateTimeRec_=%d,timeStamp_=%d \n", compBuffLen, lastDateTimeRec_, timeStamp_ ));
	/*	unsigned short tso = WriteTimeStamp(b); */

	}
	else
	{
		 unsigned short tso = WriteTimeStamp(b);
	
		 b << (unsigned char)recType_ << tso;  

		 WriteData(b);
		 WriteToMngr(b.GetBufLength());
	}
}

/******************************************************
*
******************************************************/
void Compactor::WriteToMngr(short len, bool checkState)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("Compactor::WriteToMngr");

	if (SsfMngr::GetInstance() == 0){
		AMS_DEBUG_TRACE(("wrong Instance = 0x%08X\n", SsfMngr::GetInstance() ));
		return;
	}

	SsfMngr::GetInstance()->Write(len, (char *)record_, checkState);

	AMS_Memset(record_, 0, LARGEST_RECORD);
}

/******************************************************
*
******************************************************/
unsigned short Compactor::WriteTimeStamp(OutBufferBe &b)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("Compactor::WriteTimeStamp");

	if (timeStamp_==0){ //For init timing issues
		timeStamp_=SsfMngr::GetInstance()->GetInitTimeStamp();
	}
	if (((timeStamp_ - lastDateTimeRec_) >= 0xFFFF) || (lastDateTimeRec_ >  timeStamp_)){
		 b << (unsigned char)DATE_TIME << timeStamp_;
		 lastDateTimeRec_ = timeStamp_;
	}
	
	return (unsigned short)(timeStamp_ - lastDateTimeRec_);
}

/******************************************************
*
******************************************************/
void Compactor::SetTimeStamp()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("Compactor::SetTimeStamp");

	timeStamp_ = AmsTimer::GetCurrTime();
}

/******************************************************
*
******************************************************/
void Compactor::SetTimeStamp(long timeStamp)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("Compactor::SetTimeStamp");

	timeStamp_ = timeStamp;
}

/******************************************************
*
******************************************************/
void Compactor::ResetData()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("Compactor::ResetData");

	lastDateTimeRec_ = 0;
}

/******************************************************
*
******************************************************/
CompBuffer* CompBuffer::GetInstance()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("CompBuffer::GetInstance");

	static CompBuffer compbuff;
	return &compbuff;
}

/******************************************************
*
******************************************************/
void CompBuffer::ResetBuff()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("CompBuffer::ResetBuff");

	AMS_Memset(buff_, 0, COMP_BUFF_SIZE);
	buffLen_ = 0;

}
/******************************************************
*
******************************************************/
void CompBuffer::CopyDataToBuff(unsigned char *data, short dataLen)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("CompBuffer::CopyDataToBuff");

	long bufLenAfterCopy = GetLen() + (long)dataLen;

	if ((bufLenAfterCopy > COMP_BUFF_SIZE) || (bufLenAfterCopy > (MAXFILESIZE - LARGEST_RECORD)))
	{
		AMS_DEBUG_TRACE(("Enable to copy data to temp buff bufLenAfterCopy = %d\n", bufLenAfterCopy));
		return;
	}

	AMS_Memcpy((buff_ + buffLen_), data, dataLen);
	buffLen_ += dataLen;
}


