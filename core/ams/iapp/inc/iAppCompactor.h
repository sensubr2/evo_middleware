#ifndef IAPP_COMPACTOR_H
#define IAPP_COMPACTOR_H

#include "compactor.h"
#include "amsData.h"
#include "outBuffer.h"
#include "appData.h"

class iAppCompactor :public Compactor{
public:
	iAppCompactor(EventProcessor *e): Compactor(e){}
	virtual void  Store(const char *descriptor);
	virtual void  WriteData(OutBufferBe &b);
	virtual void  ResetData(){}

private:
	AppData				newApp_;
	PrivateData		    newPrivateData_;
	static const unsigned char  PRIVAT_DATA_LEN = 16;
};

#endif




