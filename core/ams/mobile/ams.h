#ifndef AMS_INTERFACE_H
#define AMS_INTERFACE_H

//eventually this line shouldn't be here after porting layer is fully used
#include <Windows.h>

typedef enum{
	ESG,
	MIDDLEWARE,
	PSC,
	VERIFIER
}MsgSrc;

typedef enum{
	AMS_SUCCESS,
	AMS_FAILURE,
	AMS_WRONG_PARAM,
	AMS_QUEUE_FULL,
	AMS_NOT_INITIALIZED 
}AMSStatus;

AMSStatus AMS_Event(unsigned char source, short length,	unsigned char *ev);

void AMSInit(HWND WinHdl,LPCWSTR HTTPServer, LPCWSTR HTTPPage, int CardID);

#endif

