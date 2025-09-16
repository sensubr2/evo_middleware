#include "ca_api.h"
#include "n3t008.h"
#include "type.h"

/* Oren: implementing functions needed by verifier and that are supposed to be in 
	harmonizer (G4) */

/*===========================================================================*/
void CaDebugPrintLine(unsigned char *text)
{
/*    XHARMDBG(("%s", (char*)text));*/
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_VER, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, (const char *)text);
}
