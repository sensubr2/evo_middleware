//InOut.c
#include "XtvPorting.h"
#include "xtvfs.h"
#define BAD_HANDLE	((void*)-1)
static void *s_SemHandle = BAD_HANDLE;
static int	s_SemCount = 10;

#if 0
void InOutStart(void){return;}
void In(void){return;}
void Out(void){return;}
#else

void InOutStart()
{
	int res;
	if(BAD_HANDLE == s_SemHandle){
		res	= NDS_OS_CreateSemaphore (&s_SemHandle, 1);
		if(NDS_OS_STATUS_OK != res)                        
			XDBG_Printf("\nSZ@NDS InOutStart: NDS_OS_CreateSemaphore failed\n");
		s_SemCount = 1;
	}
}

void In()
{
	int res;
		
	if(BAD_HANDLE == s_SemHandle){
			XDBG_Printf("\nSZ@NDS In: Non initialised \n");
			return;
	}
	res = NDS_OS_RequestSemaphore (s_SemHandle);
    if(NDS_OS_STATUS_OK != res)                        
		XDBG_Printf("\nSZ@NDS In: NDS_OS_RequestSemaphore failed\n");
	if(s_SemCount != 1)
		XDBG_Printf("\nSZ@NDS In: s_SemCount = %d != 1\n", s_SemCount);
	s_SemCount--;
}

void Out()
{
	int res;
	if(BAD_HANDLE == s_SemHandle){
			XDBG_Printf("\nSZ@NDS In: Non initialised \n");
			return;
	}
	if(s_SemCount != 0)
		XDBG_Printf("\n SZ@NDS Out:s_SemCount = %d != 0\n", s_SemCount);
	s_SemCount++;
	res = NDS_OS_ReleaseSemaphore (s_SemHandle);
    if(NDS_OS_STATUS_OK != res)                        
		XDBG_Printf("\n SZ@NDS Out: NDS_OS_ReleaseSemaphore failed \n");
}
#endif
