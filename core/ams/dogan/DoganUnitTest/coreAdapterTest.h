#ifndef CORE_ADAPTER_TEST_H
#define CORE_ADAPTER_TEST_H

#define __wtypes_h__

#include "coreAmsAdapter.h"
#include "amsQueue.h"

struct CoreAdapterFixture{
	CoreAdapterFixture(){}
	unsigned short compareBuffer(char* b1, char* b2, int buflen)
	{
		if (buflen == 0)
			return 1;

		for(int i = 0; i < buflen; i++ ){
			if (b1[i] != b2[i])
				return i;
		}

		return 0;
	}
	EventFilter ev;

};

#endif
