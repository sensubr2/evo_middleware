/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:  Md_stubs - 
                            Stub for the metadata component.
                            The file contain stub implementation for the function
                            that are declared at the include files below

  ===========================================================================
  CC file:
  CC last change:

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include "xtvtypes.h"
#include "ndstypes.h"
#include "tdate.h"
#include "ca_meta.h"
#include "ca_psc.h"

/*---------------------------------
Convert xtime to ca time
------------------------------------*/
PRVFUNC XSTATUS XcaXtimeToCaTime (XTIME *time,CAPSC_DATE_TIME *system_time){

	TDATE_GREGORIAN gtime;
	XSTATUS stat=XSTATUS_OK;

	if (stat==XSTATUS_OK)
		stat=TDATE_ToGregorian(*time,&gtime);

	if (stat==XSTATUS_OK){
		system_time->year=gtime.year;
        system_time->month=gtime.month-1;
        system_time->day=gtime.day;
		system_time->hours=gtime.hours;
		system_time->minutes=gtime.mins;
		system_time->seconds=gtime.secs;
	}
	return 0;
}

/*-------------------------------------------
NDS_STATUS CA_PSC_GetSystemTime (CAPSC_DATE_TIME *system_time) -
return to CA the System time they need (in CA_PSC.h)
--------------------------------------------*/
NDS_STATUS CA_PSC_GetSystemTime (CAPSC_DATE_TIME *system_time){

	XTIME current_time=XTIME_NULL;
	XSTATUS stat=XSTATUS_OK;

	/*get time*/
	if (stat==XSTATUS_OK){
		stat=XSTATUS_ERROR;
		current_time.time=0;
		current_time.milli=0;
		stat=TDATE_GetCurrent (&current_time);
	}
	if (stat==XSTATUS_OK)
		stat=XcaXtimeToCaTime (&current_time,system_time);
	if (stat!=XSTATUS_OK)
		stat=XSTATUS_ERROR;


	return ((NDS_STATUS)stat);
}



int CAMETA_ControlFunction (NDS_ULONG context_handle,
                            NDS_ULONG request_type,
                            const CAMETA_REQUEST_PARAMS *request_params)
{
		return 0;
}


   int CAMETA_StoreControlPacket (NDS_ULONG context_handle,
                               NDS_BYTE *control_packet, int control_packet_length,
                               NDS_USHORT ecm_pid,
                               NDS_BYTE ecm_polarity,
                               NDS_BYTE *tag, int tag_length,
                               NDS_BYTE *index_info, int index_info_length)
   {
		return 0;
}


int CAMETA_SendControlPackets (NDS_ULONG context_handle)
{
		return 0;
}

int CAMETA_GetIndexingScheme (int *MaxTagLen,
                              int *MaxIndexLength)
{
		return 0;
}



int CAMETA_GetControlPacket (NDS_ULONG context_handle, NDS_ULONG request_id,
                             NDS_USHORT ecm_pid,
                             NDS_BYTE *tag, int tag_length,
                             NDS_BYTE *index_info, int index_info_length,
                             int request_type)
{
		return 0;
}

int CAMETA_ControlPacketProcessed (NDS_ULONG context_handle,
                                   NDS_USHORT ecm_pid,
                                   NDS_BYTE ecm_polarity,
                                   NDS_BYTE *tag, int tag_length,
                                   NDS_BYTE *index_info, int index_info_length,
                                   int cw_status)
{
		return 0;
}


int CAMETA_AddCaComponent (NDS_ULONG context_handle,
                           NDS_ULONG operation,
                           NDS_USHORT ecm_pid)
{
		return 0;
}

int CAMETA_AddStreamComponent (NDS_ULONG context_handle, NDS_USHORT es_pid,
                               NDS_USHORT ecm_pid)
{

			return 0;
}


int CAMETA_RemoveCaComponent (NDS_ULONG context_handle, NDS_USHORT ecm_pid)
{

			return 0;
}

int CAMETA_RemoveStreamComponent (NDS_ULONG context_handle, NDS_USHORT es_pid,
                                  NDS_USHORT ecm_pid)
{

			return 0;
}

int CAMETA_ReqCaComponentHandle (NDS_ULONG x_connection, NDS_ULONG operation,
                                 NDS_USHORT ecm_pid,
                                 NDS_ULONG *context_handle)
{
			return 0;
}


/* NPT 
XSTATUS NptMonAddClient	(XCONNECTION			connectionHandle,
						 NPT_CONTENT_ID_PTR		pContentId,
						 unsigned int			contentIdLen,
						 unsigned int			timeCodeLen,
						 NPT_FN_NOTIFY			fnNptNotify,
						 NPT_CLIENT			   *pClientId)
{

			return META_SUCCESS;
}

XSTATUS NptMonCancelNotification	(NPT_CLIENT				clientId,
									 NPT_TIMECODE_PTR		pTimeCode)
{

			return META_SUCCESS;
}

XSTATUS NptMonSetPosition	(NPT_CLIENT				clientId,
							 NPT_TIMECODE_PTR		pTimeCode)
{

			return META_SUCCESS;
}


XSTATUS NptMonGetPosition	(NPT_CLIENT				clientId,
							 NPT_TIMECODE_PTR		pTimeCode)
{

			return META_SUCCESS;
}


XSTATUS NptMonConvertFromCode	(NPT_CLIENT				clientId,
								 NPT_TIMECODE_PTR		pTimeCode,
								 NPT_TIME_MSEC		   *pTimeMsec)
{

			return META_SUCCESS;
}


XSTATUS NptMonConvertToCode	(NPT_CLIENT				clientId,
							 NPT_TIME_MSEC			timeMsec,
							 NPT_TIMECODE_PTR		pTimeCode)
{

			return META_SUCCESS;
}


XSTATUS NptMonRemoveClient	(NPT_CLIENT				clientId)
{

			return META_SUCCESS;
}

XSTATUS NptMonRequestNotification	(NPT_CLIENT				clientId,
									 NPT_TIMECODE_PTR		pTimeCode)
{

			return META_SUCCESS;
}
*/


                      
