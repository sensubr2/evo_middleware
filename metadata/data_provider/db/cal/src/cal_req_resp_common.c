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
*  Author           : 
*  Originated       : 31/7/2012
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
/* Supress warnings from header file */
/*lint -e19 -e10*/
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
#include "cmdc_property.h"
#include "cmdc_api.h"
#include "cmdc_api_pb.h"
#include "system_common.h"
#include "cmdc_api_common.h"
#include "cmdc_filter_sort.h"
#include "rtc.h"
#include "sienq.h"
#include "si_nq.h"
#include "oob.h"
#include "cal_sienq.h"
#include "coretask.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "dp_common.h"

/*Intramodule Includes*/
#include "cal_cmdc_common_pb.h"
#include "cal.h"
/*lint +e19 +e10*/

static void CAL_Release_Default(CAL_CMDC_REQUEST_CLASS *request_class);
static void CAL_Release_RequestHandle(CAL_CMDC_REQUEST_CLASS *request_class);
static void CAL_Release_PropertyCollectionHandle(CAL_CMDC_REQUEST_CLASS *request_class);

CMDC_DESTRUCTOR_CHAIN  f_cmdc_release[] = {
                                             CAL_Release_Default,
                                             CAL_Release_RequestHandle,
                                             CAL_Release_Default,
                                             CAL_Release_Default,
                                             CAL_Release_PropertyCollectionHandle,
                                             CAL_Release_Default,
                                             CAL_Release_Default
                                             };

/****************************************************************************
*
*  Function Name:  CAL_Release_Default   
*  Description   : Default fucntion in destructor list                 
*  Parameters    : CAL_CMDC_REQUEST_CLASS *request_class               
*  Returns       : void                      
*    
*****************************************************************************/
static void CAL_Release_Default(CAL_CMDC_REQUEST_CLASS *request_class)
{
    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "CAL_Release_Default", "NO ACTION"));
}

/****************************************************************************
*
*  Function Name:  CAL_Release_RequestHandle   
*  Description   :Destroys the Request Handle                 
*  Parameters    : CAL_CMDC_REQUEST_CLASS *request_class              
*  Returns       : void                     
*    
*****************************************************************************/
static void CAL_Release_RequestHandle(CAL_CMDC_REQUEST_CLASS *request_class)
{
    (void)CMDC_API_Destroy_Request(request_class->request_handle);
}


/****************************************************************************
*
*  Function Name:  CAL_Release_PropertyCollectionHandle   
*  Description   :Destroys Property Collection Handle                 
*  Parameters    : CAL_CMDC_REQUEST_CLASS *request_class               
*  Returns       : void                     
*    
*****************************************************************************/
static void CAL_Release_PropertyCollectionHandle(CAL_CMDC_REQUEST_CLASS *request_class)
{
     (void)CMDC_API_Destroy_PropertyCollection((uint32_t)GetCmdcClientRegisteredHandle(),
                                                request_class->prop_coll_req_handle);
}

/****************************************************************************
*
*  Function Name:  CAL_Release_Individual_Handles   
*  Description   :Visitor Chain to destroy the Handles                 
*  Parameters    : CAL_CMDC_REQUEST_CLASS *request_class, BYTE indx              
*  Returns       : void                     
*    
*****************************************************************************/
void CAL_Release_Individual_Handles(CAL_CMDC_REQUEST_CLASS *request_class, BYTE indx)
{
    while (indx > 0)
    {
        (*f_cmdc_release[--indx])(request_class);
    }
}

/****************************************************************************
*
*  Function Name:  CAL_SetFilterParam_RegionID   
*  Description   : Sets the Filter Parameter Region Id                    
*  Parameters    : CAL_SESSION *calSession, CAL_CMDC_REQUEST_CLASS *this_request              
*  Returns       : STATUS                      
*    
*****************************************************************************/
STATUS CAL_SetFilterParam_RegionID(CAL_SESSION *calSession, CAL_CMDC_REQUEST_CLASS *this_request)
{
    SYSTEMSTRING_Handle bouquetHandle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEM_STATUS cmdcApiStatus = CMDC_API_STATUS_FAILED;
    STATUS retStatus = NOT_OK;
    CMDC_API_Filter_Info_t filterParams = {CMDC_API_FILTER_LAST, 0, {0}};

    filterParams.filter_param_id = CMDC_API_FILTER_S_REGION_ID;
    filterParams.num_of_values = 1;

    GetBouquetIDAsSystemStringHandle(&bouquetHandle);
    filterParams.value.str_handle = &bouquetHandle ;

    cmdcApiStatus = CMDC_API_Set_FilterParams(this_request->request_handle,
                                                 1,
                                                 &filterParams);
    Cal_SystemStringDestroy(bouquetHandle) ;

    GetStatusFromCMDCStatus(cmdcApiStatus,&retStatus,INS_FILE_LINE);
    return retStatus ;
}



/****************************************************************************
*
*  Function Name:  CAL_SetFilterParam_Language   
*  Description   :Sets the filter Param Language                 
*  Parameters    :CAL_SESSION *calSession, CAL_CMDC_REQUEST_CLASS *this_request              
*  Returns       :STATUS                      
*    
*****************************************************************************/
STATUS CAL_SetFilterParam_Language(CAL_SESSION *calSession, CAL_CMDC_REQUEST_CLASS *this_request)
{
    SYSTEMLANG_ISO639 syslang_lang = 0;
    ISO639 pref_lang ;
    SYSTEM_STATUS cmdcApiStatus = CMDC_API_STATUS_FAILED;
    STATUS retStatus = NOT_OK;
    CMDC_API_Filter_Info_t filterParams = {CMDC_API_FILTER_LAST, 0, {0}};

    memset(&pref_lang,0,sizeof(ISO639));
    filterParams.filter_param_id = CMDC_API_FILTER_SYSLNG_LANGUAGE;
    filterParams.num_of_values = 1;

    GetPreferredLanguage(&pref_lang);
    syslang_lang = (SYSTEMLANG_ISO639)SYSTEMLANG_TO_NUMBER(pref_lang.lang[0],
                                                           pref_lang.lang[1],
                                                           pref_lang.lang[2]);
    filterParams.value.syslang_handle = &syslang_lang ;

    cmdcApiStatus = CMDC_API_Set_FilterParams(this_request->request_handle,
                                                 1,
                                                 &filterParams);

    GetStatusFromCMDCStatus(cmdcApiStatus,&retStatus,INS_FILE_LINE);
    return retStatus ;
}

/****************************************************************************
*
*  Function Name    :   GetParentalRating   
*  Description      :   Retrieves Parental rating value from CMDC events object
*  Parameters       :   [OUT] UBYTE *parental_rating
*                   [IN]     CMDC_API_Object_Handle *object_handle
*  Returns          : 
*    
*****************************************************************************/
/*ULive01720135*/
void GetParentalRating(CMDC_API_Object_Handle *object_handle, UBYTE *parental_rating)
{
    uint32_t num_elem = 1;
    uint32_t rating_value = 0;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;

    cmdc_api_status = CMDC_API_Get_PropertyInt(*object_handle, 
                                        CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_I_RATING, 
                                        0, 
                                        &num_elem, 
                                        &rating_value);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    if (OK == ret_status)
    {
        if (rating_value <= MAX_PARENTAL_RATING_VALUE)
        {
            *parental_rating = (UBYTE)rating_value;
        }
        else
        {
            *parental_rating = 0;
        }
    }     
}


