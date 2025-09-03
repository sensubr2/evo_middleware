/*****************************************************************************
*  Copyright (c) 2004  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    VERIFER
*  Task/Module Name    :    NSK 121 glue
*  File Name           :    nsk121.C
*  Author              :    Esthy Shemesh
*  Creation Date       :    19/10/2010
*  Description         :    File containing the code to receive and reply to
*                      :    N3-T282 and EMM, ECM and UART functions across the CM.
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:  $$Author:  $$Date:  $
*
******************************************************************************/
#define C_NSK121

/* This include file is intended to carry necessary compiler keys */
/*#include "compile.h" */

#include <stdio.h>
#include <string.h>
#include <errno.h>

#include "ndstypes.h"
#include "highcard.h"
#include "highhdi3.h"//TBD Esthy ?
#include "highcard.h"//TBD Esthy ?
#include "dveros.h"
#include "porting.h"

#include "dbginfra.h"
#include "dbg_swch.h"
#include "dbgmacro.h"
#include "highhdi121.h"

/* This include file should always stay last in the list of include files */
/*#include "override.h"*/


#define TABLE_ID_LEN                        16
#define NSK2HDX_DEFAULT_ECM_TAG             0xFFFFFFFF  /*According to the VerN3-T282 SPEC*/
#define NSK2HDX_DEFAULT_ECM_TAG_LEN         0x00        /*According to the VerN3-T282 SPEC*/



static NDS_ULONG screader_id;


/******************************************************************************
*
*                         Driver Initialization
*
******************************************************************************/

/******************************************************************************
 * Name         HD_GetCADriverVersion        
 *
 * Description  
 *
 * In Params
 *
 * Out Params
 *
 * Return value
 *
 * Direction     Called by Verifier
 ******************************************************************************/
NDS_STATUS HD_GetCADriverVersion (NDS_ULONG *version_no)
{
	return (NDS_STATUS)(NSK2HDX_GetCaDriverVersion(version_no));

}/*HD_GetCADriverVersion*/


/******************************************************************************
*
*                         Smart Card API
*
******************************************************************************/


/******************************************************************************
 * Name         HD_CheckCardPresence        
 *
 * Description  
 *
 * In Params
 *
 * Out Params
 *
 * Return value
 *
 * Direction     Called by Verifier
 ******************************************************************************/
#if 0
NDS_STATUS HD_CheckCardPresence (void)
{
	NDS_ULONG card_presence = 0;

	NSK2HDX_CheckCardPresence(screader_id, &card_presence);

	return (NDS_STATUS)card_presence;

}/*HD_CheckCardPresence*/



/******************************************************************************
 * Name         HD_SetVccLevel        
 *
 * Description  
 *
 * In Params
 *
 * Out Params
 *
 * Return value
 *
 * Direction     Called by Verifier
 ******************************************************************************/
NDS_STATUS HD_SetVccLevel(NDS_BYTE vcc_level)
{

	return (NDS_STATUS)(NSK2HDX_SetVccLevel(screader_id, vcc_level));

}/*HD_SetVccLevel*/



/******************************************************************************
 * Name         NSK2HDX_SetVcc        
 *
 * Description  
 *
 * In Params
 *
 * Out Params
 *
 * Return value
 *
 * Direction     Called by Verifier
******************************************************************************/
NDS_STATUS HD_SetVcc(NDS_BYTE vcc_switch)
{
	return (NDS_STATUS)(NSK2HDX_SetVcc(screader_id, vcc_switch));
		
}/*HD_SetVcc*/


/******************************************************************************
 * Name          HD_WarmResetCard              
 *
 * Description  
 *
 * In Params
 *
 * Out Params
 *
 * Return value
 *
 * Direction     Called by Verifier
******************************************************************************/
NDS_STATUS HD_WarmResetCard (NDS_BYTE *atr_data, NDS_BYTE *atr_len, NDS_BYTE *first_history_byte)
{

	return (NDS_STATUS)(NSK2HDX_WarmResetCard(screader_id, atr_data, atr_len, first_history_byte));

}/*HD_WarmResetCard*/


/******************************************************************************
 * Name          HD_SetUartParams           
 *
 * Description  
 *
 * In Params
 *
 * Out Params
 *
 * Return value
 *
 * Direction     Called by Verifier
******************************************************************************/
NDS_STATUS HD_SetUartParams (HD_UARTCONFIGURATION *conf) 
{

	return (NDS_STATUS)(NSK2HDX_SetUartParams(screader_id, (NSK2HDX_UARTCONFIGURATION*)conf));

}/*HD_SetUartParams*/

/******************************************************************************
 * Name          HD_GetUartParams           
 *
 * Description  
 *
 * In Params
 *
 * Out Params
 *
 * Return value
 *
 * Direction     Called by Verifier
******************************************************************************/
NDS_STATUS HD_GetUartParams (HD_UARTCONFIGURATION *conf) 
{

	return (NDS_STATUS)(NSK2HDX_GetUartParams(screader_id, (NSK2HDX_UARTCONFIGURATION*)conf));

}/*HD_GetUartParams*/


/******************************************************************************
 * Name          HD_CardIoCommand           
 *
 * Description  
 *
 * In Params
 *
 * Out Params
 *
 * Return value
 *
 * Direction     Called by Verifier
******************************************************************************/
NDS_STATUS HD_CardIoCommand ( NDS_BYTE *to_card,       int         to_card_len, NDS_BYTE  *from_card, 
                              int      *from_card_len, NDS_BOOLEAN direction,   NDS_USHORT timeout )
{

	return (NDS_STATUS)(NSK2HDX_CardIoCommand(screader_id, to_card, to_card_len, from_card, 
                                 from_card_len, direction, timeout));

}/*HD_CardIoCommand*/




/******************************************************************************
 * Name          HD_SetUartCommand           
 *
 * Description  
 *
 * In Params
 *
 * Out Params
 *
 * Return value
 *
 * Direction     Called by Verifier
******************************************************************************/
NDS_STATUS HD_SetUartCommand (NDS_BYTE pin_mask)
{

	return(NDS_STATUS)(NSK2HDX_SetUartCommand(screader_id, pin_mask));

}/*HD_SetUartCommand*/



/******************************************************************************
 * Name          HD_GetUartCommand           
 *
 * Description  
 *
 * In Params
 *
 * Out Params
 *
 * Return value
 *
 * Direction     Called by Verifier
******************************************************************************/
NDS_STATUS HD_GetUartCommand (NDS_BYTE *pin_mask)
{

	return(NDS_STATUS)(NSK2HDX_GetUartCommand(screader_id, pin_mask));

}/*HD_SetUartCommand*/




 /******************************************************************************
 *
 *                         EMM API
 *
 ******************************************************************************/


/******************************************************************************
 * Name          HDX_RequestEmm           
 *
 * Description  
 *
 * In Params
 *
 * Out Params
 *
 * Return value
 *
 * Direction     Called by Verifier
******************************************************************************/
NDS_STATUS HDX_RequestEmm(NDS_ULONG x_connection, HD_EMM_FILTER emm)
{
	NSK2HDX_EMM_FILTER emm_filter;

	memset(&emm_filter, 0x00, sizeof(NSK2HDX_EMM_FILTER));

	/*
	 *  Fill the struct NSK2HDX_EMM_FILTER
	 */
	emm_filter.size_of_struct = sizeof(NSK2HDX_EMM_FILTER);
	emm_filter.emm_pid        = emm.emm_pid;
	emm_filter.num_of_filters = 3; /*TBD Esthy - should it be 3 or 8 ?*/
	memcpy(emm_filter.table_id, emm.table_id, TABLE_ID_LEN);
	memcpy(emm_filter.table_id_flag, emm.table_id_flag, TABLE_ID_LEN);


	/*
	 *  Fill the struct NSK2HDX_EMM_FILTER
	 */	
	emm_filter.filter_def[0].filter_type         = NSK2HDX_LABEL_01;
    memcpy(emm_filter.filter_def[0].filter_address, emm.unique_address, 4);
	memcpy(emm_filter.filter_def[0].filter_address_mask, emm.unique_address_mask, 4);

	emm_filter.filter_def[1].filter_type         = NSK2HDX_LABEL_02;
    memcpy(emm_filter.filter_def[0].filter_address, emm.group_address, 4);
	memcpy(emm_filter.filter_def[0].filter_address_mask, emm.group_address_mask, 4);

	emm_filter.filter_def[2].filter_type         = NSK2HDX_LABEL_03;
    memcpy(emm_filter.filter_def[0].filter_address, emm.bitmap_address, 4);
	memcpy(emm_filter.filter_def[0].filter_address_mask, emm.bitmap_address_mask, 4);


	return (NDS_STATUS)(NSK2HDX_RequestEmm(x_connection, &emm_filter));


}/*HDX_RequestEmm*/


/******************************************************************************
 * Name          HDX_EmmProcessingFinished           
 *
 * Description  
 *
 * In Params
 *
 * Out Params
 *
 * Return value
 *
 * Direction     Called by Verifier
******************************************************************************/
NDS_STATUS HDX_EmmProcessingFinished(NDS_ULONG obsolete, NDS_BYTE *emm_buf)
{

	return (NDS_STATUS)(NSK2HDX_EmmProcessingFinished(emm_buf));


}/*HDX_EmmProcessingFinished*/



/******************************************************************************
 * Name          HDX_StopEmm           
 *
 * Description  
 *
 * In Params
 *
 * Out Params
 *
 * Return value
 *
 * Direction     Called by Verifier
******************************************************************************/
NDS_STATUS HDX_StopEmm(NDS_ULONG x_connection)
{

	return (NDS_STATUS)(NSK2HDX_StopEmm(x_connection));


}/*HDX_StopEmm*/





 /******************************************************************************
 *
 *                         ECM API
 *
 ******************************************************************************/



/******************************************************************************
 * Name          HDX_RequestEcm           
 *
 * Description  
 *
 * In Params
 *
 * Out Params
 *
 * Return value
 *
 * Direction     Called by Verifier
******************************************************************************/
NDS_STATUS HDX_RequestEcm(NDS_ULONG x_connection, NDS_USHORT pid)
{
	return (NDS_STATUS)(NSK2HDX_RequestEcm(x_connection, pid));

}/*HDX_RequestEcm*/


/******************************************************************************
 * Name          HDX_GetPacketCounter           
 *
 * Description  
 *
 * In Params
 *
 * Out Params
 *
 * Return value
 *
 * Direction     Called by Verifier
******************************************************************************/
/*TBD Esthy - Speak with aharon - didnt find the function in the verifier*/
NDS_STATUS HDX_GetPacketCounter(NDS_ULONG x_connection, NDS_ULONG packet_counter_length, NDS_UBYTE * packet_counter)
{
	return NSK2HDX_GetPacketCounter(x_connection, packet_counter_length, packet_counter);
}


/******************************************************************************
 * Name          HDX_EcmProcessingFinished          
 *
 * Description  
 *
 * In Params
 *
 * Out Params
 *
 * Return value
 *
 * Direction     Called by Verifier
******************************************************************************/	
NDS_STATUS HDX_EcmProcessingFinished(NDS_ULONG obsolete, NDS_USHORT  ecm_pid,
                                     NDS_BYTE *ecm_buf,  NDS_ODDEVEN pack)
{
	return (NDS_STATUS)(NSK2HDX_EcmProcessingFinished(ecm_pid, ecm_buf, pack));

}/*HDX_EcmProcessingFinished*/



/******************************************************************************
 * Name          HDX_StopEcm         
 *
 * Description  
 *
 * In Params
 *
 * Out Params
 *
 * Return value
 *
 * Direction     Called by Verifier
******************************************************************************/
NDS_STATUS HDX_StopEcm(NDS_ULONG x_connection, NDS_USHORT pid)
{
	return (NDS_STATUS)(NSK2HDX_StopEcm(x_connection, pid));

}/*HDX_StopEcm*/

#endif

