#ifndef HEADERS_COMPACTOR_H_
#define HEADERS_COMPACTOR_H_


#include <framework/inc/compactor.h>
#include "StbHistoryData.h"

#define HEADER_FLAG     0
#define CLIENT			0
#define BUFF_SIZE       0 



class HeaderCompactor :public Compactor{
public:
	HeaderCompactor(EventProcessor *e): Compactor(e),sysState(0){}
	virtual void  Send(const char *descriptor);
	virtual void  Store(const char *descriptor);
	virtual void  WriteData(OutBufferBe &b);

	unsigned char  sysState; 
    StbHistoryData historyData_;

};

#endif


