#ifndef PLAY_COMPACTOR_H
#define PLAY_COMPACTOR_H

#include <framework/inc/compactor.h>
#include "playData.h"




class PlayCompactor :public Compactor{
public:
	PlayCompactor(EventProcessor *e): Compactor(e){}
	virtual void  Store(const char *descriptor);
	virtual void  WriteData(OutBufferBe &b);
	virtual void  ResetData();
	PlayData* GetNewData(){return &newPlay_;}
	PlayData* GetCurrData(){return &currPlay_;}

private:
	void copyData(){currPlay_ = newPlay_;}
	RecordType compare();
	void writeToCompBuff(unsigned char ev);
	PlayData            newPlay_;
	PlayData            currPlay_;
};

#endif
