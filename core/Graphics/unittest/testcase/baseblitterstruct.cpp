#include "stdafx.h"
#include "testcases.h"
#include "canvasstructure.h"

using namespace bmock;

#ifndef BBStruct
#define BBStruct

struct BaseBlitterStruct
{
	BaseBlitterStruct():f_blitterList(NULL)
	{
		f_davinciBlit = Blitter_GetCapabilities();
	    f_blitterList = BlitterList_Get();
	}
	BatchBlit* f_blitterList;
	DavinciBlitter *f_davinciBlit;
};

#endif

