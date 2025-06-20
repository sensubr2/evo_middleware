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
*  File Name           :  sequery.c											  *
*  Author              :  Dipankar Dey                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Implementation of query module for internal use	  *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*******************************************************************************/

#include <time.h>
#include <string.h>

/* API includes */
#include "type.h"
#include "device.h"
#include "xtv1_037.h"

#include "apitype.h"
#include "api_cmm.h"
#include "apirtc.h"
#include "apiinit.h"
#include "apisvm.h"
#include "apievent.h"
#include "apisienq.h"
#include "apidbm.h"
#include "apigui.h"
#include "apicagen.h"
#include "apimodem.h"

#include "setypes.h"
/*#include "seinit.h"*/
#include "hp.h"

_PRIVATE_ SEHPQuery_GetSvcInfo func_1 = NULL;
_PRIVATE_ SEHPQuery_GetTimeInfo func_2 = NULL;
_PRIVATE_ SEHPQuery_NotifyClearStatEngDB record_delete_notify_func = NULL;
_PRIVATE_ SEHPQuery_PseudoChanToServRef pseudo_ch_to_svc_ref = NULL;

_PRIVATE_ SESTATUS
	GetSvcInfo(const SE_CHANNEL_CHANGE_LOG_PL* svc_ref, SE_DVB_SERVICE_INFO *svc_info);
_PRIVATE_ SESTATUS
    ChannelNumberToSvcRef(SEUSHORT *pseudo_ch, SE_SERVICE_REF *svc_ref);


_PUBLIC_ void *
	SEHPAPI_Malloc(SEULONG size)
	{
		return APIMalloc((size_t)size);
	}

_PUBLIC_ void
	SEHPAPI_Free(void* ptr)
	{
		if(ptr != NULL)
		{
			APIFree(ptr);
		}
	}

_PUBLIC_ SESTATUS
	SEHPQuery_Get(_in_ const SE_QUERY_TYPE query_type, _in_ const void *query, _out_ void *result)
	{
		SESTATUS se_status = SESTATUS_ERROR;

		switch(query_type)
		{
			case SERVICE_INFO:
				se_status = GetSvcInfo((const SE_CHANNEL_CHANGE_LOG_PL*)query, (SE_DVB_SERVICE_INFO*)result);
				break;
	    	case EVENT_INFO:
				break;
	    	case EVENT_EXT_INFO:
				break;
			case CURRENT_TIME:
				if(func_2 != NULL)
				{
					se_status = func_2((SE_TIME_STAMP*)result);
				}
				break;
            case CHANNEL_NUMBER_TO_SVC_REF:
                se_status = ChannelNumberToSvcRef((SEUSHORT *)query,(SE_SERVICE_REF*) result);
                break;
		}

		return se_status;
	}

_PUBLIC_ SESTATUS
	SEHPAPI_RegisterSvcQueryFunc(SEHPQuery_GetSvcInfo arg0)
	{
		func_1 = arg0;

		return SESTATUS_OK;
	}

_PUBLIC_ SESTATUS
	SEHPAPI_RegisterTimeQueryFunc(SEHPQuery_GetTimeInfo arg0)
	{
		func_2 = arg0;

		return SESTATUS_OK;
	}

_PRIVATE_ SESTATUS
	GetSvcInfo(const SE_CHANNEL_CHANGE_LOG_PL* svc_ref, SE_DVB_SERVICE_INFO *svc_info)
	{
		SESTATUS 				se_status = SESTATUS_ERROR;

		if(func_1 != NULL)
		{
			se_status = func_1(&(svc_ref->se_svc_ref), svc_info);
		}

		return se_status;
	}

_PUBLIC_ SESTATUS
	SEHPAPI_RegisterAutoFavRecordDeleteFunc(SEHPQuery_NotifyClearStatEngDB func)
	{
		record_delete_notify_func = func;
		return SESTATUS_OK;
	}

_PUBLIC_ SESTATUS
	SEHPQuery_Notify()
	{
		SESTATUS    se_status = SESTATUS_ERROR;
		se_status = record_delete_notify_func();
		return se_status;
	}

_PUBLIC_ SESTATUS
    SEHAPI_RegisterPseudoChannelToSvcRefFunc(SEHPQuery_PseudoChanToServRef func)
    {
        pseudo_ch_to_svc_ref = func;
        return SESTATUS_OK;
    }

_PRIVATE_ SESTATUS ChannelNumberToSvcRef(SEUSHORT *pseudo_ch, SE_SERVICE_REF *svc_ref)
    {
        SESTATUS se_status = SESTATUS_ERROR;

        if (pseudo_ch_to_svc_ref != NULL)
        {
            se_status = pseudo_ch_to_svc_ref(*pseudo_ch, svc_ref);
        }
        return se_status;
    }
