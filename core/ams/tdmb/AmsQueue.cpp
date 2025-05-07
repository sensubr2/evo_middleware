#include "amsQueue.h"


AmsQueue* AmsQueue::GetInstance()
{
	static AmsQueue q;
	return &q;
}


void AmsQueue::PostPayload(unsigned char *buf, unsigned short len)
{ 
	AMS_Event(buf); 
}