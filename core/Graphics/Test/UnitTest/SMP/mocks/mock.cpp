
#include "stdafx.h"
#include "testcases.h"
#include "mocks.h"

using namespace bmock;



BMOCK_FUNCTION(OS_EVENT *, OSSemCreate, 1,(IN(unsigned short int ,cnt)))

//OS_EVENT *OSQCreate(void **start, UBYTE size)
//BMOCK_FUNCTION(OS_EVENT *, OSQCreate, 2,(RAW_MEM(IN, void **,start, 100), 
//			   IN(unsigned char, size)))
//
//BMOCK_FUNCTION(OS_STATUS, OSTaskCreate, 6,(IN(void *, workerThreadMain), 
//			   IN(pthread_t *, ThreadId), IN(unsigned char, priority), 
//			   IN(void *, arg), IN(unsigned long *, stack_start), 
//			   IN(unsigned long, stack_size)))
//	