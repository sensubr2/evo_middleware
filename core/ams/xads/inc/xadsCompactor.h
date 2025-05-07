#ifndef XADS_COMPACTOR_H
#define XADS_COMPACTOR_H

#include "compactor.h"
#include "amsData.h"
#include "outBuffer.h"
#include "xadsData.h"

class XadsCompactor :public Compactor{
public:
	XadsCompactor(EventProcessor *e): Compactor(e){}
	virtual void	Store(const char *descriptor);
	virtual void	WriteData(OutBufferBe &b);
	virtual void	ResetData(){data_.Reset();}

private:
	XadsData		data_;
	DVRxadsData     dvrData_;
};

#endif /* XADS_COMPACTOR_H */




