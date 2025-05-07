#ifndef AMS_API_H
#define AMS_API_H

#ifdef __cplusplus
extern "C" {
#endif

enum {
	/*  HARDCODED_IN_OTV */
	OTV_PROGRAM_OPEN = 1,
	OTV_STREAM_CLOSE = 4,
	OTV_STREAM_OPEN = 5,
	/* HARDCODED_IN_VERIFIER */
	STANDBY_MODE = 7,
	IAPP_LAUNCH  = 20,
	STREAM_CHANNEL_CHANGE,

    CA_STREAM_RUNNING = 22,
    CA_STREAM_WAITING = 23
};

/*********************************************************
* Functions 
*********************************************************/

int  AMS_Init(unsigned char priority);
void AMS_PutInQueue(int cond, int arg1, int arg2, unsigned long pipeTag);
void AMS_ImmediateCallback(long flag);

#ifdef __cplusplus
}
#endif

#endif





