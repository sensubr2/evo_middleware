/*****************************************************************************
*  Copyright (c) 2009  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : MH CORE
*  Task/Module Name    : Navigator
*  File Name           : navigator_common.c
*  Author              : Chandrashekar D kadlajji / T.Keerthi Kumar
*  Originated          :
*
*  Description         : This contains the common utility implementations of the Navigator module.
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e760 -e726 */
/* ANSI includes */
#include <stdio.h>
#include <string.h>
#include <sys/utsname.h>

/*General  Include */
/*#include "ucos.h"*/

/*API Include*/
#include "parambagtypes.h"
#include "parambagapi.h"

/*Intermodule Include*/
#include "navitypes.h"
#include "naviapi.h"

/*Intramodule Include*/
#include "navigator_port.h"
#include "navigator_internal.h"
#include "navigator_dlnadevice.h"
#include "navigator_common.h"
#include "navigator_discovery_mgr.h"
#include "navigator_browse_mgr.h"
#include "systemstring.h"
#include "ssm_upnp.h"
#include "ssm_common.h"
/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e760 +e726*/

#define NAV_SYSSTRING_HEBREW   "heb"

#define NAV_SYSSTRING_RUSSIAN  "rus"

static PARAMBAG_PARAMETER_BAG  l_common_param = PARAMBAG_INVALID_HANDLE;

extern OS_EVENT *NAV_EV_QUEUE;

static NAV_API_STATUS NAV_Set_UserAgent_Property(void);

static NAV_API_STATUS NAV_Set_DevFilter_Property(void);

static NAV_AUTHENTICATION_TYPE NAV_COMMON_GetAuthTypeForServer(
                      NAV_PARAM_AUTHENTICATION_SETTINGS *nav_auth_settings,
                      NAV_SERVER_TYPE server_type);

static NAV_API_STATUS NAV_COMMON_CreateDevFilterSysString(NAV_DEVICE_FILTER * p_dev_filter,
                                                          SYSTEMSTRING_Handle *dev_filter_str);
static NAV_API_STATUS NAV_COMMON_SetDevFilterSysString(NAV_DEVICE_FILTER * p_dev_filter,
                                                       SYSTEMSTRING_Handle *dev_filter_str);

typedef NAV_API_STATUS (*DevFilterSettingHdlrs)(NAV_DEVICE_FILTER * p_dev_filter,
                                               SYSTEMSTRING_Handle *dev_filter_str);

static DevFilterSettingHdlrs NAV_FP_DevFilterSettingHdlrs[] =
                                                        {
                                                            NAV_COMMON_CreateDevFilterSysString,
                                                            NAV_COMMON_SetDevFilterSysString,
                                                            NULL
                                                        };

/******************************************************************************
 *
 *  Function Name : NAV_SetCommonParameters
 *
 ******************************************************************************/
 /*!
 *     \brief This function is used to set the common parameters.
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If succesful with the creation of user agent.
 *                           2. NAV_STATUS_NOT_OK - If user agent creation failed.
 *
 ******************************************************************************/
 NAV_API_STATUS NAV_SetCommonParameters(NAV_IN  PARAMBAG_PARAMETER_BAG param_bag)
{

    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    PARAMBAG_API_STATUS param_bag_status;
    PARAMBAG_PARAMETER_BAG param_bag_tmp = l_common_param;

    NAV_LOG_DECLARE_FUNCTION("NAV_SetCommonParameters");

    param_bag_status = PARAMBAG_API_CopyParamBag(&l_common_param, param_bag);

    if (PARAMBAG_STATUS_OK == param_bag_status)
    {
        if (PARAMBAG_INVALID_HANDLE != param_bag_tmp)
        {
            /* Destroy the old valid params */
            param_bag_status = PARAMBAG_API_ParameterBagDestroy(param_bag_tmp);
            if (PARAMBAG_STATUS_OK == param_bag_status)
            {
                status = NAV_STATUS_OK;
            }
        }
        else
        {
            status = NAV_STATUS_OK;
        }
    }

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"return status 0X%X",status));
    return status ;
}

/******************************************************************************
 *
 *  Function Name : NAV_AddUserAgent
 *
 ******************************************************************************/
 /*!
 *     \brief This function is used to frame the user agent string.
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If succesful with the creation of user agent.
 *                           2. NAV_STATUS_NOT_OK - If user agent creation failed.
 *
 ******************************************************************************/
NAV_API_STATUS NAV_AddUserAgent(NAV_UBYTE* user_agent)
{
   NAV_API_STATUS status = NAV_STATUS_OK;
   PARAMBAG_BAG_PARAMETER param_user_agent;
   PARAMBAG_API_STATUS parambag_status = PARAMBAG_STATUS_NOT_OK;

   NAV_LOG_DECLARE_FUNCTION("NAV_AddUserAgent");

   /* Verify and access the Control URL of Server  */
   param_user_agent.data.string_data.string = (NAV_UBYTE *) NAV_PORT_malloc(NAV_MAX_USER_AGENT_LEN);
   if(NULL != param_user_agent.data.string_data.string)
   {
       param_user_agent.type = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_GENERIC_USER_AGENT;
       param_user_agent.data_type = PARAMBAG_PARAM_DATATYPE_STRING;
       param_user_agent.data.string_data.string_len = NAV_MAX_USER_AGENT_LEN;

       parambag_status = PARAMBAG_API_GetParameter(l_common_param, &param_user_agent, 1);
       if((PARAMBAG_STATUS_OK != parambag_status) || (PARAMBAG_PARAMETER_VALID != param_user_agent.validity) )
       {
           NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Failed to fetch user agent[Error Code:%d]",parambag_status));
          status = NAV_STATUS_NOT_OK;
       }
       else
       {
           memcpy(user_agent, param_user_agent.data.string_data.string, param_user_agent.data.string_data.string_len);
       }
       NAV_PORT_free(param_user_agent.data.string_data.string);
   }

   NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"return status 0X%X",status));

   return status;
}


/******************************************************************************
 *
 *  Function Name : NAV_AddDeviceFilter
 *
 ******************************************************************************/
 /*!
 *     \brief   This function is used to featch the Device Filter parameters from
 *              Navigator Common Parambag.
 *
 *     \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK -  On successful operation
 *                           2. NAV_STATUS_NOT_OK - On failure condition
 *
 ******************************************************************************/
NAV_API_STATUS NAV_AddDeviceFilter(NAV_DEVICE_FILTER *p_dev_filters)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;

    status = NAV_COMMON_GetAggParamFromParamBag(l_common_param,
                NAV_PARAM_TYPE_DISCOVERY_DEVICE_FILTER, (void*)p_dev_filters);
    return status;
}


 /******************************************************************************
 *
 *  Function Name : NAV_GetSortCapabilities
 *
 ******************************************************************************/
 /*!
 *     \brief This is the handler function used to stop the Navigator device discovery.
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If succesful with the Un-Initialisation
 *                           2. NAV_STATUS_NOT_OK - If Un-Initialisation failed because all applications for
 *                               Navigator are not destroyed
 ******************************************************************************/
NAV_API_STATUS NAV_GetSortCapabilities(NAV_INT32 upnp_handle, NAV_UBYTE *cds_ctrl_url,
                                         NAV_UBYTE *sort_capabilities)
{
    upnp_handle = upnp_handle; /*To Avoid PC Lint warnings*/
    cds_ctrl_url = cds_ctrl_url;/*To Avoid PC Lint warnings*/
    sort_capabilities = sort_capabilities; /*To Avoid PC Lint warnings*/
#if 0
    NAV_API_STATUS status = NAV_STATUS_OK;
    NAV_SHORT upnp_ret = NAV_EC_SUCCESS;

    NAV_LOG_DECLARE_FUNCTION("NAV_GetSortCapabilities");
    NAV_LOG_ENTRY();

    upnp_ret = UpnpGetServiceVarStatus(upnp_handle, (const char *)cds_ctrl_url,
                                       "SortCapabilities", (char *)sort_capabilities);
    if(NAV_EC_SUCCESS != upnp_ret)
    {
        NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL, "UpnpGetServiceVarStatus failed"));
        status =  NAV_STATUS_NOT_OK;
    }

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"return status 0X%X",status));

    NAV_LOG_EXIT();

    return status;
#endif
    return NAV_STATUS_OK;
}

/******************************************************************************
 *
 *  Function Name : NAV_GetSearchCapabilities
 *
 ******************************************************************************/
 /*!
 *     \brief This is the handler function used to stop the Navigator device discovery.
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If succesful with the Un-Initialisation
 *                           2. NAV_STATUS_NOT_OK - If Un-Initialisation failed because all applications for
 *                               Navigator are not destroyed
 ******************************************************************************/
NAV_API_STATUS NAV_GetSearchCapabilities(NAV_INT32 upnp_handle,NAV_UBYTE *cds_ctrl_url,
                                         NAV_UBYTE *search_capabilities)
{
    upnp_handle = upnp_handle; /*To Avoid PC Lint warnings*/
    cds_ctrl_url = cds_ctrl_url;/*To Avoid PC Lint warnings*/
    search_capabilities = search_capabilities; /*To Avoid PC Lint warnings*/
#if 0 /*Currently Unsupported*/
    NAV_API_STATUS ret = NAV_STATUS_OK;
    NAV_SHORT upnp_ret = NAV_EC_SUCCESS;

    NAV_LOG_DECLARE_FUNCTION("NAV_GetSearchCapabilities");

    upnp_ret = UpnpGetServiceVarStatus(upnp_handle, (const char *)cds_ctrl_url,
                                        "SearchCapabilities",  (char *)search_capabilities);
    if(NAV_EC_SUCCESS != upnp_ret)
    {
        NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL, "UpnpGetServiceVarStatus failed"));
        ret =  NAV_STATUS_NOT_OK;
    }

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"return status 0X%X",ret));
    return ret;
#endif
    return NAV_STATUS_OK;
}

/******************************************************************************
 *
 *  Function Name : NAV_Lock
 *
 ******************************************************************************/
 /*!
 *   \brief   This is a wrapper function to OSSempend Interface.
 *
 *   \return  None
 *
 ******************************************************************************/
void NAV_Lock(OS_EVENT *pevent, NAV_USHORT timeout, NAV_UBYTE *err)
{
    OSSemPend(pevent, timeout, err);
}


/******************************************************************************
 *
 *  Function Name : NAV_UnLock
 *
 ******************************************************************************/
 /*!
 *   \brief   This is a wrapper function to OSSempost Interface.
 *
 *   \return  OS_STATUS
 *
 ******************************************************************************/
NAV_USHORT NAV_UnLock(OS_EVENT *pevent)
{
    return (NAV_USHORT) OSSemPost(pevent);
}

/****************************************************************************
*
*  Function Name : NAV_GetParmeterDummy_Callback
******************************************************************************/
/*!
*  \brief   Dummy callback function. It shall be implemented in future phase.
*
*  \return
*
******************************************************************************/
NAV_API_STATUS NAV_GetParmeterDummy_Callback(NAV_SESSION_TYPE session_type,
                                         NAV_OPERATION_HANDLE  session_handle,
                                         NAV_SESSION_PROPERTY *properties,
                                         NAV_USHORT num_properties_requested)
{
    session_type = session_type;         /*To avoid PC Lint Warnings*/
    session_handle = session_handle;     /*To avoid PC Lint Warnings*/
    num_properties_requested = num_properties_requested;/*To avoid PC Lint Warnings*/
    properties = properties;            /*To avoid PC Lint Warnings*/

    return NAV_STATUS_OK;
}

/****************************************************************************
*
*  Function Name : NAV_COMMON_CheckAndSetPartialDevInfoEx
*
******************************************************************************/
/*!
*  \brief       if partial dev info does not exist in param bag get it from discovery session
*                and set it to parambag.
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/

NAV_API_STATUS NAV_COMMON_CheckAndSetPartialDevInfoEx(PARAMBAG_PARAMETER_BAG param_bag)
{
    NAV_API_STATUS nav_status = NAV_STATUS_OK;
    NAV_PARTIAL_DEVICE_INFO * p_partial_dev_info = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_COMMON_CheckAndSetPartialDevInfoEx");

   /*RC: first check partial device info exist then do the the malloc.*/
    p_partial_dev_info = NAV_PORT_malloc(sizeof(NAV_PARTIAL_DEVICE_INFO));
    if(NULL != p_partial_dev_info)
    {
        if(NAV_TRUE != NAV_COMMON_IsPartialDevInfoExist(param_bag))
        {/* New proposal : MDM will not pass dev info , we need to Get it from Disc session */
            nav_status = NAV_COMMON_GetPartialDevInfo(param_bag,p_partial_dev_info);
            if(NAV_STATUS_OK == nav_status)
            {
                nav_status = NAV_COMMON_SetPartialDevInfo(param_bag,p_partial_dev_info);
            }
        }
        NAV_PORT_free(p_partial_dev_info);
    }
    else
    {
        NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,"Memory Allocation failed"));
    }
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "return status %d", nav_status));

    return nav_status;
}


/****************************************************************************
*
*  Function Name : NAV_COMMON_CheckAndSetPartialDevInfo
*
******************************************************************************/
/*!
*  \brief       if partial dev info does not exist in param bag get it from discovery session
*                and set it to parambag.
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
NAV_API_STATUS NAV_COMMON_CheckAndSetPartialDevInfo(NAV_OPERATION_HANDLE browse_session_handle,
                                                    PARAMBAG_PARAMETER_BAG param_bag)
{
    NAV_API_STATUS nav_status = NAV_STATUS_OK;
    NAV_PARTIAL_DEVICE_INFO * p_partial_dev_info = NULL;
    NAV_BROWSE_SESSION * p_session = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_COMMON_CheckAndSetPartialDevInfo");

    if(PARAMBAG_INVALID_HANDLE == param_bag)
    {
       p_session = NAV_BROWSEMGR_GetSessionInfo(browse_session_handle);
       if(NULL != p_session)
       {
          param_bag = p_session->session_parameters;
       }
    }
/*RC: first check partial device info exist then do the the malloc.*/
    p_partial_dev_info = NAV_PORT_malloc(sizeof(NAV_PARTIAL_DEVICE_INFO));
    if(NULL != p_partial_dev_info)
    {
        if(NAV_TRUE != NAV_COMMON_IsPartialDevInfoExist(param_bag))
        {/* New proposal : MDM will not pass dev info , we need to Get it from Disc session */
            nav_status = NAV_COMMON_GetPartialDevInfo(param_bag,p_partial_dev_info);
            if(NAV_STATUS_OK == nav_status)
            {
                nav_status = NAV_COMMON_SetPartialDevInfo(param_bag,p_partial_dev_info);
            }
        }
        NAV_PORT_free(p_partial_dev_info);
    }
    else
    {
        NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,"Memory Allocation failed"));
    }
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "return status %d", nav_status));

    return nav_status;
}


/****************************************************************************
*
*  Function Name : NAV_COMMON_IsPartialDevInfoExist
******************************************************************************/
/*!
*  \brief   Check if partial dev info exist in param bag or not.
*
*  \return
*
******************************************************************************/
NAV_BOOL NAV_COMMON_IsPartialDevInfoExist(NAV_IN  PARAMBAG_PARAMETER_BAG param_bag)
{
    NAV_PARTIAL_DEVICE_INFO * partilal_dev_info = NULL;
    NAV_BOOL ret_status = NAV_FALSE;
    NAV_LOG_DECLARE_FUNCTION("IsPartialDevInfoExist");

    partilal_dev_info = (NAV_PARTIAL_DEVICE_INFO *)NAV_PORT_malloc(sizeof(NAV_PARTIAL_DEVICE_INFO));
    if(NULL != partilal_dev_info)
    {
        memset(partilal_dev_info, 0, sizeof(NAV_PARTIAL_DEVICE_INFO));

        if(NAV_STATUS_OK == NAV_COMMON_GetAggParamFromParamBag(param_bag,NAV_PARAM_TYPE_BROWSE_SEARCH_DEVICE_INFO,
                                                               partilal_dev_info))
        {
            ret_status = NAV_TRUE;
        }
        NAV_PORT_free(partilal_dev_info);
        partilal_dev_info = NULL;
    }
    else
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING, "Memory Allocation Failed"));
    }
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "return status %d", ret_status));

    return ret_status;
}

/****************************************************************************
*
*  Function Name : NAV_COMMON_GetPartialDevInfo
******************************************************************************/
/*!
*  \brief   Get partial dev info from discovery session using discovery seesion handle and udn.
*
*  \return
*
******************************************************************************/
static NAV_UBYTE * NAV_COMMON_GetStringInfoFromPBag(PARAMBAG_PARAMETER_BAG caller_bag,
                                                    PARAMBAG_PARAM_TYPE ptype)
{
    NAV_UBYTE * p_str = NULL;
    PARAMBAG_BAG_PARAMETER pbag_param = {0};
    PARAMBAG_API_STATUS pbag_status = PARAMBAG_STATUS_NOT_OK;
    NAV_LOG_DECLARE_FUNCTION("NAV_COMMON_GetStringInfoFromPBag");

    pbag_param.type = ptype;
    pbag_param.data_type = PARAMBAG_PARAM_DATATYPE_STRING;
    pbag_param.data.string_data.string = NAV_PORT_malloc(NAV_MAX_URI_LEN);
    if(NULL != pbag_param.data.string_data.string)
    {
        pbag_status = PARAMBAG_API_GetParameter(caller_bag, &pbag_param, 1);

        if((PARAMBAG_STATUS_OK == pbag_status) && (PARAMBAG_PARAMETER_VALID == pbag_param.validity))
        {
            p_str = pbag_param.data.string_data.string;
        }
        else
        {
            NAV_PORT_free(pbag_param.data.string_data.string);
            pbag_param.data.string_data.string = NULL;
            NAV_LOG_CAUTION((NAV_TRACE_INFO_CAUTION,"Parambag Fetch failed for data[%d] : %d", ptype, pbag_status));
        }
    }
    else
    {
        NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,"Memory allocation failed"));
    }
    return p_str; /*NOTE: Caller has to free the allocated memory*/
}

static NAV_ULONG NAV_COMMON_GetDiscoveryHandle(NAV_BYTE * p_str)
{
    NAV_ULONG discovery_handle = 0;
    NAV_UBYTE nav_index = 0;


    for(nav_index = 0; (p_str[nav_index] != '\0') ; nav_index++)
    {
      discovery_handle = ((discovery_handle<<3) + (discovery_handle<<1) + (p_str[nav_index] - '0'));
    }
    return discovery_handle;
}

static NAV_API_STATUS NAV_COMMON_GetPartialDevInfoSanity(NAV_PARTIAL_DEVICE_INFO *partial_dev_info)
{
    NAV_API_STATUS nav_status = NAV_STATUS_OK;
    NAV_LOG_DECLARE_FUNCTION("NAV_COMMON_GetPartialDevInfoSanity");

    if(NULL == partial_dev_info)
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING, "Received NULL parameters"));
        nav_status = NAV_STATUS_NOT_OK;
    }

    return nav_status;
}

static NAV_API_STATUS NAV_COMMON_UDNStringSanity(NAV_UBYTE* udn_str)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    if(NULL != udn_str)
    {
        if(NAV_STRLEN(udn_str) < NAV_MAX_UDN_LEN)
            nav_status = NAV_STATUS_OK;
    }
    return nav_status;
}

NAV_API_STATUS NAV_COMMON_GetSessionPropertyInfo(NAV_PARTIAL_DEVICE_INFO *p_dev_info,
                                                NAV_UBYTE* udn_str, NAV_BYTE* disc_handle_str)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_DEVICE_INFO_REQUEST_STRING device_info_req;
    NAV_SESSION_PROPERTY session_properties;
    NAV_ULONG disc_handle = 0;

    NAV_LOG_DECLARE_FUNCTION("NAV_COMMON_GetSessionPropertyInfo");
    NAV_LOG_ENTRY();

    memset(&session_properties, 0, sizeof(NAV_SESSION_PROPERTY));

    if(NAV_STATUS_OK == NAV_COMMON_UDNStringSanity(udn_str))
    {
        memset(p_dev_info, 0x0, sizeof(NAV_PARTIAL_DEVICE_INFO));
        memset(&device_info_req, 0, sizeof(NAV_DEVICE_INFO_REQUEST_STRING));

        disc_handle = NAV_COMMON_GetDiscoveryHandle(disc_handle_str);
        (device_info_req.application_mem).allocated_memory = (void *)p_dev_info;
        (device_info_req.application_mem).allocate_size = sizeof(NAV_PARTIAL_DEVICE_INFO);

        NAV_STRNCPY(device_info_req.device_string, udn_str, NAV_STRLEN(udn_str));
        device_info_req.device_string[NAV_STRLEN(udn_str)] = '\0';

        device_info_req.type_of_request = NAV_DEVICE_INFO_PARTIAL;

        session_properties.type                   =   NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST_STRING;
        session_properties.data.aggr_data.data    =   (void *)&device_info_req;
        session_properties.data.aggr_data.data_len=   sizeof(NAV_DEVICE_INFO_REQUEST_STRING);

        nav_status = NAVIGATOR_API_GetSessionProperties (NAV_SESSION_TYPE_DISCOVERY_SESSION,
                                                         disc_handle, &session_properties, 1,
                                                         NAV_GetParmeterDummy_Callback);
    }
    else
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING, "UDN String Sanity failed"));
    }
    return nav_status;
}

NAV_API_STATUS NAV_COMMON_GetPartialDevInfo(PARAMBAG_PARAMETER_BAG param_bag,NAV_PARTIAL_DEVICE_INFO *partial_dev_info)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_UBYTE * pstr = NULL;
    NAV_LOG_DECLARE_FUNCTION("NAV_COMMON_GetPartialDevInfo");

    if(NAV_STATUS_OK == NAV_COMMON_GetPartialDevInfoSanity(partial_dev_info))
    {
        pstr = NAV_COMMON_GetStringInfoFromPBag(param_bag, (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_DEVICE_ID);
        if(NULL != pstr)
        {
            nav_status = GetDeviceInfo(partial_dev_info, pstr);

            NAV_PORT_free(pstr);
        }
    }
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "return status 0x%x", nav_status));
    return nav_status;
}

/****************************************************************************
*
*  Function Name : NAV_COMMON_SetPartialDevInfo
******************************************************************************/
/*!
*  \brief   Set partial dev info to param bag.
*
*  \return
*
******************************************************************************/
NAV_API_STATUS NAV_COMMON_SetPartialDevInfo(PARAMBAG_PARAMETER_BAG param_bag,
                                            NAV_PARTIAL_DEVICE_INFO *partial_dev_info)
{
    PARAMBAG_API_STATUS parambag_status = PARAMBAG_STATUS_OK;
    PARAMBAG_BAG_PARAMETER setparam     = {0};
    NAV_API_STATUS nav_status           = NAV_STATUS_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_COMMON_SetPartialDevInfo");
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Friendly_name[%s] - udn[%s] - device_number[%d]",
            partial_dev_info->friendly_name, partial_dev_info->udn,partial_dev_info->device_number));

    setparam.type                       = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_BROWSE_SEARCH_DEVICE_INFO;
    setparam.data_type                  = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
    setparam.validity                   = PARAMBAG_PARAMETER_VALID;
    setparam.data.aggr_data.data        = partial_dev_info;
    setparam.data.aggr_data.data_len    = sizeof(NAV_PARTIAL_DEVICE_INFO);

    parambag_status = PARAMBAG_API_SetParameter(param_bag, &setparam, 1);
    if (PARAMBAG_STATUS_OK != parambag_status)
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                    "Failed to Set partial dev info in parambag [Status:%d]", parambag_status));
        nav_status = NAV_STATUS_NOT_OK;
    }

    return nav_status;
}

/******************************************************************************
 *
 *  Function Name : NAV_Set_DevFilter_Property
 *
 ******************************************************************************/
 /*!
 *   \brief   This function creates a System string for DeviceFilter and sets
 *            with SSM_UPNP.
 *
 *
 *   \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - On success
 *                           2. NAV_STATUS_NOT_OK - On Failure
 ******************************************************************************/
static NAV_API_STATUS NAV_COMMON_CreateDevFilterSysString(NAV_DEVICE_FILTER * p_dev_filter,
                                                          SYSTEMSTRING_Handle *dev_filter_str)
{
    NAV_API_STATUS nav_status = NAV_STATUS_OK;
    NAV_UBYTE l_index = 0;
    NAV_ULONG sys_status;

    NAV_LOG_DECLARE_FUNCTION("NAV_COMMON_CreateDevFilterSysString");

    for (l_index = 0; l_index < p_dev_filter->number_of_device_filters; l_index++)
    {
        sys_status = SYSTEMSTRING_Create((const uint8_t *)p_dev_filter->device_filters[l_index].string,
                                         (uint8_t)(p_dev_filter->device_filters[l_index].string_len),
                                         SYSTEMSTRING_ENCODING_UTF8, SYSTEMLANG_ISO639_any,
                                         (bool)NAV_TRUE, &dev_filter_str[l_index]);
        if(SYSTEMSTRING_STATUS_OK != sys_status)
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                     "Unable to create SYSTEMSTRING for DevFilter setting [error:0x%x]", sys_status));
            nav_status = NAV_STATUS_NOT_OK;
            break;
        }
    }

    return nav_status;
}

static NAV_API_STATUS NAV_COMMON_SetDevFilterSysString(NAV_DEVICE_FILTER * p_dev_filter,
                                                       SYSTEMSTRING_Handle *dev_filter_str)
{
    NAV_API_STATUS nav_status = NAV_STATUS_OK;
    NAV_ULONG  sys_status;

    NAV_LOG_DECLARE_FUNCTION("NAV_COMMON_SetDevFilterSysString");

    sys_status = SSM_UPNP_SetClientStringProperty(SSM_UPNP_ClientPropertyType_DeviceFilter,
                                                  p_dev_filter->number_of_device_filters,
                                                  &(dev_filter_str[0]));
    if(SSM_UPNP_STATUS_OK != sys_status)
    {
       NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                 "Failure at SSM_UPNP_SetClientStringProperty():DevFilter [error:0x%x]",sys_status));
       nav_status = NAV_STATUS_NOT_OK;
    }
    return nav_status;
}

static void NAV_COMMON_DestroyDevFilterSysString(NAV_DEVICE_FILTER *p_dev_filter,
                                                 SYSTEMSTRING_Handle *dev_filter_str)
{
    NAV_USHORT l_index = p_dev_filter->number_of_device_filters;

    if(NULL != dev_filter_str)
    {
        while((l_index > 0) && (SYSTEMSTRING_NULL_HANDLE != dev_filter_str[l_index]))
        {
            (void)SYSTEMSTRING_Destroy(dev_filter_str[--l_index]);
        }
    }
}

static void NAV_COMMON_InitDevFilterStr(SYSTEMSTRING_Handle *p_handle)
{
    NAV_UBYTE l_index = 0;
    while(l_index < NAV_MAX_NUM_OF_DEVICE_FILTERS)
    {
        p_handle[l_index] = SYSTEMSTRING_NULL_HANDLE;
        l_index++;
    }
}

static NAV_API_STATUS NAV_Set_DevFilter_Property(void)
{
    NAV_API_STATUS  ret_status = NAV_STATUS_OK;
    NAV_UBYTE  l_index = 0;
    NAV_DEVICE_FILTER dev_filter_info = {0};
    SYSTEMSTRING_Handle dev_filter_str[NAV_MAX_NUM_OF_DEVICE_FILTERS];

    NAV_LOG_DECLARE_FUNCTION("NAV_Set_DevFilter_Property");
    NAV_COMMON_InitDevFilterStr(dev_filter_str);

    ret_status = NAV_AddDeviceFilter(&dev_filter_info);
    while((NAV_FP_DevFilterSettingHdlrs[l_index] != NULL) && (NAV_STATUS_OK == ret_status))
    {
        ret_status = NAV_FP_DevFilterSettingHdlrs[l_index](&dev_filter_info, &(dev_filter_str[0]));
        l_index++;
    }

    if(NAV_STATUS_OK != ret_status)
        NAV_COMMON_DestroyDevFilterSysString(&dev_filter_info, dev_filter_str);

    NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Return Status:%x", ret_status));

    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : NAV_COMMON_GetAuthenticationSettingForDevice
 *
 ******************************************************************************/
 /*!
 *   \brief   This function is used to identtify the authetication type required
 *               for a particular server type.
 *
 *   \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - On success
 *                           2. NAV_STATUS_NOT_OK - On Failure
 ******************************************************************************/
NAV_AUTHENTICATION_TYPE NAV_COMMON_GetAuthenticationSettingForDevice(NAV_SERVER_TYPE server_type)
{
    NAV_PARAM_AUTHENTICATION_SETTINGS nav_auth_settings;
    NAV_AUTHENTICATION_TYPE authentication_type = NAV_AUTHENTICATION_TYPE_NONE;

    NAV_LOG_DECLARE_FUNCTION("NAV_COMMON_GetAuthenticationSettingForDevice");

    memset(&nav_auth_settings, 0x00, sizeof(NAV_PARAM_AUTHENTICATION_SETTINGS));

    if (NAV_STATUS_OK == NAV_COMMON_GetAggParamFromParamBag(l_common_param,
                   NAV_PARAM_TYPE_AUTHENTICATION_SETTINGS, (void*)&nav_auth_settings))
    {
        authentication_type = NAV_COMMON_GetAuthTypeForServer(&nav_auth_settings, server_type);
    }
    else
    {
        NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                    "Unable to retrieve param NAV_PARAM_TYPE_AUTHENTICATION_SETTINGS"\
                    " from parambag. Hence authentication type will be NONE"));
    }

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "Authentication setting as"\
        " provided by APP for server type[%d] is [%d]", server_type,
        authentication_type));

    return authentication_type;
}

/******************************************************************************
 *
 *  Function Name: NAV_COMMON_GetAuthTypeForServer
 *
 ******************************************************************************/
 /*!
 *   \brief   This function is used to identtify the authetication type required
 *               for a particular server type.
 *
 *   \return  NAV_AUTHENTICATION_TYPE
 ******************************************************************************/
static NAV_AUTHENTICATION_TYPE NAV_COMMON_GetAuthTypeForServer(
                      NAV_PARAM_AUTHENTICATION_SETTINGS *nav_auth_settings,
                      NAV_SERVER_TYPE server_type)
{
    NAV_UBYTE  l_index = 0;
    NAV_AUTHENTICATION_TYPE authentication_type = NAV_AUTHENTICATION_TYPE_NONE;

    for (l_index = 0; l_index < nav_auth_settings->no_of_servers; l_index++)
    {
        if(server_type == nav_auth_settings->auth_settings[l_index].server_type)
        {
            authentication_type = nav_auth_settings->auth_settings[l_index].authentication_type;
            break;
        }
    }

    return authentication_type;
}

/******************************************************************************
 *
 *  Function Name : NAV_Set_AcceptLanguage_Property
 *
 ******************************************************************************/
 /*!
 *   \brief   This function sets the Accept-Language configuration with SSM_UPNP
 *
 *   \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - On success
 *                           2. NAV_STATUS_NOT_OK - On Failure
 ******************************************************************************/
NAV_API_STATUS NAV_Set_AcceptLanguage_Property(NAV_UBYTE * accept_lang_str)
{
    NAV_API_STATUS  ret_status = NAV_STATUS_NOT_OK;
    SYSTEMLANG_ISO639 sys_lang_hdl = SYSTEMLANG_ISO639_english;

    if(NULL != accept_lang_str)
    {
        if(NAV_STRCMP(accept_lang_str, NAV_SYSSTRING_HEBREW) == 0)
        {
            sys_lang_hdl = SYSTEMLANG_ISO639_hebrew;
        }
        else if(NAV_STRCMP(accept_lang_str, NAV_SYSSTRING_RUSSIAN) == 0)
        {
            sys_lang_hdl = SYSTEMLANG_ISO639_russian;
        }
    }

    if(SSM_UPNP_STATUS_OK == SSM_UPNP_SetClientLangProperty(SSM_UPNP_ClientPropertyType_AcceptLanguage,
                                                            1,  &sys_lang_hdl))
    {
        ret_status = NAV_STATUS_OK;
    }

    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : NAV_Set_UserAgent_Property
 *
 ******************************************************************************/
 /*!
 *   \brief   This function creates a System string for UA and sets with SSM_UPNP
 *
 *
 *   \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - On success
 *                           2. NAV_STATUS_NOT_OK - On Failure
 ******************************************************************************/
static NAV_API_STATUS NAV_Set_UserAgent_Property(void)
{
    NAV_API_STATUS  ret_status = NAV_STATUS_OK;
    NAV_ULONG   sys_status;
    NAV_UBYTE   user_agent_str[NAV_MAX_USER_AGENT_LEN] = {0};
    SYSTEMSTRING_Handle user_agent_sys_string_hdl = SYSTEMSTRING_NULL_HANDLE;

    ret_status = NAV_AddUserAgent(&user_agent_str[0]);
    if(NAV_STATUS_OK == ret_status)
    {
        ret_status = NAV_STATUS_NOT_OK;
        sys_status = SYSTEMSTRING_Create((const uint8_t *)&user_agent_str[0],
                                         (uint8_t)(NAV_STRLEN(user_agent_str)),
                                         SYSTEMSTRING_ENCODING_UTF8,
                                         SYSTEMLANG_ISO639_any, (bool)NAV_TRUE,
                                         &user_agent_sys_string_hdl);
        if(SYSTEMSTRING_STATUS_OK == sys_status)
        {
            sys_status = SSM_UPNP_SetClientStringProperty(SSM_UPNP_ClientPropertyType_UserAgent,
                                                          1U, &user_agent_sys_string_hdl);
            if(SSM_UPNP_STATUS_OK != sys_status)
            {
                (void)SYSTEMSTRING_Destroy(user_agent_sys_string_hdl);
            }
            else
            {
                ret_status = NAV_STATUS_OK;
            }
        }
    }

    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : NAV_SetConfigParameters
 *
 ******************************************************************************/
 /*!
 *   \brief   This function sets the User Agent & Device filter parameters to SSM_UPNP
 *
 *
 *   \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - On success
 *                           2. NAV_STATUS_NOT_OK - On Failure
 ******************************************************************************/
NAV_API_STATUS NAV_SetConfigParameters(void)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_SetConfigParameters");
    NAV_LOG_ENTRY();

    if(NAV_STATUS_OK != NAV_Set_UserAgent_Property())
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                        "Unable to set User Agent Property with SSM_UPNP"));
    }
    else if(NAV_STATUS_OK != NAV_Set_DevFilter_Property())
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                        "Unable to set Device Filter Property with SSM_UPNP"));
    }
    else
    {
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                            "Successfully initialized Configuration properties with SSM_UPNP"));
        status = NAV_STATUS_OK;
    }

    NAV_LOG_EXIT();
    return status;
}

/******************************************************************************
 *
 *  Function Name : NAV_COMMON_DestroyEventHdlrPayload
 *
 ******************************************************************************/
 /*!
 *   \brief
 *
 *   \return
 *
 ******************************************************************************/
void NAV_COMMON_DestroyEventHdlrPayload(void * p_payload)
{
    if(NULL != p_payload)
    {
        NAV_PORT_free(p_payload);
        p_payload = NULL;
    }
}

/*******************************************************************************
 *
 *  Function Name : NAV_COMMON_SendDestroySyncPostEvent
 *
 *******************************************************************************/
/*!
 *  \brief    : This function sends a Sync post event to navigator task
 *
 *  \param[in]: NAV_OPERATION_HANDLE - Browse/Search session handle
 *  \param[in]: NAV_USER_COOKIE -user context for request/response
 *
 *  \return   : NAV_API_STATUS
 *                      NAV_STATUS_NOT_OK - Failed to destroy browse/searh
 *                      NAV_STATUS_OK - Successfully destroyed browse/searh
 *
 *******************************************************************************/
NAV_API_STATUS NAV_COMMON_SendDestroySyncPostEvent(NAV_OPERATION_HANDLE session_handle,
                                                                                                                       NAV_USER_COOKIE user_cookie,
                                                                                                                       NAV_INT_EventHandler event_handler)
{/*ULive01302845*/
    NAV_USHORT timeout_val = 0; /*Infinite timeout*/
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_INT_PAYLOAD worker_thrd_paylaod;
    PL_NAVIGATOR_DESTROY payload;
    PL_NAVIGATOR_DESTROY_RESPONSE ret_pl;
    NAV_ULONG ret_ev;

    NAV_LOG_DECLARE_FUNCTION("NAV_COMMON_SendDestroySyncPostEvent");

    payload.session_handle = session_handle;
    payload.user_ctx = user_cookie;

    worker_thrd_paylaod.type            = NAV_INT_PAYLOAD_TYPE_DESTROY;
    worker_thrd_paylaod.pHandler_param  = (void *)&payload;
    worker_thrd_paylaod.handler         = event_handler;

     if (OSQEasyPostSyncTimeout(&worker_thrd_paylaod,
                                sizeof(NAV_INT_PAYLOAD),
                                NAV_EV_QUEUE,
                                OSGetTaskID(),
                                NAV_TASK_ID,
                                NAV_EV_NEW_WORK,
                                &ret_ev,
                                (void *)&ret_pl,
                                sizeof(ret_pl),
                                timeout_val) != OS_NO_ERR)
     {
         NAV_LOG_CRITICAL((NAV_TRACE_INFO_LOW_REPORT,"OSQEasyPostSync failed with status"));
     }
     else
     {
         status = (NAV_API_STATUS)ret_pl.return_status;
         NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                    "Destroy event posting is successful 0X%X",status));
     }
     return status;
}


/******************************************************************************
 *
 *  Function Name : NAV_COMMON_GetAggParamFromParamBag
 *
 ******************************************************************************/
/*!
 *  \brief This is the function used to get aggregate param from param bag.
 *
 *  \param[in]   param_bag                    - parameter bag containing parameters
 *                   param_type                   - Param type to search in param bag.
 *  \param[out] payload                        - out structure
 *
 *  \return   : NAV_API_STATUS
 *                 NAV_STATUS_ASYNC - Successfully initiated Search operation request
 *                 NAV_STATUS_NOT_OK - Failed to initiate Search operation request
 ******************************************************************************/
static NAV_ULONG NAV_COMMON_GetPayloadSize(NAV_PARAM_TYPE  param_type)
{
    NAV_ULONG payload_size = NAV_INVALID_HANDLE;
    NAV_LOG_DECLARE_FUNCTION("NAV_COMMON_GetPayloadSize");

    switch(param_type)
    {
        case NAV_PARAM_TYPE_SEARCH_CONFIGURATION:
        {
            payload_size = sizeof(NAV_SEARCH_CONFIGURATION);
        }
        break;

        case NAV_PARAM_TYPE_SEARCH_REQD_ASSET_TYPE:
        {
            payload_size = sizeof(NAV_SEARCH_REQD_ASSET_TYPE);
        }
        break;

        case NAV_PARAM_TYPE_SEARCH_SEARCH_CRITERIA:
        {
            payload_size = sizeof(NAV_SEARCH_SEARCH_CRITERIA);
        }
        break;

        case NAV_PARAM_TYPE_SEARCH_SORT_CRITERIA:
        {
            payload_size = sizeof(NAV_SEARCH_SORT_CRITERIA);
        }
        break;

        case NAV_PARAM_TYPE_SEARCH_FILTERS:
        {
            payload_size = sizeof(NAV_SEARCH_REQD_FILTERS);

        }
        break;

        case NAV_PARAM_TYPE_BROWSE_SEARCH_DEVICE_INFO:
        {
            payload_size = sizeof(NAV_PARTIAL_DEVICE_INFO);
        }
        break;

        case NAV_PARAM_TYPE_BROWSE_SEARCH_SORT_CRITERIA:
        {
            payload_size = sizeof(NAV_PARAM_SORT_CRITERIA);
        }break;

        case NAV_PARAM_TYPE_DISCOVERY_DEVICE_FILTER:
        {
            payload_size = sizeof(NAV_DEVICE_FILTER);
        }
		break;

        case NAV_PARAM_TYPE_AUTHENTICATION_SETTINGS:
        {
            payload_size = sizeof(NAV_PARAM_AUTHENTICATION_SETTINGS);
        }
        break;

        default:
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL, "Unknown param type [%d]", param_type));
        }
    }
    return payload_size;
}

static NAV_API_STATUS NAV_COMMON_GetParamFromPBag(NAV_PARAM_TYPE  param_type, PARAMBAG_PARAMETER_BAG clnt_pbag,
                                                  void *clnt_payload, NAV_ULONG payload_size)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    PARAMBAG_API_STATUS pbag_status = PARAMBAG_STATUS_NOT_OK;
    PARAMBAG_BAG_PARAMETER get_param;
    NAV_LOG_DECLARE_FUNCTION("NAV_COMMON_GetParamFromPBag");

    /*RC: Avoid using 'get_param.data.aggr_data.data' and directly use client memory*/
    get_param.data.aggr_data.data = NAV_PORT_malloc(payload_size);
    if(NULL != get_param.data.aggr_data.data)
    {
        get_param.type = (PARAMBAG_PARAM_TYPE)param_type;
        get_param.data_type = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
        get_param.data.aggr_data.data_len = payload_size;

        pbag_status = PARAMBAG_API_GetParameter(clnt_pbag, &get_param, 1);
        if ((PARAMBAG_STATUS_OK != pbag_status) || (PARAMBAG_PARAMETER_VALID != get_param.validity))
        {
            NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                        "NAV_COMMON_GetParamFromPBag failed and status = 0X%X get_param.validity = %d ",pbag_status , get_param.validity));
        }
        else
        {
            if(NULL != get_param.data.aggr_data.data)
            {
                memcpy(clnt_payload, get_param.data.aggr_data.data, payload_size);
                nav_status = NAV_STATUS_OK;
            }
            else
            {
                NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,"NULL Parameter is stored in ParamBag"));
            }
        }
        NAV_PORT_free(get_param.data.aggr_data.data);
    }
    return nav_status;
}

/*RC: LOW: The caller of this function shld pass the Payload Size and remove use of function NAV_COMMON_GetPayloadSize*/
NAV_API_STATUS NAV_COMMON_GetAggParamFromParamBag(PARAMBAG_PARAMETER_BAG clnt_pbag,
                                                NAV_PARAM_TYPE  param_type,void *clnt_payload)
{
    NAV_ULONG payload_size = 0;
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_LOG_DECLARE_FUNCTION("NAV_COMMON_GetAggParamFromParamBag");

    payload_size = NAV_COMMON_GetPayloadSize(param_type);
    if(0 != payload_size)
    {
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Payload Size:%ld", payload_size));

        nav_status = NAV_COMMON_GetParamFromPBag(param_type, clnt_pbag, clnt_payload, payload_size);
    }

    return nav_status;
}


NAV_ULONG NAV_COMMON_GetRTCTics(void)
{
    return OSTimeGet();
}

/*******************************************************************************
*
*  Function Name : NAV_Verify_Manufacturer_Type
*
*******************************************************************************/
/*!
*  \brief    :This function checks model description, if it is TVERSITY returns 1 and
*             otherwised returns 0
*
*  \param[in]: model_name *  - model name of DEVICE
*
*   \return Other  NAV_TRUE value if it is TVERSITY.
*   \return        NAV_FALSE value if it is not TVERSITY.
*
*******************************************************************************/
NAV_BOOL NAV_Verify_Manufacturer_Type(NAV_UBYTE *model_desc)
{
    NAV_BOOL ret_status = NAV_TRUE;

    if((0 != (NAV_STRCMP(model_desc, NAV_MEDIASHARE_STR))))
    {
        ret_status = NAV_FALSE;
    }
    return ret_status;
}

/*CQ01461654*/
NAV_BOOL NAV_COMMON_IsNavSessionTypeValid(NAV_SESSION_TYPE session_type)
{
    NAV_BOOL ret_val = NAV_FALSE;

    if((session_type >= NAV_SESSION_TYPE_DISCOVERY_SESSION) &&
       (session_type <= NAV_SESSION_TYPE_SEARCH_SESSION))
    {
        ret_val = NAV_TRUE;
    }

    return ret_val;
}

NAV_BOOL NAV_COMMON_IsNaviSessionIdValid(NAV_OPERATION_HANDLE session_id)
{
    NAV_BOOL ret_val = NAV_FALSE;

    if(NAV_INVALID_HANDLE != session_id)
    {
        ret_val = NAV_TRUE;
    }

    return ret_val;
}

/*******************************************************************************
 *
 *  Function Name : NAV_COMMON_SetActionResultInPBag
 *
 *******************************************************************************/
/*!
 *  \brief    : This function sets the action result format type(obj handle or aggr)
 *              in to given parameter bag.
 *
 *  \param[in]: PARAMBAG_PARAMETER_BAG  - Handle to Caller's parambag
 *  \param[in]: NAV_ACTION_RESULT_FORMAT - Caller's action result format type
 *
 *  \return   : None
 *******************************************************************************/
void NAV_COMMON_SetActionResultInPBag(PARAMBAG_PARAMETER_BAG param_bag, NAV_ACTION_RESULT_FORMAT result_format)
{/*ULive01723356*/
    PARAMBAG_API_STATUS parambag_status = PARAMBAG_STATUS_OK;
    PARAMBAG_BAG_PARAMETER setparam     = {0};

    NAV_LOG_DECLARE_FUNCTION("NAV_COMMON_SetActionResultInPBag");

    setparam.type           = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_ACTION_RESULT_FORMAT;
    setparam.data_type      = PARAMBAG_PARAM_DATATYPE_INT;
    setparam.validity       = PARAMBAG_PARAMETER_VALID;
    setparam.data.int_value = (PARAMBAG_ULONG)result_format;

    parambag_status = PARAMBAG_API_SetParameter(param_bag, &setparam, 1);
    if (PARAMBAG_STATUS_OK != parambag_status)
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                    "Failed to Set Action Result format in parambag [Status:%d]", parambag_status));
    }
}

/*******************************************************************************
 *
 *  Function Name :NAV_COMMON_GetActionTypeFromDeviceInformation
 *
 *******************************************************************************/
/*!
 *  \brief    : This function returns response type based on device's manufacterer
 *              information.
 *
 *  \param[in]: NAV_PARTIAL_DEVICE_INFO *: Pointer to Device Partial Information
 *
 *  \return   : NAV_RESPONSE_TYPE
 *                              - NAV_MEDIASHARE_RESPONSE: For 'Yes'(TVersity)
 *                              - NAV_MRDVR_RESPONSE: For MRDVR/Default scenario
 *******************************************************************************/
NAV_RESPONSE_TYPE NAV_COMMON_GetActionTypeFromDeviceInformation(NAV_PARTIAL_DEVICE_INFO *p_dev_info)
{/*ULive01723356*/
    NAV_RESPONSE_TYPE action_type = NAV_INVALID_RESPONSE;

    NAV_LOG_DECLARE_FUNCTION("NAV_COMMON_GetActionTypeFromDeviceInformation");

    if(NAV_Verify_Manufacturer_Type(p_dev_info->manufacturer_name))
    {
        action_type = NAV_MEDIASHARE_RESPONSE;
    }
    else
    {
        action_type = NAV_MRDVR_RESPONSE;
    }
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "Action Type: %d [ManufacturerName:%s]",
                        action_type, p_dev_info->manufacturer_name));
    return action_type;
}

/*******************************************************************************
 *
 *  Function Name :NAV_COMMON_GetPDevInfoFromPBag
 *
 *******************************************************************************/
/*!
 *  \brief    : This function reads partial device information structure from given
 *              parameter bag handle and returns to caller.
 *
 *  \param[in]: PARAMBAG_PARAMETER_BAG : Caller's parameter bag handle
 *
 *  \return   : NAV_PARTIAL_DEVICE_INFO *
 *                            - Pointer to Partial Device Information - On Success
 *                            - NULL - On error
 * NOTE: Caller of this function should free them allocated memory pointer on success
 *******************************************************************************/
NAV_PARTIAL_DEVICE_INFO * NAV_COMMON_GetPDevInfoFromPBag(PARAMBAG_PARAMETER_BAG param_bag)
{/*ULive01723356*/
    NAV_PARTIAL_DEVICE_INFO * p_partial_dev_info = NULL;
    NAV_LOG_DECLARE_FUNCTION("NAV_COMMON_GetPDevInfoFromPBag");

    p_partial_dev_info = NAV_PORT_malloc(sizeof(NAV_PARTIAL_DEVICE_INFO));
    if(NULL != p_partial_dev_info)
    {
        if(NAV_STATUS_OK != NAV_COMMON_GetAggParamFromParamBag(param_bag,NAV_PARAM_TYPE_BROWSE_SEARCH_DEVICE_INFO,
                                                               p_partial_dev_info))
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Failed to fetch Partial Device Information from PBag"));
            NAV_PORT_free(p_partial_dev_info);
            p_partial_dev_info = NULL;
        }
    }
    /*NOTE: Caller of this function should de-allocate memory resource of DevInformation on success*/
    return p_partial_dev_info;
}

/*******************************************************************************
 *
 *  Function Name :NAV_COMMON_GetActionTypeFromPBag
 *
 *******************************************************************************/
/*!
 *  \brief    : This function fetches action response type from given parameter bag
 *
 *  \param[in]: PARAMBAG_PARAMETER_BAG : Caller's parameter bag handle
 *
 *  \return   : NAV_RESPONSE_TYPE
 *                   - NAV_MRDVR_RESPONSE - When application configure for 'NDS'
 *                   - NAV_MEDIASHARE_RESPONSE - When application configure for 'Yes'
 *                   - NAV_INVALID_RESPONSE - When received invalid Parambag handle
 *******************************************************************************/
NAV_RESPONSE_TYPE NAV_COMMON_GetActionTypeFromPBag(PARAMBAG_PARAMETER_BAG param_bag)
{/*ULive01723356*/
    NAV_PARTIAL_DEVICE_INFO * p_partial_dev_info = NULL;
    NAV_RESPONSE_TYPE action_type = NAV_INVALID_RESPONSE;

    p_partial_dev_info = NAV_COMMON_GetPDevInfoFromPBag(param_bag);
    if(NULL != p_partial_dev_info)
    {
        action_type = NAV_COMMON_GetActionTypeFromDeviceInformation(p_partial_dev_info);
        NAV_PORT_free(p_partial_dev_info);
    }
    return action_type;
}

/*******************************************************************************
 *
 *  Function Name : NAV_COMMON_SetActionResultFormat
 *
 *******************************************************************************/
/*!
 *  \brief    : This function sets the required action result format type for the caller
 *              based on the device information.
 *
 *  \param[in]: PARAMBAG_PARAMETER_BAG  - Handle to Caller's parambag
 *
 *  \return   : None
 *******************************************************************************/
void NAV_COMMON_SetActionResultFormat(PARAMBAG_PARAMETER_BAG param_bag)
{/*ULive01723356*/
    NAV_RESPONSE_TYPE action_result_type = NAV_INVALID_RESPONSE;

    action_result_type = NAV_COMMON_GetActionTypeFromPBag(param_bag);
    if(NAV_MRDVR_RESPONSE == action_result_type)
    {
        NAV_COMMON_SetActionResultInPBag(param_bag, NAV_ACTION_RESULT_FORMAT_OBJECT_HANDLE);
    }
    else
    {
        NAV_COMMON_SetActionResultInPBag(param_bag, NAV_ACTION_RESULT_FORMAT_AGGREGATE);
    }
}

/*******************************************************************************
 *
 *  Function Name : NAV_COMMON_GetServerTypeFromManufacturer
 *
 *******************************************************************************/
/*!
 *  \brief    : Function to find the server type from manufacturer.
 *
 *  \param[in]: NAV_UBYTE  *p_manufacturer
 *
 *  \return   : NAV_SERVER_TYPE
 *******************************************************************************/
NAV_SERVER_TYPE NAV_COMMON_GetServerTypeFromManufacturer(
                                NAV_IN NAV_UBYTE *p_manufacturer)
{
    NAV_SERVER_TYPE server_type;

    NAV_LOG_DECLARE_FUNCTION("NAV_COMMON_GetServerTypeFromManufacturer");

    if ((0 == (NAV_STRCMP(p_manufacturer, NAV_MEDIASHARE_STR))))
    {
        server_type = NAV_SERVER_TYPE_MEDIASHARE;
    }
    else if ((0 == (NAV_STRCMP(p_manufacturer, NAV_MRDVR_STR))))
    {
        server_type = NAV_SERVER_TYPE_MRDVR;
    }
    else if ((0 == (NAV_STRCMP(p_manufacturer, NAV_GATEWAY_STR))))
    {
        server_type = NAV_SERVER_TYPE_MEDIAGATEWAY;
    }
    else if ((0 == (NAV_STRCMP(p_manufacturer, NAV_VIDEOSCAPE_STR))))
    {
        server_type = NAV_SERVER_TYPE_VIDEOSCAPE;
    }
    else
    {
        server_type = NAV_SERVER_TYPE_INVALID;
    }

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"server_type:%ld", server_type));
    return server_type;
}

#ifdef ENABLE_EXTD_DBG
void NAV_COMMON_PrintDeviceInfo(NAV_DEVICE  *p_device )
{
    NAV_LOG_DECLARE_FUNCTION("NAV_COMMON_PrintDeviceInfo");
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Device Number:%ld", p_device->device_number));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"CDS Service Handle:%ld", p_device->cds_service_handle));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"XMetaData Service Handle:%ld",p_device->metadata_service.service_handle));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"UPNP Client Handle:%ld", p_device->upnp_wrap_client_handle));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Device Type:%s", (p_device->device).device_type));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Friendly Name:%s", (p_device->device).friendly_name));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Model Number:%s", (p_device->device).model_number));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Manufacturer Name:%s", (p_device->device).manufacturer_name));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Control URL:%s", (p_device->device_specific_service).control_url));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"MetadataService URL:%s", (p_device->metadata_service).control_url));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"UDN: %s", (p_device->device).udn));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"port_no: %d", (p_device->device).port_no));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"dev_ip_address: %s", (p_device->device).dev_ip_address));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"DRM Device ID: %s", (p_device->device).drm_device_id));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"DRM Authentication status: %i", p_device->auth_status));
}

void NAV_COMMON_PrintString(NAV_UBYTE * p_func_name, NAV_UBYTE * p_disp_str)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_COMMON_PrintString");

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"%s(): [%s]", p_func_name, p_disp_str));
}

/*Reference: PRINTF Logging used for Iteration-1 QC testing*/
void NAV_COMMON_PrintAddDeviceNotification(NAV_DEVICE  *p_device)
{
    printf("\r\n----- Device Addition Notification -----\r\n");
    printf("\r\nDevice Number:%ld", p_device->device_number);
    printf("\r\nCDS Service Handle:%ld", p_device->cds_service_handle);
    printf("\r\nXMetaData Service Handle:%ld",p_device->metadata_service.service_handle);
    printf("\r\nUPNP Client Handle:%ld", p_device->upnp_wrap_client_handle);
    printf("\r\nDevice Type:%s", (p_device->device).device_type);
    printf("\r\nFriendly Name:%s", (p_device->device).friendly_name);
    printf("\r\nModel Number:%s", (p_device->device).model_number);
    printf("\r\nManufacturer Name:%s", (p_device->device).manufacturer_name);
    printf("\r\nControl URL:%s", (p_device->device_specific_service).control_url);
    printf("\r\nMetadataService URL:%s", (p_device->metadata_service).control_url);
    printf("\r\nUDN Data: %s", (p_device->device).udn);
    printf("\r\nPort_no: %d", (p_device->device).port_no);
    printf("\r\nDev IP Addr: %s", (p_device->device).dev_ip_address);
    printf("\r\nDRM Device ID: %s", (p_device->device).drm_device_id);
    printf("\r\n--------------------------------\r\n");
}

void NAV_COMMON_PrintRemoveDeviceNotification(NAV_DEVICE  *p_device)
{
    printf("\r\n----- Device Removal Notification -----\r\n");
    printf("\r\nDevice Number:%ld", p_device->device_number);
    printf("\r\nCDS Service Handle:%ld", p_device->cds_service_handle);
    printf("\r\nXMetaData Service Handle:%ld",p_device->metadata_service.service_handle);
    printf("\r\nUPNP Client Handle:%ld", p_device->upnp_wrap_client_handle);
    printf("\r\nDevice Type:%s", (p_device->device).device_type);
    printf("\r\nFriendly Name:%s", (p_device->device).friendly_name);
    printf("\r\nModel Number:%s", (p_device->device).model_number);
    printf("\r\nManufacturer Name:%s", (p_device->device).manufacturer_name);
    printf("\r\nControl URL:%s", (p_device->device_specific_service).control_url);
    printf("\r\nMetadataService URL:%s", (p_device->metadata_service).control_url);
    printf("\r\nUDN Data: %s", (p_device->device).udn);
    printf("\r\nPort_no: %d", (p_device->device).port_no);
    printf("\r\nDev IP Addr: %s", (p_device->device).dev_ip_address);
    printf("\r\nDRM Device ID: %s", (p_device->device).drm_device_id);
    printf("\r\n--------------------------------\r\n");
}

void NAV_COMMON_PrintMediaDeviceInfo(NAV_DEVICE  *p_device)
{
    printf("\r\n----- MEDIA DEVICE INFORMATION -----\r\n");
    printf("\r\nDevice Number:%ld", p_device->device_number);
    printf("\r\nCDS Service Handle:%ld", p_device->cds_service_handle);
    printf("\r\nXMetaData Service Handle:%ld",p_device->metadata_service.service_handle);
    printf("\r\nUPNP Client Handle:%ld", p_device->upnp_wrap_client_handle);
    printf("\r\nDevice Type:%s", (p_device->device).device_type);
    printf("\r\nFriendly Name:%s", (p_device->device).friendly_name);
    printf("\r\nModel Number:%s", (p_device->device).model_number);
    printf("\r\nManufacturer Name:%s", (p_device->device).manufacturer_name);
    printf("\r\nControl URL:%s", (p_device->device_specific_service).control_url);
    printf("\r\nMetadataService URL:%s", (p_device->metadata_service).control_url);
    printf("\r\nUDN Data: %s", (p_device->device).udn);
    printf("\r\n--------------------------------\r\n");
}
#endif

