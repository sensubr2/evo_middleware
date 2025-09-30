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
*  Project Name        : Global Search Engine
*  Task/Module Name    : GSA Utility functions
*  File Name           :
*  Author              :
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
#ifndef _GSA_UTIL_H_
#define _GSA_UTIL_H_

#include "gsa_int.h"
#include "gsa.h"
#include "gsa_plugin.h"
#include "systemutil_handle.h"

#define __OUT__
#define __IN__
#define __INOUT__

#define PRIVATE static
#define PUBLIC

#define GSA_DBG_ENTER(x)     DIAG_DECLARE_FUNCTION(x); do { DIAG_LOG_FN_ENTRY(g_gsaDiagSegId); } while(0)
#define GSA_DBG_EXIT(value) do { DIAG_LOG_FN_EXIT(g_gsaDiagSegId, value); } while(0)
#define GSA_DBG_PARAMS(msg) do { DIAG_LOG_PARAMS(g_gsaDiagSegId, msg); } while(0)
#define GSA_DBG_RETURN(msg) do { DIAG_LOG_RETURN(g_gsaDiagSegId, msg); } while(0)
#define GSA_DBG_INFO(msg)   do { DIAG_LOG_INFO(g_gsaDiagSegId, msg); } while(0)
#define GSA_DBG_EVENT(msg)  do { DIAG_LOG_EVENT(g_gsaDiagSegId, msg); } while(0)
#define GSA_DBG_WARN(msg)   do { DIAG_LOG_WARN(g_gsaDiagSegId, msg); } while(0)
#define GSA_DBG_ERROR(msg)  do { DIAG_LOG_ERROR(g_gsaDiagSegId, msg); } while(0)
#define GSA_DBG_FATAL(msg)  do { DIAG_LOG_FATAL(g_gsaDiagSegId, msg); } while(0)


/*Structure to set the set alarm*/
typedef struct _gsa_sys_alarm_timeout_config
{
    SYSTEMALARM_Callback alarm_callback;
    uint32_t pUsr_cnxt;
    uint32_t timeout;
}GSA_SYS_ALRAM_TIMEOUT_CONFIG;

typedef struct
{
    GSA_BOOLEAN alarm_is_running;
    GSA_ALARM_HANDLE alaram_handle;
    uint32_t alarm_user_cntx;
    uint32_t alarm_client_time_out_user_cntx;
}GSA_ALARM_INFO;

typedef enum _gsa_util_string_type
{
    GSA_UTIL_STRING_TYPE_API_CRI_STR,
    GSA_UTIL_STRING_TYPE_API_RESULT_STR
}GSA_UTIL_STRING_TYPE;

uint32_t GSA_INT_Get_Severity(GSA_BASIC_STATUS status);
void GSA_INT_PluginStringFree(void *pluginString);
void GSA_INT_APIStringFree(void *apiString);

int GSA_INT_ResultStringCompare( GSA_RESULT_STRING *str1,
                                 GSA_RESULT_STRING *str2,
                                 GSA_SEARCH_LANGUAGE search_lang);

void* GSA_INT_GetResultElement(GSA_RESULT_TYPE result_type);

void* GSA_INT_GetMemory(GSA_MEM_TYPE mem_type, uint32_t Num);

void GSA_INT_DestroyResultElement( void *result_elem ,
                                   GSA_RESULT_TYPE result_type );
GSA_BASIC_STATUS GSA_INT_StringCopy( void *dest_str,
                                     GSA_UTIL_STRING_TYPE dest_str_type,
                                     void *src_str,
                                     GSA_UTIL_STRING_TYPE src_str_type );

GSA_BASIC_STATUS GSA_INT_StringFree(void *pString, GSA_UTIL_STRING_TYPE str_type);

int GSA_INT_APICriStringCompare( const GSA_STRING_DATA *str1,
                                 const GSA_STRING_DATA *str2 );

void GSA_INT_Set_Alarm(const GSA_SYS_ALRAM_TIMEOUT_CONFIG * l_alarm_data,GSA_ALARM_HANDLE *alarm_handle );

void GSA_INT_Cancel_Alarm(GSA_ALARM_HANDLE alarm_handle);

GSA_BASIC_STATUS  GSA_INT_SorT_Merge_Arr_GSASystem_String(
                                           uint32_t num_gsa_result_elem,
                                           uint32_t num_of_gsa_string,
                                           const GSA_SYSTEM_STRING *arr_of_gsa_string,
                                           GSA_SEARCH_LANGUAGE search_language,
                                           GSA_SYSTEM_STRING *output_string);

int32_t GSA_INT_ComapreNodes (
                SYSTEMUTIL_DLIST_ListNode_t node1,
                SYSTEMUTIL_DLIST_ListNode_t node2);

GSA_BASIC_STATUS GSA_INT_DestroyDListResultsAndDList(SYSTEMUTIL_DLIST_List_t result_list,
                                                    GSA_RESULT_TYPE result_type);

GSA_BASIC_STATUS GSA_INT_FreeingDlistMemory(SYSTEMUTIL_DLIST_List_t d_list_handle);

GSA_BASIC_STATUS GSA_INT_GetNumberOfNodesFromDList(SYSTEMUTIL_DLIST_List_t d_list_handle,
                                                   uint32_t *nb_nodes_plugin_list);

GSA_BASIC_STATUS GSA_INT_ReadConfigValues(GSA_CONFIG_FILE_VALUES *config_file_values);

/****************************************************************************
*
*  Function Name : GSA_INT_VerifyString
*
******************************************************************************/
/*!
*  \brief          This utility function will verify whether provided string
*                  is valid or not.
*
*  \param[in]      str_data         Reference to string information.
*  \return         GSA_BASIC_STATUS
*
******************************************************************************/
GSA_BASIC_STATUS GSA_INT_VerifyString(const GSA_STRING_DATA *str_data);

/*******************************************************************************
*
*  Function Name : GSA_INT_MapResultTypeToPbSource
*
*******************************************************************************/
/*!
*  \brief     : This function will map search result type to parambag source.
*
*  \param[in]  : result_type - Search result type.
*  \param[out] : p_pb_source - Reference to parambag source.
*
*  \return    : GSA_BASIC_STATUS
*
*******************************************************************************/
GSA_BASIC_STATUS GSA_INT_MapResultTypeToPbSource(GSA_RESULT_ELEMENT_TYPE result_type,
                                                 GSA_SEARCH_SOURCE *p_pb_source);


/*******************************************************************************
*
*  Function Name : GSA_CreateSysUtilHandle
*
*******************************************************************************/
/*!
*  \brief     : This function will create a system util handle which will refer
                to the object passed.
*
*  \param[in]  : object - Address of the object referenced by the handle.
*  \param[out] : handle - New handle created which will refer to the object.
*
*  \return    : GSA_BASIC_STATUS
*
*******************************************************************************/

GSA_BASIC_STATUS GSA_CreateSysUtilHandle(void *object , SYSTEMUTIL_HDL_Handle_t *handle);

/*******************************************************************************
*
*  Function Name : GSA_GetGsaClientId
*
*******************************************************************************/
/*!
*  \brief     : This function will return the gsa client id created during 
                SYSTEMUTIL_HDL_CreateClient.
*
*
*  \return    : uint32_t
*
*******************************************************************************/

uint32_t GSA_GetGsaClientId(void);

/****************************************************************************
*
*  Function Name   : GSA_DestroySysUtilHdlObjectAndHdl
*
******************************************************************************/
/*!
*  \brief          : This function will destroy system util handle object & handle
*                    and resets handle to invalid value.
*
*  \param[in/out]  : p_handle - Reference of sysutil handle.
*
*  \return         : GSA_BASIC_STATUS
*
*******************************************************************************/
GSA_BASIC_STATUS GSA_DestroySysUtilHdlObjectAndHdl(SYSTEMUTIL_HDL_Handle_t *p_handle);

/****************************************************************************
*
*Function Name :    GSA_ReadSourceMask
*
*Description           This function will return the Source Mask from config file
*parameters[out]    config_file_values : configuration values
*
*Returns               \Returns Source Mask Value
*
******************************************************************************/
uint32_t GSA_ReadSourceMask(void);

#if 0
GSA_BASIC_STATUS GSA_INT_PrintResultNode(SYSTEMUTIL_DLIST_ListNode_t temp_node);
#endif
#endif

