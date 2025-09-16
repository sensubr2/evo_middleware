#include "CppUTestExt/MockSupport.h"

extern "C"
{
    #include "x37_init.h"

    XSTATUS XINIT_GetCurrentMode( XINIT_MODE_BITMASK *pMode /* \XRPC OUT */)
    {
        *pMode = XINIT_MODE_FULL_PVR;
         return (0);
    }

    XSTATUS XINIT_RegisterCommandFuncs(XCHAR* clientName, XINIT_COMMAND_FUNCS command_funcs, XULONG user_data, XINIT_USER_HANDLE* phXinitUser) 
    {
        return (0);
    }

    XSTATUS XINIT_ClientEnteredMode(
			XINIT_USER_HANDLE		hXinitUser,
			XINIT_MODE_BITMASK 		required_mode,
                        XSTATUS					mode_status)
    {
        return (0);
    }

}
