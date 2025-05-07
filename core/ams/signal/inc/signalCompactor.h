#ifndef SIGNAL_COMPACTOR_H
#define SIGNAL_COMPACTOR_H

#include <framework/inc/compactor.h>
#include "signalData.h"


class SignalCompactor :public Compactor{
public:
	SignalCompactor(EventProcessor *e): Compactor(e){}
	virtual void  Store(const char *descriptor);
	virtual void  WriteData(OutBufferBe &b);
	SignalData*    GetTunerDataById(short idx){return (tunerData_ + idx);}
	unsigned long GetCurrTuner()                     {return currTuner_;}
	void          SetCurrTuner(unsigned long tunerId){currTuner_ = tunerId;}


private:
	
	SignalData           tunerData_[TUNERS_NUM];
	unsigned long       currTuner_;
};

#endif





