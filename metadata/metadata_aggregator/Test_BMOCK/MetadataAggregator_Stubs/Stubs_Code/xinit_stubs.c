

#include "xtvtypes.h"
#include "x37_init.h"

XSTATUS XINIT_RegisterCommandFuncs(_in_ XCHAR* clientName/* \XRPC IN */, 
								  _in_ XINIT_COMMAND_FUNCS command_funcs, 
								  _in_ XULONG user_data, 
								  _out_ XINIT_USER_HANDLE* phXinitUser/* \XRPC OUT */) 
{
	//MOCK(4,(IN(clientName),IN(command_funcs),IN(user_data),OUT(phXinitUser)));
	return XSTATUS_OK;
}