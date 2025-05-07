/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : XTV-Core
*  Task/Module Name    : cahdiver.c
*  File Name           :
*  Author              : Anxo Cerqueiro
*  Originated          : 20/02/2002
*
*  Description         : Some stubs file between CA HDI Interface and Verifier
*                        which are not implemented in the drivers.
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.4  $$Author:   dharmendrap  $$Date:   Jul 04 2007 15:04:58  $
*
******************************************************************************/

#include "type.h"
#include "cahdiver.h"
#include "xtvtypes.h"
#include "xt_t048.h"

#if 0
STATUS HDICA_DefineEcmPid (UBYTE ecm_buf_pair_num, USHORT pid,
						   UBYTE odd_ecm_table_id, UBYTE even_ecm_table_id)
{
	return OK;
}

STATUS HDICA_DefineEcmFilter (UBYTE ecm_buf_pair_num,
									 UBYTE ecm_filter_control)
{
	return OK;
}


STATUS HDICA_ReleaseEcmBuffer (UBYTE buff_num, UBYTE mask)
{
	return OK;
}

STATUS HDICA_ReleaseAllEcmBuffers (void)
{
	return OK;
}


STATUS HDICA_SetEmmPid (USHORT pid, UBYTE emm_filter_control)
{
	return OK;
}

STATUS HDICA_EmmSetTableIdFilter (UBYTE table_id[4])
{
	return OK;
}

STATUS HDICA_SetPrivateEmmFilter (EMM_REG * emm_reg)
{
	return OK;
}

STATUS HDICA_ReleaseEmmBuffer (UBYTE emm_buff_num)
{
	return OK;
}

STATUS HDICA_DefineDescramblerEs (UBYTE descrambler_num,
										 USHORT pid, UBYTE filter_control)
{
	return OK;
}

STATUS HDICA_SetEvenKey (UBYTE descrambler_num, UBYTE * key_ptr)
{
	return OK;
}

STATUS HDICA_SetOddKey (UBYTE descrambler_num, UBYTE * key_ptr)
{
	return OK;
}

STATUS HDICA_GetInputBYTE (UBYTE * input_byte)
{
	return OK;
}

STATUS UartSetClockDivision(UBYTE division)
{
	return OK;
}

STATUS UartSetClockSource(UBYTE source)
{
	return OK;
}
#endif

/* TODO: Once the below API's are resolved, this file will be removed. */
STATUS XMW_CA_CancelRequest (XULONG request_tag)
{
    return OK;
}

STATUS XMW_CA_Request (XMW_CA_REQUEST_INFO * pRequest_info, XULONG request_tag)
{
    return NOT_OK;
}



