#ifndef Prog_COMPACTOR_H
#define Prog_COMPACTOR_H

#include <framework/inc/compactor.h>
#include <framework/inc/outBuffer.h>
#include "ProgData.h"



class ProgCompactor :public Compactor{
public:
	ProgCompactor(EventProcessor *e): Compactor(e){}
	virtual void  Store(const char *descriptor);
	virtual void  WriteData(OutBufferBe &b);
	virtual void  ResetData();
	ProgData* GetNewData(){return &newProg_;}
	ProgData* GetCurrData(){return &currProg_;}

private:
	RecordType compare();
	void copyData(){currProg_ = newProg_;}

	ProgData            newProg_;
	ProgData            currProg_;
};

#endif


