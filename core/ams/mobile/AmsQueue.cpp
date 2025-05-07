#include "amsQueue.h"

#include "ams.h"

AmsQueue* AmsQueue::GetInstance()
{
	static AmsQueue q;
	return &q;
}


void AmsQueue::PostPayload(unsigned char *buf, unsigned short len)
{ 
	AMS_Event(MIDDLEWARE,len,buf); 
}