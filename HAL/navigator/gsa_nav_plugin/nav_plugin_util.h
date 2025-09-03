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
*  Project Name              : GSA Navigator Plugin
*  Task/Module Name          : Utility prototypes
*  File Name                 :
*  Author                    : Megha Gupta
*  Originated                :
*
*  Description               :
*
*                      :
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#ifndef _NAV_PLUGIN_UTIL_H_
#define _NAV_PLUGIN_UTIL_H_

#ifndef NAV_PLUGIN_SEARCH_SOURCE
#define NAV_PLUGIN_SEARCH_SOURCE    (GSA_SEARCH_SOURCE_DVR | GSA_SEARCH_SOURCE_DLNA)
#endif

#define NAV_PLUGIN_GROUP_SOURCE     (GSA_SEARCH_SOURCE_GROUP)

#define NAV_PLUGIN_SUPPORTED_SOURCE (NAV_PLUGIN_SEARCH_SOURCE | NAV_PLUGIN_GROUP_SOURCE)
#define ASCII_ZERO                    ('0')
#define NAV_MAX_ISO8601_STR_LEN       (25)
#define SECONDS_PER_DAY               (60 * 60 * 24)
#define SECONDS_PER_HOUR              (60 * 60)
#define SECONDS_PER_MINUTE            (60)
#define MJD_01JAN1970                 (40587)  /* Modified Julian Date representation */

/*ULive01505195*/
#define NAV_PLUGIN_CONTENT_INSTANCE_TYPE_MASK_GROUP     (GSA_CONTENT_INSTANCE_TYPE_MASK_GROUP)
#define NAV_PLUGIN_CONTENT_INSTANCE_TYPE_MASK_NON_GROUP (GSA_CONTENT_INSTANCE_TYPE_MASK_NON_GROUP)
#define NAV_PLUGIN_CONTENT_INSTANCE_TYPE_MASK_GROUP_AND_NONGROUP ((GSA_CONTENT_INSTANCE_TYPE_MASK_GROUP) | (GSA_CONTENT_INSTANCE_TYPE_MASK_NON_GROUP))

typedef enum NAV_PGN_INT_STATUS_
{
    NAV_PGN_STATUS_OK = 0,
    NAV_PGN_STATUS_NOT_OK = 1,
    NAV_PGN_STATUS_INVALID_PARAM,
    NAV_PGN_STATUS_INVALID_CRITERIA,
    NAV_PGN_STATUS_NOT_SET,/*CQ01477913*/
    NAV_PGN_STATUS_MAX_LIMIT_REACHED
} NAV_PGN_INT_STATUS;


typedef struct NAV_PGN_UTIL_STATE_HANDLER_
{
    NAV_DEVICE_NOTIFY_TYPE state;
    void(*HandlerFunc)(void* pHandler_payload);
}NAV_PGN_UTIL_STATE_HANDLER;


typedef enum NAV_PLUGIN_INT_CONTENT_SOURCE_
{
    NAV_PLUGIN_INT_CONTENT_SOURCE_NONE,
    NAV_PLUGIN_INT_CONTENT_SOURCE_DLNA,
    NAV_PLUGIN_INT_CONTENT_SOURCE_MRDVR,
    NAV_PLUGIN_INT_CONTENT_SOURCE_MAX

}NAV_PLUGIN_INT_CONTENT_SOURCE;


typedef enum NAV_PLUGIN_INT_CONTENT_TYPE_
{
    NAV_PLUGIN_INT_CONTENT_TYPE_NONE,
    NAV_PLUGIN_INT_CONTENT_TYPE_NORMAL_MRDVR,
    NAV_PLUGIN_INT_CONTENT_TYPE_NORMAL_DLNA,
    NAV_PLUGIN_INT_CONTENT_TYPE_GROUP,
    NAV_PLUGIN_INT_CONTENT_TYPE_MAX

}NAV_PLUGIN_INT_CONTENT_TYPE;


NAV_PGN_INT_STATUS NAV_Plugin_Util_ReadSystemStringIntoBuffer(
                                                SYSTEMSTRING_Handle handle,
                                                NAV_UINT32 max_len,
                                                NAV_UBYTE* output_buf);

NAV_PGN_INT_STATUS NAV_Plugin_Util_SetParamInNAVParambag(
                                PARAMBAG_PARAMETER_BAG nav_param_bag,
                                NAV_UINT32 param_type,
                                NAV_UINT32 param_format_type,
                                void*    pValue);

NAV_UINT32 NAV_Plugin_Util_GetNumberAndBitsSet(NAV_UINT32 num, NAV_UBYTE* bit_list);

UBYTE NAV_Plugin_Util_AsciiToByte(UBYTE *ascii_string, USHORT *data, UBYTE num_chars);

void NAV_Plugin_Util_YMDToMjd ( USHORT *local_mjd, USHORT year, UBYTE month, UBYTE day );

USHORT NAV_Plugin_Util_ConvertFromStringToUTCDate(UBYTE* date_str);

NAV_PGN_INT_STATUS NAV_Plugin_Util_GenerateSystemLocatorforItem(
                                                    NAV_IN  NAV_UBYTE* str,
                                                    NAV_OUT GSA_SYSTEM_LOCATOR* sys_loc);


void NAV_Plugin_Util_FillTime(GSA_RESULT_EXT_FIELD_PARAMETER_BAG  pext_Bag, NAV_UBYTE* pnav_time );

NAV_PGN_INT_STATUS NAV_Plugin_Util_GetParamValueFromGSAParamBag(
                                NAV_IN GSA_PARAMETER_BAG criteria_bag,
                                NAV_IN GSA_PARAM_TYPE    param_type,
                                NAV_IN uint32_t          aggr_data_len,
                                NAV_OUT void*            pParam_value);

NAV_PGN_INT_STATUS NAV_Plugin_Util_SetParamInGSAParamBag(
                                NAV_IN NAV_UINT32        gsa_result_source,
                                NAV_IN GSA_PARAMETER_BAG criteria_bag,
                                NAV_IN GSA_PARAM_TYPE    param_type,
                                NAV_IN void*             pParam_value);

void NAV_Plugin_Util_SetGSAProperty(
                                void* pData,
                                NAVT_REQ_PROPERTY_DATA_TYPE  property_data_type,
                                NAVT_REQUESTED_DATA_TYPES*   pProperty_data);

void NAV_Plugin_Util_SetBit(NAV_UINT32* pData, NAV_UINT32 bit_set);

NAV_PGN_INT_STATUS NAV_Plugin_Util_ReadSystemLocatorFromGSALocator(
                                                           NAV_IN  GSA_LOCATOR* pLocator,
                                                           NAV_IN  NAV_UINT32 max_size,
                                                           NAV_OUT NAV_UBYTE* pBuf);

NAV_PGN_INT_STATUS NAV_Plugin_Util_CreateContentIdentifier(
                                    NAV_IN NAV_PLUGIN_INT_CONTENT_SOURCE content_source,
                                    NAV_IN NAV_PLUGIN_INT_CONTENT_TYPE content_type,
                                    NAV_IN CU_MRDVR_CONTENT_REF *content_ref,
                                    NAV_IN NAV_UINT32 max_str_len,
                                    NAV_OUT NAV_UBYTE *pcontent_str);

NAV_PGN_INT_STATUS NAV_Plugin_Util_GetContentIdentifier(
                                    NAV_IN  NAV_UBYTE* pContent_id_str,
                                    NAV_IN  CU_GET_CONTENT_REF_TYPE type_of_data,
                                    NAV_IN  NAV_UINT32 max_str_len,
                                    NAV_OUT void *pContent_orig_str);


/*CQ01477913*/
NAV_PGN_INT_STATUS NAV_Plugin_Util_GetUDNFromContentIDStr(
                                            NAV_IN NAV_UBYTE * p_content_id,
                                            NAV_IN_OUT NAV_UBYTE * p_dst_udn);

NAV_BOOL NAV_Plugin_Util_CompareUDNString(
                                        NAV_IN NAV_UBYTE * p_udn1,
                                        NAV_IN NAV_UBYTE * p_udn2);

void NAV_Plugin_Util_ConvertUTCtoISO8601(
                                         NAV_IN NAV_ULONG utc_time,
                                         NAV_OUT NAV_UBYTE *isotime);

#endif

