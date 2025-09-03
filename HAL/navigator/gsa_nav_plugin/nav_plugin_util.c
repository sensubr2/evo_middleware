/*****************************************************************************
*  Copyright (c) 2011  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : GSA Navigator Plugin
*  Task/Module Name    : Plugin utility functions implementation
*  File Name           :
*  Author              : Megha Gupta
*  Originated          :
*
*  Description         :
*
*                      :
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

/* ANSI includes */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ucos.h"

/* General includes */
#include "systemstring.h"
#include "systemutil_dlist.h"
#include "system_common.h"
#include "systemutil_thread.h"
#include "systemitc_common.h"
#include "systemitc_api.h"
#include "systemutil_common.h"
#include "systemconfig.h"
#include "diag_log.h"

/* API includes */
#include "gsa.h"
#include "gsa_plugin.h"

/* Internal Includes */
#include "parambagtypes.h"
#include "parambagapi.h"

#include "navt_port.h"
#include "navitypes.h"
#include "naviapi.h"
#include "navigator_internal.h"
#include "navigator_port.h"

#include "naviapi.h"

#include "system_common.h"
#include "systemutil_xml.h"
#include "systemutil_ctx.h"
#include "navigator_xml.h"
#include "navigator_upnp_wrapper.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"
#include "navtools.h"
#include "content_util.h"
#include "nav_plugin_util.h"


#define FIRSTJAN1900 (15020) /* MJD for 1 Jan 1900 */
#define FIRSTMAR (31 + 28)
#define FOURYEARS ((365*4)+1)

static const NAV_USHORT rtc_mthday[] =
  { 31, 30, 31, 30, 31, 31, 30, 31, 30, 31, 31, 29 };
/*  Mar Apr May Jun Jul Aug Sep Oct Nov Dec Jan Feb */


/* Static function declaration */
static void NAV_Plugin_Util_MJD2YMD(NAV_USHORT mjd, NAV_USHORT *year, NAV_UBYTE *month, NAV_UBYTE *day, NAV_UBYTE *weekday, NAV_USHORT *yearday);
static void NAV_Plugin_Util_UTCTime2MjdMutc(const NAV_ULONG utc_time, NAV_USHORT *mjd, NAV_ULONG *mutc);


/****************************************************************************
*
*  Function Name : NAV_Plugin_Util_SetBit
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
void NAV_Plugin_Util_SetBit(NAV_UINT32* pData, NAV_UINT32 bit_set)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Util_SetBit");
    NAV_LOG_ENTRY();

    if(bit_set > 32)
    {
        NAV_LOG_CAUTION((
                    NAV_TRACE_INFO_CAUTION,
                    "Bit to be set is more than 32; This is not yet su[pported in logic"));
    }
    else
    {
        *pData = *pData | (1 << bit_set);
    }

    NAV_LOG_EXIT();
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_Util_SetGSAProperty
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
void NAV_Plugin_Util_SetGSAProperty(
                                void* pData,
                                NAVT_REQ_PROPERTY_DATA_TYPE  property_data_type,
                                NAVT_REQUESTED_DATA_TYPES*   pProperty_data)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Util_SetGSAProperty");
    NAV_LOG_ENTRY();

    switch(property_data_type)
    {
        case DATATYPE_SYSTEM_STRING:
            *((GSA_SYSTEM_STRING*)pData) = pProperty_data->sys_string;
            break;

        case DATATYPE_ULONG:
        case DATATYPE_DURATION_TO_ULONG:
            NAV_LOG_LOW_REPORT((
                        NAV_TRACE_INFO_LOW_REPORT,
                        "Value received from NAV for ULONG is :%u\n",
                        pProperty_data->ulong_value));

            *((uint32_t*)pData)  = pProperty_data->ulong_value;
            break;

        case DATATYPE_SYSTEM_LOCATOR_SERVICE:
        case DATATYPE_SYSTEM_LOCATOR_PROGRAMME:
            NAV_LOG_LOW_REPORT((
                        NAV_TRACE_INFO_LOW_REPORT,
                        "Value cannot be set directly ; needs extra processing"));
            break;

        case DATATYPE_BOOL:
            *((bool*)pData) = (bool)pProperty_data->bool_value;
            break;

        case DATATYPE_SYSTEM_TIMEDATE:
            *((uint32_t*)pData)  = pProperty_data->sys_datetime;

            NAV_LOG_LOW_REPORT((
                        NAV_TRACE_INFO_LOW_REPORT,
                        "Value received from NAV for systimedate is :%u\n",
                        (uint32_t)pProperty_data->sys_datetime));
            break;

        default:
            break;
    }

    NAV_LOG_EXIT();
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_Util_SetParamInGSAParamBag
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
NAV_PGN_INT_STATUS NAV_Plugin_Util_SetParamInGSAParamBag(
                                NAV_IN NAV_UINT32        gsa_result_source,
                                NAV_IN GSA_PARAMETER_BAG criteria_bag,
                                NAV_IN GSA_PARAM_TYPE    param_type,
                                NAV_IN void*             pParam_value)
{
    GSA_API_STATUS api_status;
    NAV_PGN_INT_STATUS int_status = NAV_PGN_STATUS_NOT_OK;
    GSA_PARAMETER_BAG_PARAMETER param;
    GSA_AGGREGATE_DATA* pAggr_data = NULL;

    param.type                       = param_type;
    param.validity                   = GSA_PARAMETER_VALID;
    param.sources                    = (GSA_SEARCH_SOURCE_MASK)gsa_result_source;


    if( (param_type > GSA_PARAM_TYPE_INTEGER_INVALID_LOW) &&
        (param_type < GSA_PARAM_TYPE_INTEGER_INVALID_HIGH))
    {
        param.data.int_value = *((int*)pParam_value);
    }
    else if((param_type > GSA_PARAM_TYPE_STRING_INVLAID_LOW) &&
        (param_type < GSA_PARAM_TYPE_STRING_INVLAID_HIGH))
    {
        param.data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        param.data.string_data.string.system_string = *((SYSTEMSTRING_Handle*)pParam_value);
    }
    else
    {
        pAggr_data = (GSA_AGGREGATE_DATA*)pParam_value;
        param.data.aggr_data.data_len = pAggr_data->data_len;
        param.data.aggr_data.pData    = pAggr_data->pData;
    }

    api_status = GSA_PARAMMGR_API_ParameterBagSetParameter( criteria_bag,
                                                            &param,
                                                              1 );

    int_status = (api_status == GSA_API_STATUS_OK)
        ? NAV_PGN_STATUS_OK
        : NAV_PGN_STATUS_NOT_OK;

    return int_status;
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_Util_GetParamValueFromGSAParamBag
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
NAV_PGN_INT_STATUS NAV_Plugin_Util_GetParamValueFromGSAParamBag(
                                NAV_IN  GSA_PARAMETER_BAG criteria_bag,
                                NAV_IN  GSA_PARAM_TYPE    param_type,
                                NAV_IN  NAV_UINT32        aggr_data_len,
                                NAV_OUT void*             pParam_value)
{
    GSA_API_STATUS gsa_status = GSA_API_STATUS_NOT_OK;
    GSA_PARAMETER_BAG_PARAMETER param_bag_param = {GSA_PARAM_TYPE_UNDEF};
    NAV_PGN_INT_STATUS int_status = NAV_PGN_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Util_GetParamValueFromGSAParamBag");
    NAV_LOG_ENTRY();

    if( (param_type > GSA_PARAM_TYPE_AGGREGATE_INVALID_LOW) &&
        (param_type < GSA_PARAM_TYPE_AGGREGATE_INVALID_HIGH))
    {
        param_bag_param.data.aggr_data.pData = pParam_value;
        param_bag_param.data.aggr_data.data_len = (uint32_t)aggr_data_len;
    }

    param_bag_param.type      = param_type;
    param_bag_param.validity  = GSA_PARAMETER_INVALID;
    param_bag_param.sources   = NAV_PLUGIN_SUPPORTED_SOURCE;

    gsa_status = GSA_PARAMMGR_API_ParameterBagGetParameter(criteria_bag, &param_bag_param, 1);

    if(gsa_status != GSA_API_STATUS_OK)
    {
        NAV_LOG_CRITICAL((
                    NAV_TRACE_INFO_CRITICAL,
                    "Not able to retrieve param from GSA param Bag"
                    "Param Type requested for:[%d]",
                    param_type));
    }
    else
    {
        if( (param_type > GSA_PARAM_TYPE_INTEGER_INVALID_LOW) &&
            (param_type < GSA_PARAM_TYPE_INTEGER_INVALID_HIGH))
        {
            *((uint32_t*)pParam_value) = param_bag_param.data.int_value;
        }
        else if((param_type > GSA_PARAM_TYPE_STRING_INVLAID_LOW) &&
            (param_type < GSA_PARAM_TYPE_STRING_INVLAID_HIGH))
        {
            if((param_bag_param.data.string_data.string_type == GSA_STRING_TYPE_PLAIN_STRING) &&
               ( param_bag_param.data.string_data.string.plain_string.string_len != 0)  &&
               (param_bag_param.data.string_data.string.plain_string.pString != NULL) &&
               (aggr_data_len > param_bag_param.data.string_data.string.plain_string.string_len))
            {
                memcpy(pParam_value,
                       (void *)(param_bag_param.data.string_data.string.plain_string.pString),
                       param_bag_param.data.string_data.string.plain_string.string_len);
            }
            else
            {
                gsa_status = GSA_API_STATUS_NOT_OK;
            }

            NAV_LOG_HIGH_REPORT((
                        NAV_TRACE_INFO_HIGH_REPORT,
                        "String param read is [%d]"
                        "Value read [%s]",
                        param_type,
                        pParam_value));
        }
    }

    NAV_LOG_EXIT();

    int_status = (gsa_status == GSA_API_STATUS_OK)
        ? NAV_PGN_STATUS_OK
        : NAV_PGN_STATUS_NOT_OK;

    return int_status;
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_Util_ReadSystemStringIntoBuffer
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
NAV_PGN_INT_STATUS NAV_Plugin_Util_ReadSystemStringIntoBuffer(
                                                SYSTEMSTRING_Handle handle,
                                                NAV_UINT32 max_len,
                                                NAV_UBYTE* output_buf)

{
    NAV_UINT32 actual_len = 0;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;
    NAV_PGN_INT_STATUS int_status = NAV_PGN_STATUS_NOT_OK;

    if(handle != NULL)
    {
        sys_status = SYSTEMSTRING_GetBytes(
                                        handle,
                                        SYSTEMSTRING_ENCODING_UNCHANGED,
                                        (uint32_t)max_len,
                                        (uint32_t*)&actual_len,
                                        output_buf);
        output_buf[actual_len] = '\0';

        int_status = (sys_status == SYSTEMSTRING_STATUS_OK)
                            ? NAV_PGN_STATUS_OK:
                              NAV_PGN_STATUS_NOT_OK;
    }

    return int_status;
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_Util_SetParamInNAVParambag
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
NAV_PGN_INT_STATUS NAV_Plugin_Util_SetParamInNAVParambag(
                                PARAMBAG_PARAMETER_BAG nav_param_bag,
                                NAV_UINT32 param_type,
                                NAV_UINT32 param_format_type,
                                void*    pValue)
{
    PARAMBAG_BAG_PARAMETER nav_parambag_param;
    PARAMBAG_API_STATUS param_api_status = PARAMBAG_STATUS_NOT_OK;
    NAV_PGN_INT_STATUS int_status = NAV_PGN_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Util_SetParamInNAVParambag");
    NAV_LOG_ENTRY();

    switch(param_format_type)
    {
        case PARAMBAG_PARAM_DATATYPE_INT:
            nav_parambag_param.data.int_value = *(int*)pValue;
            break;

        case PARAMBAG_PARAM_DATATYPE_AGGREGATE:
            nav_parambag_param.data.aggr_data.data = ((PARAMBAG_AGGREGATE_DATA*)pValue)->data;
            nav_parambag_param.data.aggr_data.data_len = ((PARAMBAG_AGGREGATE_DATA*)pValue)->data_len;
            break;

        default:
            NAV_LOG_FATAL((
                        NAV_TRACE_INFO_FATAL,
                        "NOT HANDLED"
                        "Param Format Type [%d] for param:[%d]",
                        param_format_type,
                        param_type));
    }

    nav_parambag_param.type =  (PARAMBAG_PARAM_TYPE)param_type;
    nav_parambag_param.data_type = (PARAMBAG_PARAM_DATATYPE)param_format_type;
    nav_parambag_param.validity = PARAMBAG_PARAMETER_VALID;

    param_api_status = PARAMBAG_API_SetParameter(nav_param_bag, &nav_parambag_param, 1);

    int_status = (param_api_status  == PARAMBAG_STATUS_OK)
                 ? NAV_PGN_STATUS_OK
                 : NAV_PGN_STATUS_NOT_OK;

    NAV_LOG_EXIT();

    return int_status;
}




/****************************************************************************
*
*  Function Name : NAV_Plugin_Util_Count_Bits
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static uint32_t NAV_Plugin_Util_Count_Bits(NAV_UINT32 num)
{
    NAV_UINT32 count = 0;

    while(num != 0)
    {
        count++;
        num &= num - 1; // clear the least significant bit set
    }

    return count;
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_GetNumberAndBitsSet
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
NAV_UINT32 NAV_Plugin_Util_GetNumberAndBitsSet(NAV_UINT32 num, NAV_UBYTE* bit_list)
{
    NAV_UINT32 count = 0;
    NAV_UINT32 prev_num = 0;
    NAV_UINT32 xor_res = 0;

    while(num != 0)
    {

      prev_num = num - 1;
      num &= prev_num; // clear the least significant bit set

      xor_res = num ^ prev_num;
      bit_list[count] = NAV_Plugin_Util_Count_Bits(xor_res);
      count++;
    }
    return count;
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_Util_AsciiToByte
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
NAV_UBYTE NAV_Plugin_Util_AsciiToByte(NAV_UBYTE *ascii_string, NAV_USHORT *data, NAV_UBYTE num_chars)
{
    NAV_UBYTE len_converted = 0;
    NAV_UBYTE* ch = &ascii_string[0];

    /* initialise data */
    *data = 0;

    while(len_converted != num_chars)
    {
        /* if is a digit */
        if ((*ch >= '0') && (*ch <= '9') )
        {
            /* add to the top nibble */
           *data = (*data * 10) + (*ch - ASCII_ZERO);
           ch++;
        }
        len_converted++;
    }
    return (len_converted);
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_Util_YMDToMjd
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
void NAV_Plugin_Util_YMDToMjd (NAV_USHORT *local_mjd, NAV_USHORT year, NAV_UBYTE month, NAV_UBYTE day )
{
    NAV_UBYTE L;

    if( month == 0 || month == 1 )
    {
        L = 1;
    }
    else
    {
        L = 0;
    }

    *local_mjd =  14956 + day;
    *local_mjd +=(NAV_USHORT) ( ((year - L) * 36525 ) / 100 );
    *local_mjd +=(NAV_USHORT) ( ((month + 2 + (L * 12)) * 306001 ) / 10000 ) ;

}

/****************************************************************************
*
*  Function Name : NAV_Plugin_Util_ConvertFromStringToUTCDate
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
NAV_USHORT NAV_Plugin_Util_ConvertFromStringToUTCDate(NAV_UBYTE* date_str)
{
    NAV_USHORT utcdate = 0;
    NAV_USHORT mm, dd, yy;
    NAV_UBYTE* tmp_ptr = NULL;
    NAV_UBYTE month[3] = {0}, year[5] = {0}, date[3] = {0};

    if(strlen((char*)date_str) >= 8 )
    {
        strncpy((char*)year, (char*)&date_str[0], 4);

        tmp_ptr = &date_str[5];
        while(*tmp_ptr != '-')
        {
            strncat((char*)month, (char*)tmp_ptr, 1);
            tmp_ptr++;
        }

        /*make sure month value is in range*/
        tmp_ptr++;
        while(*tmp_ptr != '\0')
        {
            strncat((char*)date, (char*)tmp_ptr, 1);
            tmp_ptr++;
        }

        NAV_Plugin_Util_AsciiToByte(&year[0], &yy, 4);
        NAV_Plugin_Util_AsciiToByte(&month[0], &mm, 2);
        NAV_Plugin_Util_AsciiToByte(&date[0], &dd, 2);

        NAV_Plugin_Util_YMDToMjd(&utcdate, yy-1900, mm-1, dd);
    }
    return utcdate;
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_Util_ReadSystemLocatorFromGSALocator
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
NAV_PGN_INT_STATUS NAV_Plugin_Util_ReadSystemLocatorFromGSALocator(
                                                           NAV_IN  GSA_LOCATOR* pLocator,
                                                           NAV_IN  NAV_UINT32 max_size,
                                                           NAV_OUT NAV_UBYTE* pBuf)
{
    SYSTEM_STATUS sys_status;
    NAV_PGN_INT_STATUS int_status = NAV_PGN_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Util_ReadSystemLocatorFromGSALocator");
    NAV_LOG_ENTRY();

    if (pLocator != NULL)
    {
        if (pLocator->type == GSA_LOCATOR_TYPE_SYSTEM_LOCATOR)
        {
           sys_status = SYSTEMLOCATOR_GetStringProperty(
                                pLocator->locator.locator_handle,
                                SYSTEMLOCATOR_PROPID_S_URI,
                                max_size,
                                pBuf);

            if (SYSTEM_STATUS_IS_OK(sys_status))
            {
                int_status = NAV_PGN_STATUS_OK;
            }
            else
            {
                NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                            "Failed to Read string property of locator: sys_status = [0x%08x]",
                            sys_status));
            }

        }
        else
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                        "Locator passed is not a system locator"));
        }
    }

    NAV_LOG_EXIT();

    return int_status;
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_Util_GenerateSystemLocatorforItem
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
NAV_PGN_INT_STATUS NAV_Plugin_Util_GenerateSystemLocatorforItem(
                                                    NAV_IN  NAV_UBYTE* str,
                                                    NAV_OUT GSA_SYSTEM_LOCATOR* sys_loc)
{
    SYSTEM_STATUS sys_status;
    NAV_PGN_INT_STATUS int_status = NAV_PGN_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Util_GenerateSystemLocatorforItem");
    NAV_LOG_ENTRY();


    if ((str != NULL) && (sys_loc != NULL))
    {
        sys_status = SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_URI,
                                               SYSTEMLOCATOR_TYPE_URI_RESOURCE,
                                               sys_loc);
        if (SYSTEM_STATUS_IS_OK(sys_status))
        {
            sys_status = SYSTEMLOCATOR_SetStringProperty(*sys_loc,
                                                SYSTEMLOCATOR_PROPID_S_URI,
                                                (uint8_t *)str);
            if (SYSTEM_STATUS_IS_OK(sys_status))
            {

                int_status = NAV_PGN_STATUS_OK;
            }
            else
            {
                NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                            "Failed to set string property of locator[0x%08x]",
                            sys_status));
                (void)SYSTEMLOCATOR_Delete(*sys_loc);
                *sys_loc = SYSTEMLOCATOR_ILLEGAL_HANDLE;
            }

        }
        else
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                        "Failed to create empty locator[0x%08x]",
                        sys_status));
        }
    }

    NAV_LOG_EXIT();

    return int_status;
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_Util_FillTime
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
void NAV_Plugin_Util_FillTime(GSA_RESULT_EXT_FIELD_PARAMETER_BAG  pext_Bag, NAV_UBYTE* pnav_time )
{
    GSA_PARAMETER_BAG_PARAMETER param;
    SYSTEM_STATUS sys_status;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Util_FillTime");
    NAV_LOG_ENTRY();

    if(strlen((char*)pnav_time) != 0)
    {
        /*Set Parent ID*/
        param.type                       = GSA_RESULT_PARAM_TYPE_DLNA_TIME;
        param.validity                   = GSA_PARAMETER_VALID;
        param.sources                    = GSA_SEARCH_SOURCE_DLNA;
        param.data.string_data.string_type  = GSA_STRING_TYPE_SYSTEM_STRING;

        sys_status = SYSTEMSTRING_Create((uint8_t *)pnav_time,
                                        strlen((char*)pnav_time),
                                        SYSTEMSTRING_ENCODING_UTF8,
                                        SYSTEMLANG_TO_NUMBER('e', 'n', 'g'),
                                        (int)TRUE,
                                        &param.data.string_data.string.system_string);

        if(sys_status != SYSTEMSTRING_STATUS_OK)
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                        "SYSTEMSTRING_Create for NAV object DLNA TIME : FAILURE"));
        }
        else
        {
            (void)GSA_PARAMMGR_API_ParameterBagSetParameter( pext_Bag,
                                                            &param,
                                                              1 );

            SYSTEMSTRING_Destroy(param.data.string_data.string.system_string);
        }
    }
    else
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                    "NAV object doesnot hold any TIME"));
    }
    NAV_LOG_EXIT();
}



/****************************************************************************
*
*  Function Name : NAV_Plugin_Util_CreateContentIdentifier
*
******************************************************************************/
/*!
*  \brief           This function will create Content identifier string for
*                   Group content using CMDC content id.
*
*  \param[in]       content_handle - Handle of CMDC Content object.
*  \param[out]      search_elem - Reference of search result element.
*
*  \return          None
******************************************************************************/
NAV_PGN_INT_STATUS NAV_Plugin_Util_CreateContentIdentifier(
                                    NAV_IN NAV_PLUGIN_INT_CONTENT_SOURCE content_source,
                                    NAV_IN NAV_PLUGIN_INT_CONTENT_TYPE content_type,
                                    NAV_IN CU_MRDVR_CONTENT_REF *pContent_ref,
                                    NAV_IN NAV_UINT32 max_str_len,
                                    NAV_OUT NAV_UBYTE *pcontent_str)
{
    CU_CONTENT_SOURCE cu_content_src = CU_CONTENT_SOURCE_INVALID;
    CU_CONTENT_TYPE   cu_content_type = CU_CONTENT_TYPE_INVALID;
    NAV_PGN_INT_STATUS int_status = NAV_PGN_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Util_CreateContentIdentifier");
    NAV_LOG_ENTRY();

    switch(content_source)
    {
        case NAV_PLUGIN_INT_CONTENT_SOURCE_MRDVR:
            cu_content_src = CU_CONTENT_SOURCE_MRDVR;
            break;

        case NAV_PLUGIN_INT_CONTENT_SOURCE_DLNA:
        default:
            break;

    }

    switch(content_type)
    {
        case NAV_PLUGIN_INT_CONTENT_TYPE_NORMAL_MRDVR:
            cu_content_type = CU_CONTENT_TYPE_PVR;
            break;

        case NAV_PLUGIN_INT_CONTENT_TYPE_NORMAL_DLNA:
            cu_content_type = CU_CONTENT_TYPE_DLNA;
            break;

        case NAV_PLUGIN_INT_CONTENT_TYPE_GROUP:
            cu_content_type = CU_CONTENT_TYPE_GROUP;
            break;

        default:
            break;

    }

    if((cu_content_type != CU_CONTENT_TYPE_INVALID)
        && (cu_content_src != CU_CONTENT_SOURCE_INVALID))
    {

        if(OK != CU_CreateContentIdentifier(cu_content_src,
                                             cu_content_type,
                                             pContent_ref,
                                             (unsigned char*)pcontent_str,
                                             max_str_len))
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                        "CU_CreateContentIdentifier failed for: TYPE[%d] AND SOURCE[%d]",
                        content_type,
                        content_source));
        }
        else
        {
            int_status = NAV_PGN_STATUS_OK;
        }
    }
    else
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                    "NOT YET SUPPORTED: TYPE[%d] AND SOURCE[%d]",
                    content_type,
                    content_source));
    }

    NAV_LOG_EXIT();

    return int_status;
}




/****************************************************************************
*
*  Function Name : NAV_Plugin_Util_GetContentIdentifier
*
******************************************************************************/
/*!
*  \brief           This function will create Content identifier string for
*                   Group content using CMDC content id.
*
*  \param[in]       content_handle - Handle of CMDC Content object.
*  \param[out]      search_elem - Reference of search result element.
*
*  \return          None
******************************************************************************/
NAV_PGN_INT_STATUS NAV_Plugin_Util_GetContentIdentifier(
                                    NAV_IN  NAV_UBYTE* pContent_id_str,
                                    NAV_IN CU_GET_CONTENT_REF_TYPE type_of_data,
                                    NAV_IN  NAV_UINT32 max_str_len,
                                    NAV_OUT void *pContent_orig_ptr)
{
    NAV_PGN_INT_STATUS int_status = NAV_PGN_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Util_GetContentIdentifier");
    NAV_LOG_ENTRY();

    if(OK != CU_GetContentReference(
                        pContent_id_str,
                        type_of_data,
                        pContent_orig_ptr,
                        max_str_len))
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                        "CU_GetContentReference failed for: str[%s]",
                        pContent_id_str));
    }
    else
    {
        int_status = NAV_PGN_STATUS_OK;
    }

    NAV_LOG_EXIT();

    return int_status;
}


NAV_PGN_INT_STATUS NAV_Plugin_Util_GetUDNFromContentIDStr(NAV_UBYTE * p_content_id, NAV_UBYTE * p_dst_udn)
{/*CQ01477913*/
    NAV_PGN_INT_STATUS pgn_status = NAV_PGN_STATUS_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Util_GetUDNFromContentIDStr");

    pgn_status = NAV_Plugin_Util_GetContentIdentifier(p_content_id,
                                                      CU_GET_REF_TYPE_UDN,
                                                      NAV_MAX_UDN_LEN,
                                                      (void *)p_dst_udn);
    if(NAV_PGN_STATUS_OK != pgn_status)
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                        "Failed to fetch UDN String from Content ID [%s] - error:%d",
                        p_content_id, pgn_status));
    }
    else
    {
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                            "UDN String [%s] is retrieved from ContentID String [%s]",
                            p_dst_udn, p_content_id));
    }
    return pgn_status;
}

NAV_BOOL NAV_Plugin_Util_CompareUDNString(NAV_UBYTE * p_udn1, NAV_UBYTE * p_udn2)
{/*CQ01477913*/
    NAV_BOOL ret_val = NAV_FALSE;

    if(0 == strcmp((char *)p_udn1, (char *)p_udn2))
    {
        ret_val = NAV_TRUE;
    }
    return ret_val;
}



/****************************************************************************
*
*  Function Name : NAV_Plugin_Util_ConvertUTCtoISO8601
*
******************************************************************************/
/*!
*  \brief           This function will convert UTC time to ISO 8601 format.
*
*  \param[in]       ival - UTC time as ULONG.
*  \param[out]      isotime- Byte Array to capture ISO8601 format Max size to
*                               NAV_MAX_ISO8601_STR_LEN
*
*  \return          None
******************************************************************************/
void NAV_Plugin_Util_ConvertUTCtoISO8601(NAV_IN NAV_ULONG utc_time, 
                                                            NAV_OUT NAV_UBYTE *isotime)
{
    NAV_ULONG mutc;
    NAV_USHORT mjd;
    NAV_USHORT year,seconds;
    NAV_UBYTE month,day,hour,minute;
    NAV_UBYTE weekday;
    NAV_USHORT yearday;

    if(isotime != NULL)
    {
        NAV_Plugin_Util_UTCTime2MjdMutc(utc_time,&mjd,&mutc);
    
        /*ISO 8601 time format "YYYY-MM-DDThh:mm:ssZ". 'Z' denotes time mentioned in UTC*/
        NAV_Plugin_Util_MJD2YMD(mjd,&year,&month,&day,&weekday,&yearday);
        month++;
        year+=1900;
        hour = mutc/SECONDS_PER_HOUR;
        seconds = mutc % SECONDS_PER_HOUR;
        minute = seconds/SECONDS_PER_MINUTE;
        seconds =  seconds%SECONDS_PER_MINUTE;
        snprintf((char *)isotime,NAV_MAX_ISO8601_STR_LEN,"%u-%02u-%02uT%02u:%02u:%02uZ",year,month,day,hour,minute,seconds);
    }
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_Util_AnsiTime2NdsTime
*
******************************************************************************/
/*!
*  \brief           This function will convert an ANSI time
 *                : (seconds since 1/1/1970) to an NDS time (mjd and utc)
*
*  \param[in]       time_stamp - ANSI Time.
*  \param[out]      nds_time - NDS TIME for mjd and utc.
*
*  \return          None
******************************************************************************/
static void NAV_Plugin_Util_UTCTime2MjdMutc(const NAV_ULONG utc_time, NAV_USHORT *mjd, NAV_ULONG *mutc)
{
    *mjd = (NAV_USHORT)(utc_time / SECONDS_PER_DAY) + MJD_01JAN1970;
    *mutc = utc_time % SECONDS_PER_DAY;
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_Util_MJD2YMD
*
******************************************************************************/
/*!
*  \brief           This function will Convert Convert MJD to YMD WD YD
*                   (Modified Julien Date to Month, Day, Year, Week Day, Year Day)
*
*  \param[in]       content_handle - Handle of CMDC Content object.
*  \param[out]      search_elem - Reference of search result element.
*
*  \return          None
******************************************************************************/
static void NAV_Plugin_Util_MJD2YMD(NAV_USHORT mjd, NAV_USHORT *year, NAV_UBYTE *month, NAV_UBYTE *day, NAV_UBYTE *weekday, NAV_USHORT *yearday)
{
    NAV_USHORT temp, temp2;
    NAV_USHORT tmpmjd=mjd;

    tmpmjd -= FIRSTJAN1900;

    tmpmjd -= FIRSTMAR;        /* adjust to make things easier */

    temp = (NAV_USHORT)(tmpmjd / FOURYEARS);
    tmpmjd -= (NAV_USHORT)(temp * FOURYEARS);

    if ((*year = tmpmjd/365) > 3)
    {
      *year = 3;
    }

    tmpmjd = (NAV_USHORT)(tmpmjd - (*year * 365));

    *year += (NAV_USHORT)(temp * 4);

    for (temp = 0; temp < 12; temp++)
    {
        if (tmpmjd < rtc_mthday[temp])
        {
            break;
        }
        else
        {
            tmpmjd -= rtc_mthday[temp];
        }
    }

    *day = (NAV_UBYTE)(tmpmjd + 1);
    if ((temp += 3) > 12)
    {
        temp -= 12;
        (*year)++;
    }

    /* months from 0  for compatibility with struct tm */
    *month = ((NAV_UBYTE)temp - 1);

    *weekday  = ((mjd + 2) %7) + 1; /* calculate wday */
                                      /* this is calculated using the DVB */
                                      /* spec Annex C formulae */
                                      /* NB: the DVB spec states wday */
                                      /* to be between 1 and 7, and ANSI spec */
                                      /* between 0 and 6 */
    if( *weekday == 7 )
    {
        *weekday = 0; /* ANSI states Sunday as 0, not seven as in DVB spec */
    }

    /* equation for calculating mjd from year Y, month M, date D is: */
    /* if M = 1 or M = 2 then L = 1; else L = 0 */
    /* MJD=14956 + D + int[(Y-L) * 365.25] + int[(M + 1 + (L*12)) * 30.6001] */

    /* to calc the day of year, calc the MJD for the 1st Jan XXXX */
    /* and subtract this from the current MJD for year XXXX */
    temp = (NAV_USHORT)( ((*year - 1) * 36525) / 100 );
    temp2 = (NAV_USHORT)( ((1 + 1 + (1 * 12)) * 306001) / 10000 );
    temp = temp + 14956 + 1 + temp2;

    *yearday = (NAV_USHORT)(mjd - temp);
}
