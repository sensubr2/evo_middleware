#ifndef DIAGNOSTIC_INFO_H
#define DIAGNOSTIC_INFO_H

#include "compactor.h"
#include "stbMngData.h"


class StbMngCompactor :public Compactor{
public:
	StbMngCompactor(EventProcessor *e): Compactor(e){}
	virtual void  Store(const char *descriptor);
	virtual void  WriteData (OutBufferBe &b);

private:
	StbMngData stbData_;
		
};

#endif

