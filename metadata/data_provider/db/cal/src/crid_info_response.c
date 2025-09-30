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
*  File Name        :
*  Author           :  Deepika Kini
*  Originated       : 12/10/2012
*
*  Description      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.26  $$Author:     $$Date:     $
*
******************************************************************************/

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
/* General includes */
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
#include "coredbg.h"
#include "database.h"
#include "cmdc_api.h"
#include "cmdc_api_pb.h"
#include "rtc.h"
#include "sienq.h"
#include "si_nq.h"
#include "oob.h"
#include "cal_sienq.h"
#include "dp_common.h"

/*Intramodule Includes*/
#include "cal_cmdc_common_pb.h"
#include "cal.h"
#include "sysutils.h" /*ULive01745546*/
/* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
typedef void (* CRID_INFO_RESPONSE_CHAIN) (CRID_INFO *crid_info, CAL_CMDC_RESPONSE_OBJECT *current_response);

static void CRID_INFO_RESPONSE_seriesID(CRID_INFO *crid_info, CAL_CMDC_RESPONSE_OBJECT *current_response);
static void CRID_INFO_RESPONSE_seriesIDExpiry(CRID_INFO *crid_info, CAL_CMDC_RESPONSE_OBJECT *current_response);
static void CRID_INFO_RESPONSE_Material(CRID_INFO *crid_info, CAL_CMDC_RESPONSE_OBJECT *currentResponse);
static void CRID_INFO_Material_Upid(CRID_INFO *crid_info, CAL_CMDC_RESPONSE_OBJECT *currentResponse);
static void CRID_INFO_RESPONSE_UpidExpiry(CRID_INFO *crid_info, CAL_CMDC_RESPONSE_OBJECT *currentResponse);
static void RetrieveCridInfo(CRID_INFO *crid_info, CAL_CMDC_RESPONSE_OBJECT *currentResponse);

static CRID_INFO_RESPONSE_CHAIN f_crid_info_response[] = { CRID_INFO_RESPONSE_seriesID,
												      	       CRID_INFO_RESPONSE_seriesIDExpiry,
												     	       CRID_INFO_RESPONSE_Material,
												     	       CRID_INFO_RESPONSE_UpidExpiry,
												              NULL};


/****************************************************************************
*
*  Function Name    :   CRID_INFO_RESPONSE_seriesID
*  Description      :   Extracts Series ID
*  Parameters       :
*  Returns          :  None
*
*****************************************************************************/
static void CRID_INFO_RESPONSE_seriesID(CRID_INFO *crid_info, CAL_CMDC_RESPONSE_OBJECT *current_response)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    uint32_t numResultElems = 1;
    uint32_t value = 0;
    STATUS ret_status = NOT_OK;

	cmdc_api_status = CMDC_API_Get_PropertyInt(current_response->object_handle,
							CMDC_API_PROPERTY_CONTENT_I_SERIES_ID ,
							0,
							&numResultElems,
							&value);
	GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

	if (OK == ret_status)
	{
		crid_info->series_id = (USHORT)value;
	}
}

/****************************************************************************
*
*  Function Name    :   CRID_INFO_RESPONSE_seriesIDExpiry
*  Description      :   Extracts Series ID Expiry
*  Parameters       :
*  Returns          :   None
*
*****************************************************************************/
static void CRID_INFO_RESPONSE_seriesIDExpiry(CRID_INFO *crid_info, CAL_CMDC_RESPONSE_OBJECT *current_response)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    uint32_t num_elem = 1;
    SYSTEMTIME_TIMEDATE systime = 0;
    NDS_TIME ndstime = {0};

	cmdc_api_status = CMDC_API_Create_PropertyTime(current_response->object_handle,
										CMDC_API_PROPERTY_CONTENT_SYSTIME_SERIES_ID_EXPIRY_TIME,
							                      0 ,
							                      &num_elem,
							                      &systime);

	GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

	if (OK == ret_status)
	{
		ConvertTimeStampToNdsTime((TIME_STAMP)systime, &ndstime);

		crid_info->series_exp_date = ndstime.mjd;

		CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "CRID_INFO_RESPONSE_seriesIDExpiry", "Series Expiry Date [%d]",crid_info->series_exp_date));
	}
}

/****************************************************************************
*
*  Function Name    :   CRID_INFO_RESPONSE_Material
*  Description      :   Extracts Material Field
*  Parameters       :
*  Returns          :   None
*
*****************************************************************************/
static void CRID_INFO_RESPONSE_Material(CRID_INFO *crid_info, CAL_CMDC_RESPONSE_OBJECT *currentResponse)
{
	uint32_t num_elem = 1;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
	STATUS ret_status = NOT_OK;
	CAL_CMDC_RESPONSE_OBJECT sub_object = {0};

	cmdc_api_status = CMDC_API_Get_PropertyObject(currentResponse->object_handle,
								  CMDC_API_PROPERTY_CONTENT_OBJECT_MATERIAL,
								  0,
								  &num_elem,
								  &sub_object.object_handle);

	GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

	if (OK == ret_status)
	{
		CRID_INFO_Material_Upid(crid_info, &sub_object);
	}
}

/****************************************************************************
*
*  Function Name    :   CRID_INFO_Material_Upid
*  Description      :   Extracts UPid from Related MAterial
*  Parameters       :
*  Returns          :   None
*
*****************************************************************************/
static void CRID_INFO_Material_Upid(CRID_INFO *crid_info, CAL_CMDC_RESPONSE_OBJECT *currentResponse)
{
    uint32_t num_elem = 1;
    SYSTEMSTRING_Handle systring_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    UBYTE upid_buffer[CAL_MAX_UPID_LEN] = {0};
    ULONG actual_len =0;
    UBYTE *sub_str = NULL;

    cmdc_api_status = CMDC_API_Create_PropertyString(currentResponse->object_handle,
                        CMDC_API_PROPERTY_MATERIAL_S_OTHER_IDENTIFIER,
                        0,
                        &num_elem,
                        &systring_handle);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    if (OK == ret_status)
    {
        (void)memset(upid_buffer, 0, CAL_MAX_UPID_LEN);

        (void)Cal_SystemStringGetBytes(systring_handle,
                                        upid_buffer,
                                        CAL_MAX_UPID_LEN,
                                        &actual_len);
        /*ULive01743086*/

        sub_str = (UBYTE*)strstr((const char *)upid_buffer, "~");
        if (NULL != sub_str)
        {
            crid_info->upid = ConvertAsciiToUnsignedint(sub_str + 1);
        }

        Cal_SystemStringDestroy(systring_handle);
        /*ULive01505070*/

        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,
        "CRID_INFO_Material_Upid ","Upid is [%d]", crid_info->upid ));
    }
}

/****************************************************************************
*
*  Function Name    :   CRID_INFO_RESPONSE_UpidExpiry
*  Description      :   Extracts Upid Expiry
*  Parameters       :
*  Returns          :   None
*
*****************************************************************************/
static void CRID_INFO_RESPONSE_UpidExpiry(CRID_INFO *crid_info, CAL_CMDC_RESPONSE_OBJECT *currentResponse)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    uint32_t num_elem = 1;
    SYSTEMTIME_TIMEDATE sys_time = 0 ;
    NDS_TIME ndstime = {0};

	cmdc_api_status = CMDC_API_Create_PropertyTime(currentResponse->object_handle,
												     CMDC_API_PROPERTY_CONTENT_SYSTIME_ID_EXPIRY_TIME,
												     0,
												     &num_elem,
												     &sys_time);

	GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

	if(OK == ret_status)
	{
		ConvertTimeStampToNdsTime((TIME_STAMP)sys_time, &ndstime);

		crid_info->upid_exp_date = ndstime.mjd;

		CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"CRID_INFO_RESPONSE_UpidExpiry",
				"Upid Expiry date [%u]", crid_info->upid_exp_date));
	}
}

/****************************************************************************
*
*  Function Name    :   Crid_Info_Process
*  Description      :   Extracts Content Object
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
STATUS Crid_Info_Process(CRID_INFO *crid_info, CAL_CMDC_RESPONSE_OBJECT *currentResponse)
{
	uint32_t num_elem = 1;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
	STATUS ret_status = NOT_OK;

	cmdc_api_status = CMDC_API_Get_PropertyObject(currentResponse->response_handle,
									   CMDC_API_PROPERTY_CONTENT_OBJECT,
									   0,
									   &num_elem,
									   &currentResponse->object_handle);

	GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

	if (OK == ret_status)
	{
		RetrieveCridInfo(crid_info, currentResponse);
	}

	return ret_status;
}

/****************************************************************************
*
*  Function Name    :   RetrieveCridInfo
*  Description      :   Visitor chain for retrieving Crid Info
*  Parameters       :
*  Returns          :  NONE
*
*****************************************************************************/
static void RetrieveCridInfo(CRID_INFO *crid_info, CAL_CMDC_RESPONSE_OBJECT *currentResponse)
{
	CRID_INFO_RESPONSE_CHAIN *response_chain = f_crid_info_response;

	while (NULL != *response_chain)
	{
		(*response_chain++)(crid_info, currentResponse);
	}
}
