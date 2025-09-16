/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : XTV - API 4
*  Task/Module Name    : Miscellaneous Section API
*  File Name           :
*  Author              : Adam Franks	
*  Originated          :
*
*  Description         : Header file for timers miscellaneous section API
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.3  $$Author:   CERQUEIA  $$Date:   Feb 14 2002 11:25:48  $
*
******************************************************************************/

#ifndef _APIRTC_H
#define _APIRTC_H

/* Payload */
typedef struct
{
    UBYTE TimerId;
}   EV_PL_TIMER_EXPIRED;


/************************************************************************
* FUNCTION PROTOTYPES 
************************************************************************/

/* Real Time Clock */
STATUS APIGetUtcNdsCurrentTime(NDS_TIME *nds_time /*\XRPC OUT*/);
STATUS APIGetLocalNdsCurrentTime(NDS_TIME *nds_time /*\XRPC OUT*/);

STATUS APIConvertUtcTimeToLocalTime(NDS_TIME *nds_time/* \XRPC OUT */);



//STATUS APIConvertNdsTimeToAnsiTime(NDS_TIME *nds_time /* \XRPC IN */, struct tm *ansi_time /* \XRPC OUT */);


STATUS APIAddSecondsToNdsTime(NDS_TIME *nds_time /* \XRPC IN */, LONG seconds);
STATUS APISetLocalTimeOffsetSeconds(LONG seconds);

STATUS APIGetOSTime          (ULONG *ticks /*\XRPC OUT*/);
STATUS APIRequestSecondTick  (BOOLEAN enable);
STATUS APIRequestMinuteTick  (BOOLEAN enable);
STATUS APISetAlarmCall       (ULONG ticks);


/* Set and Enable Time Offset Table */
STATUS APISetCountryAndRegion(COUNTRY_CODE country, UBYTE region);

/* undocumented APIs - for future use FRANKSA 27.2.96 */

/* 1970 time conversion routines */
STATUS APINdsTimeToAnsiTimeType(const NDS_TIME *nds_time /* \XRPC IN */, ULONG *ansi_time_t /* \XRPC OUT */);
STATUS APIAnsiTimeTypeToNdsTime(const ULONG *ansi_time_t /* \XRPC IN */, NDS_TIME *nds_time /* \XRPC OUT */);

STATUS APISetTimer(UBYTE *timer_id /* \XRPC IN */,ULONG delay);

STATUS APIClearTimer(UBYTE timer_id);


#endif /* #ifndef _APIRTC_H */
