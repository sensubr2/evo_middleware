#include <stdafx.h>
#define __wtypes_h__
 
extern "C" {
	#include "ucos.h"
}
#include <amsportinglayer/inc/Timer.h>
#include "amsQueue.h"

typedef void (*task) (void* b);
typedef void (*TimerCallback)(unsigned long handle);

namespace std {
	istream& operator >>(istream &is,OS_EVENT &evt) {
		//TODO: put something meaningful here
		return is;
	}
}
BMOCK_METHOD(OS_STATUS,AmsQueue,PendPayload,3,(OUT(ULONG *,event),RAW_MEM(OUT,OS_PAYLOAD *,payload,sizeof(OS_PAYLOAD)),OUT(USHORT *,payload_size)))
BMOCK_METHOD(OS_EVENT *,AmsQueue,CreateQueue,0,())
BMOCK_METHOD(OS_STATUS ,AmsQueue, CreateTask,2,(IN_PTR(task ,pd),IN(AMS_UCHAR, priority)))
BMOCK_VOID_METHOD(AmsQueue, PostPayload,2,(RAW_MEM(IN,unsigned char *,buf, len), IN(unsigned short, len) ))

BMOCK_METHOD(long,AmsTimer,GetCurrTime,0,())
BMOCK_VOID_METHOD(AmsTimer,Init,2,(IN_PTR(TimerCallback, t), IN(unsigned long, tag)))

unsigned long AmsTimer::Start(int sec, TimerInfo info)
{return 0;}

unsigned long AmsTimer::Stop(TimerInfo info)
{return 0;}

AmsQueue* AmsQueue::GetInstance()
{
	static AmsQueue queue;

	return &queue;
}

//#include <Framework/PscAdapter.h>
//BMOCK_METHOD(long,PscAdapter,GetCatChannelObjectId,0,())

AMS_STATUS AMS_GetCurrentTimeStamp(AMS_ULONG *time){
	*time = 1170000000;
	return AMS_SUCCEEDED;
}
