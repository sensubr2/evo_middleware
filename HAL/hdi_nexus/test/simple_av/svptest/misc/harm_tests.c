/* This module is used for executing test functions on the STB */

#include <stdio.h>

#include "harm_tests.h"


ECM_MANAGE_FUNC * ecmMngFunc = NULL; 
ECM_MANAGE_EXT_FUNC * ecmMngExtFunc = NULL; 

unsigned int svp_test_num = 0;
extern unsigned long gXConnection;
 


void CBFunc(ECM_MANAGE_FUNC * pFunc)
{
	printf("ECM_MANAGE_FUNC is registered\n");
	ecmMngFunc = pFunc;
}

void CBExtFunc(ECM_MANAGE_EXT_FUNC * pExtFunc)
{
	printf("ECM_MANAGE_EXT_FUNC is registered\n");
	ecmMngExtFunc = pExtFunc;
}

void setCurrentTest(int i)
{
	svp_test_num = i;	
}
 
int getCurrentXConnection(void)
{
	return gXConnection;
}

