/****************************************************************************
	(C) NDS Technologies Israel, Ltd., 2000
	All rights reserved

	Project:		XTV OtvNatChan
	Module:			NCode
	File:			ONCGlue.c
	Author:			Semion Zak
	Date:			04/05/2000

	Description:	Function table glue. Is not used if SQC is used
	History:
****************************************************************************/
#ifdef OCODEBRIDGE_WIN_ENV
#include "my_opentv.h"
#else
#include "opentvx.h"
#endif /*OCODEBRIDGE_WIN_ENV*/
#include "xotvch.h"
/*#include "oncglue.h"*/
XOTVCH_STATUS MyStub(
   			int     request,              /* what to do, set by application */
            voidF   data                 /* input parameters */
			);


OPENTV_FUNCTION(O_MyStub, (O_STACK_INT request, O_STACK_PTR data))
{
    return MyStub((int)(request), FAR_ARG(void, data));
}
