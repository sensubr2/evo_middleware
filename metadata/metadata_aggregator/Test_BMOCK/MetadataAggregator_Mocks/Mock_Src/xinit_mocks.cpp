#include "stdafx.h"

#include "xtvtypes.h"
#include "x37_init.h"

XSTATUS XINIT_RegisterCommandFuncs(XCHAR* clientName, 
								  XINIT_COMMAND_FUNCS command_funcs, 
								  XULONG user_data, 
								  XINIT_USER_HANDLE* phXinitUser) 
{
	//MOCK(4,(IN(clientName),IN(command_funcs),IN(user_data),OUT(phXinitUser)));
	return XSTATUS_OK;
}