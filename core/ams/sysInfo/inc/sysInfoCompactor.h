#ifndef SYSINFO_COMPACTOR_H
#define SYSINFO_COMPACTOR_H

#include "compactor.h"
#include "amsData.h"
#include "outBuffer.h"
#include "sysInfoData.h"

class sysInfoCompactor :public Compactor{
public:
	sysInfoCompactor(EventProcessor *e): Compactor(e){}
	virtual void  Store(const char *descriptor);
	virtual void  WriteData(OutBufferBe &b);
	virtual void  ResetData(){data_.Reset();}
    SysInfoData* GetData(){return &data_;}

private:
	SysInfoData			data_;
};

#endif




