#include "amsDebug.h"

extern "C" 
{
	void* __vtbl__Q2_3std9type_info;
	void __pure_virtual_called() {}
	//Enable creation of arrays of objects 
	typedef void (*pVecCallback)(char*);

	void* __vec_new(void* pBuf, int nElem, int nSize, pVecCallback callback) 
	{
		for (int i = 0; i < nElem; i++) 
		{
			callback((char*)pBuf + i*nSize);
		}

		return 0;
	}
}	

void * operator new(unsigned int i)
{
	AMS_Debug(("*********************ERROR - In operator new**********************\n"));
	return 0;
}
	
void operator delete(void *)
{
	AMS_Debug(("*********************ERROR - In operator Delete**********************\n"));
	
}

