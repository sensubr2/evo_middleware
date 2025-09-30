#pragma once


#ifdef _MSC_VER

extern bool isTraceOn_;
#define TRACE(s) {if(isTraceOn_) printf(s);}

inline bool isRecvError(int len) {
	int err = WSAGetLastError();
	return (WSAEWOULDBLOCK != err);
}

inline unsigned short XHddLowGetSerialNumber(int driveno, char* pserialno) {
	static char SERIAL_NUM[] = "0123456";
	strcpy(pserialno, SERIAL_NUM);
	return 0;
}


#else

#include <port\MhwNetError.h>

inline bool isRecvError(int len) {
	return (NET_EWOULDBLOCK != len);
}

#define TRACE(s) o_printf(s)

#endif


