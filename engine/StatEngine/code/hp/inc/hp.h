/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Statistic Engine                                    *
*  Task/Module Name    :  Statistic Engine Host Port (HP) Module			  *
*  File Name           :  hp.h												  *
*  Author              :  Dipankar Dey                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface HP module								  *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*******************************************************************************/

#ifndef _HP_H_
#define _HP_H_

typedef enum
	_SE_QUERY_TYPE_
	{
		SERVICE_INFO,
	    EVENT_INFO,
	    EVENT_EXT_INFO,
	    CURRENT_TIME,
	    CHANNEL_NUMBER_TO_SVC_REF
	}SE_QUERY_TYPE;

typedef SESTATUS (*SEHPQuery_GetSvcInfo)(const SE_SERVICE_REF *arg0, SE_DVB_SERVICE_INFO *arg1);
typedef	SESTATUS (*SEHPQuery_GetTimeInfo)(SE_TIME_STAMP *t_time);
typedef	SESTATUS (*SEHPQuery_NotifyClearStatEngDB)(void);
typedef SESTATUS (*SEHPQuery_PseudoChanToServRef)(const SEUSHORT pseudo_ch_no, SE_SERVICE_REF *svc_ref);

SESTATUS
	SEHPQuery_Get(_in_ const SE_QUERY_TYPE query_type, _in_ const void *query, _out_ void *result);

_PUBLIC_ SESTATUS
	SEHPTimer_Init(void);

SESTATUS
	SEHPAPI_RegisterSvcQueryFunc(SEHPQuery_GetSvcInfo func);

SESTATUS
	SEHPAPI_RegisterTimeQueryFunc(SEHPQuery_GetTimeInfo arg0);

_PUBLIC_ void
	*SEHPAPI_Malloc(SEULONG size);

_PUBLIC_ void
	SEHPAPI_Free(void* ptr);

SESTATUS
	SEHPAPI_RegisterAutoFavRecordDeleteFunc(SEHPQuery_NotifyClearStatEngDB record_delete_notify_func);

_PUBLIC_ SESTATUS
	SEHPQuery_Notify(void);

_PUBLIC_ SESTATUS
    SEHAPI_RegisterPseudoChannelToSvcRefFunc(SEHPQuery_PseudoChanToServRef func);
#endif
