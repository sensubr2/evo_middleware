/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/
#include "xutils_common.h"

#include "rcm.h"
#include "type2str.h"
#include "tdate.h"
#include "fsm.h"
#include "alarm.h"
#include "xdb.h"
#include "xinfo.h"
#include "appfunc.h"
#include "xutils.h"
#include "ctype.h"
#include "xerror.h"
#include "xgeneral.h"
#include "xtvser_common.h"
#include "xtvser_comp_ids.h"
#include "x37_common.h"
#include "x37_common_version.h"
#include "x37_ctlg.h"
#include "TestResource_test_support.h"
#include "xdb.h"


/* variables
\*****************************************************************************/
extern XBOOL startRecord;
extern unsigned int RecordTestCaseIndex;
/*!<
  \Description: Get filter function by enumaration.
				Those filters are used for filtering catalogs.
  \Parameters:
      \- filter_type : Filter type.
      \- filter : Filter function.
  \Returns:
\*===========================================================================*/

















/** @brief Converts a 64-bit variable into two 32-bit variables.
    @param[in] ptarget  Pointer to the 64-bit variable to be converted.
    @param[out] phigh  Pointer to a high order signed value.
    @param[out] plow  Pointer to a low order unsigned value.
    @return void.
*/
void	XI64GetLong(const XI64* ptarget, XLONG* phigh, XULONG* plow){
	
    	*plow = (XULONG)(*ptarget).DontUseIt[0]; 
	*phigh = (XULONG)(*ptarget).DontUseIt[1]; 
	
}
/** @brief Converts two 32-bit variables into one 64-bit variable.
    @param[out] ptarget  Pointer to the converted 64-bit variable.
    @param[in] high  A high order signed value.
    @param[in] low  A low order unsigned value.
    @return void.
*/
void	XI64SetLong(XI64* ptarget, XLONG high, XULONG low){
}

void	XI64Add(XI64* presult, const XI64* porigin, const XI64* poffset)
{
}

void	XI64ShiftR(XI64* presultf, const XI64* poriginf, int numBits) /* *presult = *porigin >> *numBits */
{

}
/*!<
  \Description: use bit rate calculation to compute program size in kilobytes
  \Parameters:
		In:
			duration:		duration in seconds
			max_bitrate:	bits per second (maximum)
			ave_bitrate:	bits per second (average)
		Out:
			size:			size in KB
  \Returns:
\*===========================================================================*/

XSTATUS  XUTIL_SetRecordLED(XUSHORT type, XBOOL mode)
{
	return XSTATUS_OK;
}

PUBFUNC XSTATUS XUTIL_SendMessage(XMSG *msg){
	XTV_SendMessage (msg);
	return X_OK;
}

PUBFUNC XSTATUS XUTIL_ReceiveMessage (XMSG *pMsg, XBOOL *pB_used)
{

   XSTATUS stat = X_OK;
    XUCHAR time_str [70];
    XTIME current_time = XTIME_NULL;
#if (XDEBUG_CONFIG_COMPILE_LEVEL+1 >= XDEBUG_LEVEL_TRACE2+1)
    char *str = "";
#endif/* (XDEBUG_CONFIG_COMPILE_LEVEL >= XDEBUG_LEVEL_TRACE2)*/

	*pB_used = XFALSE;

#if (XDEBUG_CONFIG_COMPILE_LEVEL+1 >= XDEBUG_LEVEL_TRACE2+1)
    str = TYPE2STR_Xmsg( pMsg );
#endif/* (XDEBUG_CONFIG_COMPILE_LEVEL >= XDEBUG_LEVEL_TRACE2)*/

	TDATE_GetCurrent(&current_time);
    //TYPE2STR_XtimeTime(current_time, time_str);

	//XDEBUG_HIGH_REPORT_2(0u,"%s ,time:%s \n", str, time_str);


	if ((pMsg->XTYPE >= E_XUTILS_NOTIFY_INTERNAL_XUTILS_MODULE_START) &&
										(pMsg->XTYPE <= E_XUTILS_NOTIFY_INTERNAL_XUTILS_MODULE_END)) {
		switch(pMsg->XTYPE){
			default:
				XDEBUG_ASSERT_ZERO ("Unknown message type");
				break;
		}
		
	}

	else if ((pMsg->XTYPE >= E_XUTILS_NOTIFY_INTERNAL_XUTIL_DISK_MODULE_START) && 
									(pMsg->XTYPE <= E_XUTILS_NOTIFY_INTERNAL_XUTIL_DISK_MODULE_END)) {
		//stat = XUTIL_DISK_ReceiveMessage(pMsg);
		*pB_used = XTRUE;
	}
		
	else if ((pMsg->XTYPE >= E_XUTILS_NOTIFY_INTERNAL_ALARM_MODULE_START) && 
									(pMsg->XTYPE <= E_XUTILS_NOTIFY_INTERNAL_ALARM_MODULE_END)) {
		stat = ALARM_ReceiveMessage(pMsg);
		*pB_used = XTRUE;
	}

	else {
		XDEBUG_ASSERT_ZERO ("Unknown message type");
	}

    return stat;
}

/*===========================================================================*/

PUBFUNC XSTATUS XUTIL_DISK_ComputeApproxSizeByBitrate(XDURATION duration,
													  XULONG max_bitrate,
													  XULONG ave_bitrate,
													  XULONG* size _out_)
{
	return 0;
}

/** @brief Returns the free disk size.
    @param[out] pSize     The amount of free disk (in KB).
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XUTIL_DiskFreeSizeInKB (_out_ XULONG *pSize                        /* \XRPC OUT */ )
{
	return 0;
}

/*!<
  \Description: check whether recording can be started
  \Parameters:
  \Returns:
\*===========================================================================*/
PUBFUNC XSTATUS XUTIL_IsRecordingAvailable (XBOOL *is_init)
{
	if(startRecord)
		{
			if(RecordTestCaseIndex == 2)
				*is_init = XFALSE;
			else
		*is_init = XTRUE;
		}
	return 0;
}

/*!<
  \Description: checks if time available
  \Parameters:
  \Returns:
\*===========================================================================*/
PUBFUNC XSTATUS XUTIL_IsTimeAvailable (XBOOL *is_init)
{
	*is_init = XTRUE;
	return 0;
}

#ifdef TYPE_TO_STRING_ON

PUBFUNC char *TYPE2STR_XConnID( _in_ /*XCONNID*/int value )
{
	return "xconnid type2str stub";
}
/*!<
  \Description: returns the name of the enum in the paramater
  \Parameters:
      \- value : The paramater to convert
  \Returns: The string
\*---------------------------------------------------------------------------*/
PUBFUNC char *TYPE2STR_XBOOL( _in_ /*XBOOL*/int value ){
	return "xbool type2str stub";
}
/*!<
  \Description: returns the name of the enum in the paramater
  \Parameters:
      \- value : The paramater to convert
  \Returns: The string
\*---------------------------------------------------------------------------*/
PUBFUNC char *TYPE2STR_XConnEventStatus( _in_ /*XCONN_EVENT_STATUS*/int value ){
	return "xconneventstatus type2str stub";
}
/*!<
  \Description: returns the name of the enum in the paramater
  \Parameters:
      \- value : The paramater to convert
  \Returns: The string
\*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS TYPE2STR_Xtime( _in_ XTIME xtime, _out_ XSTRING str ){
	str = "xtime type2str stub";
	return 0;
}
/*!<
  \Description: convert the time to string. Note: str must be bigger then 20
  \Parameters:
      \- time : The paramater to convert
	  \- str : The string ( time format "16/03/2005 16:26:51" )
  \Returns: X_OK
\*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS TYPE2STR_Xlocator(	_in_ const XLOCATOR *xlocator,
								  _out_ XSTRING str ){
	str = "xlocator TYPE2STR stub";
	return 0;
}
/*!<
\Description: generate debug string representing event (or decoder) reference.
\Parameters:
\- xlocator : Pointer to the paramater to convert
\- str : The string
\Returns: X_OK
\*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS TYPE2STR_XlocatorEvent(	_in_ const XLOCATOR_EVENT *xlocatorEvent,
										_out_ XSTRING str ){
	str = "xlocator_event TYPE2STR stub";
	return 0;
}
/*!<
\Description: generate debug string representing event reference.
\Parameters:
\- xlocatorEvent : Pointer to the paramater to convert
\- str : The string
\Returns: X_OK
\*---------------------------------------------------------------------------*/

PUBFUNC char *TYPE2STR_XStatus( _in_ const XSTATUS stat ){
	return "xstatus TYPE2STR stub";
}
/*!<
\Description: convert the value to string
\Parameters:
\- event_stat : The paramater to convert
\Returns: The string
\*---------------------------------------------------------------------------*/

#else /* TYPE_TO_STRING_ON */

/* functions that return char * , in of one param */


#define TYPE2STR_XConnID(value)   ("\0")
#define TYPE2STR_XBOOL(value)   ("\0")
#define TYPE2STR_XConnEventStatus(value)   ("\0")
#define TYPE2STR_XStatus(stat)   ("\0")

/* functions that return XSTATUS, the second param is XSTRING */
#define TYPE2STR_Xtime(xtime,str)   (strcpy ((char*)str,"\0"),0);
#define TYPE2STR_XlocatorEvent(xlocatorEvent,str)   (strcpy ((char*)str,"\0"),0);
#define TYPE2STR_Xlocator(xlocator,str)   (strcpy ((char*)str,"\0"),0);

#endif /* TYPE_TO_STRING_ON */