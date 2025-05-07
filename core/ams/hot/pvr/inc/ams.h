#ifndef SSP_API_H
#define SSP_API_H

/*********************************************************
* Functions 
*********************************************************/
extern "C" {
	int  AMS_Init(unsigned char priority);
	void AMS_PutInQueue(int cond, int arg1, int arg2, unsigned long pipeTag);
	void AMS_ImmediateCallback(long flag);
}


#endif





