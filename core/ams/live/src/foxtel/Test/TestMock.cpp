#include <stdafx.h>
#define __wtypes_h__

#include <framework\inc\eventProcessor.h>
#include <framework\inc\Scheduler.h>
#include <framework\inc\StateBase.h>
#include <framework\inc\Compactor.h>
#include <framework\inc\outBuffer.h>
#include <framework\inc\notifier.h>
#include <live\inc\LiveCompactor.h>
#include <play\inc\PlayCompactor.h>
#include <amsportinglayer\inc\Timer.h>
#include <amsportinglayer\inc\System.h>
#include <ssfmngr\inc\PersistData.h>
#include <ssfmngr\inc\ssfAdapter.h>
#include <ssfmngr\inc\VerifierAdapter.h>
#include <ssfmngr\inc\headersCompactor.h>
#include "amsQueue.h"
#include "ndstypes.h"
#include "ucos.h"

namespace std {
	ostream &operator << (ostream &os,const OutBufferBe &) {
		return os;
	}
	istream &operator >> (istream &is,OutBufferBe &) { 
		return is;
	}
	ostream &operator << (ostream &os,const OS_EVENT &) {
		return os;
	}
	istream &operator >> (istream &is,OS_EVENT &) { 
		return is;
	}
}

BMOCK_CONSTRUCTOR(EventProcessor,0,())
Scheduler::Scheduler(){}
SsfMngr::SsfMngr(){}

long Compactor::lastDateTimeRec_ = 0;



BMOCK_VOID_METHOD(EventProcessor,ProcessEvent,1,(IN(char const *,event)))
BMOCK_VOID_METHOD(EventProcessor,AddCompactor,1,(IN_PTR(Compactor *,cmp)))
BMOCK_VOID_METHOD(Scheduler,StartTimer,3,(IN(int,duration),IN(AmsEvent,evt),IN(unsigned long,tag)))
BMOCK_VOID_METHOD(Scheduler,StopTimer,2,(IN(AmsEvent,evt),IN(unsigned long,tag)))
BMOCK_CONSTRUCTOR(Compactor,1,(IN_PTR(EventProcessor *,ep)))
BMOCK_VOID_METHOD(Compactor,SetTimeStamp,0,())


//BMOCK_VOID_METHOD(Compactor,SetTimeStamp,1,(IN(long,timeStamp)))
void Compactor::SetTimeStamp(long timeStamp) {
	timeStamp_ = timeStamp;
}
BMOCK_VOID_METHOD(Compactor,Send,1,(IN(char const *,event)))
BMOCK_VOID_METHOD(Compactor,Write,0,())
BMOCK_VOID_METHOD(Compactor,ResetData,0,())
BMOCK_VOID_METHOD(Compactor,WriteToMngr,2,(IN(short, len),IN(bool, checkState)))
BMOCK_METHOD(unsigned short,Compactor,WriteTimeStamp,1,(IN(OutBufferBe &,b)))


BMOCK_VOID_METHOD(StateBase,PrintName,1,(IN(const char *,name)))


BMOCK_METHOD(long,AmsTimer,GetCurrTime,0,())
BMOCK_METHOD(long,VerifierAdapter,GetCardId,0,())

/*long AmsTimer::GetCurrTime()
{
	return 1;
}*/
//BMOCK_METHOD(OS_STATUS,AmsQueue,PendPayload,3,(OUT(ULONG *,event),RAW_MEM(OUT,OS_PAYLOAD *,payload,sizeof(OS_PAYLOAD)),OUT(USHORT *,payload_size)))
//BMOCK_METHOD(OS_STATUS ,AmsQueue, CreateTask,2,(IN_PTR(taskMain ,pd),IN(unsigned char, priority)))
BMOCK_VOID_METHOD(AmsQueue, PostPayload,2,(RAW_MEM(IN,unsigned char *,buf, len), IN(unsigned short, len) ))
BMOCK_METHOD(unsigned short,AmsQueue,GetNetworkId,0,())

AmsQueue* AmsQueue::GetInstance()
{
	static AmsQueue queue;
	return &queue;
}


BMOCK_METHOD(int,SsfAdapter,Open,3,(IN(long, name), IN(int, mode),OUT(int *, file_handle)))
BMOCK_METHOD(int,SsfAdapter,Write,3,(IN(int, file_handle),RAW_MEM(IN,char *,data, data_length),IN(int, data_length)))
BMOCK_METHOD(int,SsfAdapter,Close ,2,(IN(int, file_handle),IN(int, mode)))
BMOCK_METHOD(int,SsfAdapter,Seek,3,(IN(int, file_handle),IN(int, offset),OUT(int, origin)))
BMOCK_METHOD(int,SsfAdapter,Read,3,(IN(int, file_handle),RAW_MEM(IN,char *,data,4),IN(int*, data_length)))
BMOCK_METHOD(int,SsfAdapter,SetForwardMode,3,(IN(int, file_handle),IN(int, mode),IN(int, flags)))
BMOCK_METHOD(int,SsfAdapter,RegisterNativeClient,5,(IN(int, client_id),IN_PTR(NP_NATIVE_CLIENT *,func), IN(unsigned char, usage_group),IN(unsigned short, min_name), IN(unsigned short, max_name )))
BMOCK_METHOD(int,SsfAdapter,NativeClientGetItem,5,(IN(int, client_id),IN(unsigned char, usage_group), IN(unsigned short ,name),OUT(int *,length), OUT(char *,data)))

/****************************************************
*
****************************************************/

Scheduler* Scheduler::GetInstance()
{
	static Scheduler sched;

	return &sched;
}

SsfMngr* SsfMngr::GetInstance()
{
	static SsfMngr ssf;

	return &ssf;
}

SsfAdapter* SsfAdapter::GetInstance()
{
	static SsfAdapter ssf;

	return &ssf;
}


VerifierAdapter* VerifierAdapter::GetInstance()
{
	static VerifierAdapter verAdpt;
	return &verAdpt;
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