/*****************************************************************************
*  Copyright (c) 1997-99  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : CORE
*  Task/Module Name : CAL
*  File Name        : cal_cmdc_time_response.c
*  Author           : Rohit Ballurgi
*  Originated       : 04/24/2013
*
*  Description      : Contains the implementation of tot response with cmdc
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.26  $$Author:     $$Date:     $
*
******************************************************************************/

/* ANSI includes */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "ucos.h"
#include "xtvtypes.h"
#include "device.h"

/*API Includes*/
#include "apitype.h"
#include "api_cmm.h"
#include "apixdbg.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apirtc.h"

/*Intermodule Includes*/
#include "cmi_cmm.h"
#include "coredbg.h"
#include "database.h"
#include "systemlocator.h"
#include "systemstring.h"
#include "systemtime.h"
#include "cmdc_property.h"
#include "cmdc_api_common.h"
#include "cmdc_api.h"
#include "cmdc_api_pb.h"
#include "system_common.h"
#include "rtc.h"
#include "sienq.h"
#include "si_nq.h"
#include "oob.h"
#include "cal_sienq.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "mem_obj.h"
#include "crcommon.h"
#include "cal_common.h"
#include "dp_common.h"

/*Intramodule Includes*/
#include "cal_cmdc_common_pb.h"
#include "cal.h"
#include "tot_req_resp.h"

#ifdef IP_CMDC_SI_CLIENT

typedef STATUS (*CMDC_TimeOffset_RESPONSE_Handlers)(CAL_TIME_OFFSET *current_offset,
                                               CAL_CMDC_RESPONSE_OBJECT * current_response);

static STATUS CAL_Time_RESPONSE_CountryCode(CAL_TIME_OFFSET *current_offset,
                                                 CAL_CMDC_RESPONSE_OBJECT * current_response) ;
static STATUS CAL_Time_RESPONSE_RegionCode(CAL_TIME_OFFSET *current_offset,
                                                 CAL_CMDC_RESPONSE_OBJECT * current_response) ;
static STATUS CAL_Time_RESPONSE_TimeOffset(CAL_TIME_OFFSET *current_offset,
                                                 CAL_CMDC_RESPONSE_OBJECT * current_response) ;
static STATUS CAL_Time_RESPONSE_TimeOfChange(CAL_TIME_OFFSET *current_offset,
                                                 CAL_CMDC_RESPONSE_OBJECT * current_response) ;


static CMDC_TimeOffset_RESPONSE_Handlers f_cmdc_TimeOffset_response[] = {
                                                   CAL_Time_RESPONSE_CountryCode,
                                                   CAL_Time_RESPONSE_RegionCode,
                                                   CAL_Time_RESPONSE_TimeOffset,
                                                   CAL_Time_RESPONSE_TimeOfChange,
                                                   NULL
                                                  };


STATUS GetCurrentTimeStamp(TIME_STAMP *current_time) ;
static STATUS Retrieve_TimeOffset(CAL_CMDC_RESPONSE_OBJECT * current_response,
                                     USHORT num_elements,
                                     LONG *applicable_offset) ;
void ProcessTimeOffset(LONG applicable_offset) ;
static void ResponseChain(CAL_TIME_OFFSET *time_offset,CAL_CMDC_RESPONSE_OBJECT * current_response);


/******************************************************************************
*
*  Function Name : ActionCmdcTimeResponse
*  Description   : Validate cmdc request_handle ; validate cal_session
*             Process cmdc time offset response
*
*  Params        : [IN] CAL_CMDC_RESPONSE_PL *payload
*  Output Params : none
*  Changes       : none
*  Returns       : none
*
******************************************************************************/
void ActionCmdcTotResponse(void *payload)
{
    STATUS err_status = NOT_OK;
    CAL_SESSION *cal_session = NULL;
    CAL_CMDC_RESPONSE_OBJECT response_object = {0};
    CAL_CMDC_RESPONSE_PL *cmdc_response_payload = payload;

    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionCmdcTotResponse", "Entry"));

    /*Check for the request handle match*/
    if(OK == (err_status = RetrieveCMDCResponseHandle(&cal_session, cmdc_response_payload)))
    {
        /* Clear the wait timer */
        (void)TimerClearTimerEx(GetCalTaskSourceId(), cal_session->cal_timer_id);

        response_object.response_handle = cmdc_response_payload->response_handle;
        if (OK != (err_status = CAL_RESPONSE_TimeOffset(&response_object)))
        {
            CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionCmdcTotResponse", "Retrieve Time offset failed"));
        }
        else
        {
            /* Set the status of CAL Session */
            cal_session->cal_status = err_status;
        }
    }

    if(NULL != cal_session)
    {/* Checking cal session here as timeout could have happened earliar,
        next tot request would have already made */
        ScheduleNextTot(err_status);
    }

    CalSession_free(cal_session, cmdc_response_payload);
}

/****************************************************************************
*
*  Function Name    :   CAL_Time_RESPONSE_CountryCode
*  Description      :   Extract Country code from CMDC time offset object
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
static STATUS CAL_Time_RESPONSE_CountryCode(CAL_TIME_OFFSET *current_offset,
                                                 CAL_CMDC_RESPONSE_OBJECT * current_response)
{
    STATUS retStatus = NOT_OK;
    SYSTEM_STATUS cmdcApiStatus = CMDC_API_STATUS_FAILED;
    SYSTEMSTRING_Handle strHandle_countryCode = SYSTEMSTRING_NULL_HANDLE;
    uint32_t numResultElems = 1;
    UBYTE countryCode[4] = {0} ;
    ULONG actualCountryCodeLen = 0 ;

    cmdcApiStatus = CMDC_API_Create_PropertyString(current_response->object_handle,
                                                     CMDC_API_PROPERTY_TIME_OFFSET_S_COUNTRY,
                                                     0,
                                                     &numResultElems,
                                                     &strHandle_countryCode);

    GetStatusFromCMDCStatus(cmdcApiStatus, &retStatus, INS_FILE_LINE) ;
    if( OK == retStatus)
    {
        retStatus = Cal_SystemStringGetBytes(strHandle_countryCode,
                                                countryCode,
                                                sizeof(countryCode),
                                                &actualCountryCodeLen) ;
        Cal_SystemStringDestroy(strHandle_countryCode) ;

        GetStatusFromCMDCStatus(cmdcApiStatus, &retStatus, INS_FILE_LINE) ;
        if( OK == retStatus)
        {
            memcpy(current_offset->countrycode.country, countryCode, sizeof(current_offset->countrycode.country)) ;
        }
    }

    return retStatus ;
}


/****************************************************************************
*
*  Function Name    :   CAL_Time_RESPONSE_RegionCode
*  Description      :   Extract Region code from CMDC time offset object
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
static STATUS CAL_Time_RESPONSE_RegionCode(CAL_TIME_OFFSET *current_offset,
                                                 CAL_CMDC_RESPONSE_OBJECT * current_response)
{
    uint32_t int_propData = 0;
    STATUS retStatus = NOT_OK;
    SYSTEM_STATUS cmdcApiStatus = CMDC_API_STATUS_FAILED;

    cmdcApiStatus = Get_PropertyInt(current_response->object_handle,
                                      CMDC_API_PROPERTY_TIME_OFFSET_I_COUNTRY_REGION,
                                      (ULONG *)&int_propData) ;

    GetStatusFromCMDCStatus(cmdcApiStatus, &retStatus, INS_FILE_LINE) ;
    if( OK == retStatus)
    {
        current_offset->region = (UBYTE)int_propData;
        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "CAL_Time_RESPONSE_RegionCode", "region = %u\n", int_propData));
    }

    return retStatus ;
}


/****************************************************************************
*
*  Function Name    :   CAL_Time_RESPONSE_TimeOffset
*  Description      :   Extract time offset for a (country,region) from CMDC time offset object
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
static STATUS CAL_Time_RESPONSE_TimeOffset(CAL_TIME_OFFSET *current_offset,
                                                 CAL_CMDC_RESPONSE_OBJECT * current_response)
{
    uint32_t int_propData = 0;
    STATUS retStatus = NOT_OK;
    SYSTEM_STATUS cmdcApiStatus = CMDC_API_STATUS_FAILED;

    cmdcApiStatus = Get_PropertyInt(current_response->object_handle,
                                      CMDC_API_PROPERTY_TIME_OFFSET_I_LOCAL_TIME_OFFSET,
                                      (ULONG *)&int_propData) ;

    GetStatusFromCMDCStatus(cmdcApiStatus, &retStatus, INS_FILE_LINE) ;
    if( OK == retStatus)
    {
        current_offset->localTimeOffset = (LONG)int_propData;
    }

    return retStatus ;
}


/****************************************************************************
*
*  Function Name    :   CAL_Time_RESPONSE_TimeOfChange
*  Description      :   Extract time_of_change(i.e, when the offset is applicable) from CMDC time offset object
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
static STATUS CAL_Time_RESPONSE_TimeOfChange(CAL_TIME_OFFSET *current_offset,
                                                 CAL_CMDC_RESPONSE_OBJECT * current_response)
{
    xuint64_t timeOfChange = 0;
    STATUS retStatus = NOT_OK;
    SYSTEM_STATUS cmdcApiStatus = CMDC_API_STATUS_FAILED;
    uint32_t num_req_objects = 1;

    cmdcApiStatus = CMDC_API_Get_PropertyInt64(current_response->object_handle,
                            CMDC_API_PROPERTY_TIME_OFFSET_SYSTIME_TIME_OF_CHANGE,
                            0,
                            &num_req_objects,
                            &timeOfChange);
    GetStatusFromCMDCStatus(cmdcApiStatus, &retStatus, INS_FILE_LINE);

    if( OK == retStatus)
    {
        current_offset->timofchange = (ULONG)(timeOfChange/1000);
    }

    return retStatus ;
}

/****************************************************************************
*
*  Function Name    :   GetCurrentTimeStamp
*  Description      :   Get current time stamp
*  Parameters       :   [OUT] TIME_STAMP *current_time
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
STATUS GetCurrentTimeStamp(TIME_STAMP *current_time)
{
    NDS_TIME nds_time = {0};
    STATUS ret_status = NOT_OK;

    ret_status = GetUtcNdsCurrentTime(&nds_time);

    if(OK == ret_status)
    {
        /*convert nds time to time stamp(time in seconds since 1970)*/
        *current_time = ConvertNdsTimeToTimeStamp(&nds_time);
    }
    return ret_status;
}


/****************************************************************************
*
*  Function Name    :   CAL_RESPONSE_TimeOffset
*  Description      :   Process time offset response from CMDC
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
STATUS CAL_RESPONSE_TimeOffset(CAL_CMDC_RESPONSE_OBJECT *current_response)
{
    uint32_t num_result_elems = 0;
    STATUS ret_status = OK;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    LONG applicable_offset = 0;

    if(TRUE == IsCalTotInitialized())/* If SNTPC is stopped cal tot data will be reset, in that case this will be false */
    {
        ret_status = NOT_OK;

    cmdc_api_status = CMDC_API_Get_PropertyCount( current_response->response_handle,
                                                CMDC_API_PROPERTY_TIME_OFFSET_OBJECT ,
                                                &num_result_elems);

    GetStatusFromCMDCStatus(cmdc_api_status,&ret_status,INS_FILE_LINE);

    if((ret_status == OK) && (num_result_elems > 0) )
    {
        ret_status = Retrieve_TimeOffset(current_response, (USHORT)num_result_elems, &applicable_offset );

        if( ret_status == OK)
        {
            ProcessTimeOffset(applicable_offset);
        }
    }
    }
    else
    {
        CAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CAL_RESPONSE_TimeOffset", "Ignoring the tot response as SNTPC has been stopped"));
    }

    return ret_status;
}


/****************************************************************************
*
*  Function Name    :   Retrieve_TimeOffset
*  Description      :   Trigger time offset response processing,
*                   determine applicable_offset
*  Parameters       :   [IN] CAL_CMDC_RESPONSE_OBJECT * current_response
*                   [IN] USHORT num_elements
*                   [OUT] LONG *applicable_offset
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
static STATUS Retrieve_TimeOffset(CAL_CMDC_RESPONSE_OBJECT * current_response,
                                     USHORT num_elements,
                                     LONG *applicable_offset)
{
    USHORT i=0;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    uint32_t num_result_elems = 1;
    STATUS ret_status = NOT_OK;
    BOOLEAN offset_flag = FALSE;
    CAL_TIME_OFFSET time_offset = {{{0}}};
    CAL_COUNTRY_REGION_CODES country_region_codes ;
    TIME_STAMP current_time = 0;
    ULONG minimum_time_diff = 0xFFFFFFFF ;


    memset(&country_region_codes,0,sizeof(CAL_COUNTRY_REGION_CODES));
    country_region_codes.country_code = GetCountryCode();
    country_region_codes.region = GetRegionCode();

    if( GetCurrentTimeStamp(&current_time) == OK )
    {
        for( i=0;i<num_elements; i++ )
        {
            /* Get the Object handle for each time offset */
            cmdc_api_status = CMDC_API_Get_PropertyObject(current_response->response_handle,
                                                    CMDC_API_PROPERTY_TIME_OFFSET_OBJECT,
                                                    i,
                                                    &num_result_elems,
                                                    &current_response->object_handle);

            GetStatusFromCMDCStatus(cmdc_api_status,&ret_status,INS_FILE_LINE);

            ResponseChain(&time_offset,current_response);

            if(ret_status == OK)
            {
                ret_status = GetCurrentApplicableTimeOffset(country_region_codes,
                                           current_time,
                                           &time_offset,
                                           &minimum_time_diff,
                                           applicable_offset);
                /* If we have received once the offset value the status should be
                    return as OK ULive01931672*/
                if(OK == ret_status)
                {
                    offset_flag = TRUE;
                }
            }

            num_result_elems = 1;

        }
     }
    else
    {
         CAL_MSG((CORE_SEVERITY_CAUTION,
                 INS_FILE_LINE,
                 "Retrieve_TimeOffset",
                 "ERROR in getting current UTC time"));

    }

    if (TRUE == offset_flag)
    {
        ret_status = OK;
    }

    return ret_status;
}

/****************************************************************************
*
*  Function Name    :   ResponseChain
*  Description      :   Call visitor chain for time offset response processing
*  Parameters       :
*  Returns          :   none
*
*****************************************************************************/
static void ResponseChain(CAL_TIME_OFFSET *time_offset,CAL_CMDC_RESPONSE_OBJECT * current_response)
{
    CMDC_TimeOffset_RESPONSE_Handlers* TimeOffsetResponseChain = f_cmdc_TimeOffset_response;

    while(*TimeOffsetResponseChain != NULL)
    {
        (*TimeOffsetResponseChain++)(time_offset,current_response);
    }

}

/****************************************************************************
*
*  Function Name    :   CAL_Get_PropertyLang
*  Description      :   Get property of type SYSTEMLANG_ISO639 from CMDC response
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
SYSTEM_STATUS CAL_Get_PropertyLang(CMDC_API_Object_Handle object_handle,
                ULONG prop_id,
                SYSTEMLANG_ISO639 *result)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    uint32_t num_req_objects = 1;

    cmdc_api_status = CMDC_API_Create_PropertyLang(object_handle,
                            prop_id,
                            0,
                            &num_req_objects,
                            result) ;
    return cmdc_api_status;
}


/****************************************************************************
*
*  Function Name    :   CAL_Get_PropertyTime
*  Description      :   Get property of type SYSTEMTIME_TIMEDATE from CMDC response
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
SYSTEM_STATUS CAL_Get_PropertyTime(CMDC_API_Object_Handle object_handle,
                ULONG prop_id,
                SYSTEMTIME_TIMEDATE *result)

{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    uint32_t num_req_objects = 1;

    cmdc_api_status = CMDC_API_Create_PropertyTime(object_handle,
                            prop_id,
                            0,
                            &num_req_objects,
                            result) ;

    return cmdc_api_status ;
}

/****************************************************************************
*
*  Function Name    :   ProcessTimeOffset
*  Description      :   Process the retrieved time offset
*  Parameters       :
*  Returns          :   none
*
*****************************************************************************/
void ProcessTimeOffset(LONG applicable_offset)
{
    RTC_CAL_TOT_CALL_BACK rtc_call_back_function = NULL;
    TIME_STAMP current_time = 0;

    rtc_call_back_function = GetRtcCallBackFn();

    if(NULL != rtc_call_back_function)
    {
        GetCurrentTimeStamp(&current_time) ;

        rtc_call_back_function(applicable_offset, current_time);
    }
}

#endif /* IP_CMDC_SI_CLIENT */
