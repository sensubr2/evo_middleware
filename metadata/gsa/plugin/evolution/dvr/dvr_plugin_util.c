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
*  Project Name         : GSA
*  Task/Module Name     : GSA DVR Plug-In
*  File Name            : dvr_plugin_util.c
*  Author               : Sairam G
*  Originated           : 13 - 06 - 2013 4:48 PM
*
*  Description          : This File exposes the util interfaces to be by plugin
*
*
******************************************************************************/
/* private include files */
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/
#include "dvr_plugin_prv.h"
#include "memman_common.h"
#include "memman_api.h"
#include "memman.h"
#include "pcdb.h"
#include "pcdb_utils.h"

/*lint +e19 +e612* +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/
/*lint -e717 */ /* This is to supress do while(0) */
/*lint -e801 */ /* This is for goto */
/*lint -e611 */ /* This is for susp cast. it comes for only func ptrs present here */

static MEMMAN_API_MemoryPoolHandle *f_dvr_plugin_pool_handle;

static SYSTEMUTIL_CTX_Context   f_dvr_plugin_context;

DIAG_LOG_uiSegmentId_t g_dvr_plugin_segment_id;

static SYSTEM_STATUS DVR_PLUGIN_InitDiag(void);

static SYSTEM_STATUS DVR_PLUGIN_TermDiag(void);

/*===========================================================================*/
/**
 * \brief DVR_PLUGIN_InitDiag
 *
 * \param[in] void.
 *
 * \return #DIAG_LOG_STATUS_SUCCESS - Diag registered successfully.
 * \return #DIAG_LOG_STATUS_FAILURE - Failed to register.
 *
 */
/*===========================================================================*/
static SYSTEM_STATUS DVR_PLUGIN_InitDiag(void)
{
    SYSTEM_STATUS status = DIAG_LOG_STATUS_SUCCESS;

    DVR_PLUGIN_ENTER("DVR_PLUGIN_InitDiag");

    if(DIAG_LOG_STATUS_SUCCESS != DIAG_LOG_Init())
    {
        DVR_PLUGIN_ERROR(("DIAG_LOG_Init Failed"));
    }
    else if(DIAG_LOG_STATUS_SUCCESS != (status = DIAG_LOG_RegisterTraceSegment(
                                            (const char*)DVR_PLUGIN_NAME, /* GSA DVR PLUGIN */
                                            0,
                                            NULL,
                                            &g_dvr_plugin_segment_id)))
    {
        DVR_PLUGIN_ERROR(("DIAG_LOG_RegisterTraceSegment Failed"));
    }
    else
    {
        status = DIAG_LOG_STATUS_SUCCESS;
    }

    DVR_PLUGIN_EXIT(status);
    return(status);
}

/******************************************************************************
 *  Function Name : DVR_PLUGIN_TermDiag
 *****************************************************************************/
 /*!
 *  \brief         This function terminates Diag
 *
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                 posssible values are
 *                  MEMMAN_API_STATUS_OK if completed successfully.
 *                  MEMMAN_API_STATUS_FAILURE The function has failed.
 *
 *  \pre           System Alarm should be intialized
 *
 *  \post          It just terminates DIAG
 *****************************************************************************/
static SYSTEM_STATUS DVR_PLUGIN_TermDiag(void)
{
    SYSTEM_STATUS status = DIAG_LOG_STATUS_SUCCESS;

    DVR_PLUGIN_ENTER("DVR_PLUGIN_TermDiag");

    if(DIAG_LOG_STATUS_SUCCESS != (status = DIAG_LOG_UnregisterTraceSegment(g_dvr_plugin_segment_id)))
    {
        DVR_PLUGIN_ERROR(("DIAG_LOG_UnregisterTraceSegment Failed 0x%X", status));
    }
    else if(DIAG_LOG_STATUS_SUCCESS != (status = DIAG_LOG_Term()))
    {
        DVR_PLUGIN_ERROR(("DIAG_LOG_Term Failed 0x%X", status));
    }
    else
    {
        status = DIAG_LOG_STATUS_SUCCESS;
    }

    DVR_PLUGIN_EXIT(status);
    return (status);
}

SYSTEM_STATUS DVR_PLUGIN_INT_Init(void)
{
    SYSTEM_STATUS status = MEMMAN_API_STATUS_FAILURE;

    DVR_PLUGIN_ENTER("DVR_PLUGIN_INT_Init");

    if(DIAG_LOG_STATUS_SUCCESS != (status = DVR_PLUGIN_InitDiag()))
    {
        DVR_PLUGIN_ERROR(("DVR_PLUGIN_InitDiag Failed 0x%X", status));
    }
    else if(SYSTEMSTRING_STATUS_OK != (status = SYSTEMSTRING_Init()))
    {
        DVR_PLUGIN_ERROR(("SYSTEMSTRING_Init Failed 0x%X", status));
    }
    else if(MEMMAN_API_STATUS_OK != (status = MEMMAN_API_Init()))
    {
        DVR_PLUGIN_ERROR(("MEMMAN_API_Init Failed 0x%X", status));
    }
    else if(SYSTEMUTIL_STATUS_OK != (status = SYSTEMUTIL_DLIST_Init()))
    {
        DVR_PLUGIN_ERROR(("SYSTEMUTIL_DLIST_Init Failed 0x%X", status));
    }
    else
    {
        /* Create Pool */
        status = MEMMAN_API_MemoryPoolCreateFixedSizeP(
                                              &f_dvr_plugin_pool_handle,
                                              DVR_PLUGIN_POOL_NAME,
                                              NULL,
                                              DVR_PLUGIN_POOL_SIZE);
        if((MEMMAN_API_STATUS_OK != status) && (MEMMAN_API_STATUS_POOL_EXISTS != status))
        {
            DVR_PLUGIN_ERROR(("MEMMAN_API_MemoryPoolCreateFixedSizeP Failed 0x%X", status));
        }

        /* Create SYSTEMUTIL context */
        if(SYSTEMUTIL_STATUS_OK != (status = SYSTEMUTIL_CTX_ContextCreate(&f_dvr_plugin_context,
                                                                DVR_PLUGIN_Malloc,
                                                                DVR_PLUGIN_Free,
                                                                NULL,
                                                                NULL)))
        {
            DVR_PLUGIN_ERROR(("SYSTEMUTIL_CTX_ContextCreate Failed 0x%X", status));
        }
    }

    DVR_PLUGIN_EXIT(status);
    return status;
}

void DVR_PLUGIN_INT_Term(void)
{
    SYSTEM_STATUS status = MEMMAN_API_STATUS_FAILURE;

    DVR_PLUGIN_ENTER("DVR_PLUGIN_Term");

    status = status;
    if(SYSTEMSTRING_STATUS_OK != (status = SYSTEMSTRING_Term()))
    {
        DVR_PLUGIN_ERROR(("SYSTEMSTRING_Term Failed 0x%X", status));
    }
    else if(MEMMAN_API_STATUS_OK != (status = MEMMAN_API_MemoryPoolDestroyP(f_dvr_plugin_pool_handle)))
    {
        DVR_PLUGIN_ERROR(("MEMMAN_API_MemoryPoolDestroyP Failed 0x%X", status));
    }
    else if(MEMMAN_API_STATUS_OK != (status = MEMMAN_API_Term()))
    {
        DVR_PLUGIN_ERROR(("MEMMAN_API_Term Failed 0x%X", status));
    }
    else if(DIAG_LOG_STATUS_SUCCESS != (status = DVR_PLUGIN_TermDiag()))
    {
        DVR_PLUGIN_ERROR(("DVR_PLUGIN_TermDiag Failed 0x%X", status));
    }
    else
    {
        DVR_PLUGIN_ERROR(("DVR_PLUGIN_Term Success"));
    }

    DVR_PLUGIN_EXIT(status);
}

void* DVR_PLUGIN_Malloc(uint32_t size)
{
    void *mem_ptr = NULL;
    DVR_PLUGIN_ENTER("DVR_PLUGIN_Malloc");

    mem_ptr = MEMMAN_API_AllocStaticP(
                                f_dvr_plugin_pool_handle,
                                size);
    if( mem_ptr )
    {
        memset(mem_ptr, 0U, size);
    }
    DVR_PLUGIN_EXIT(mem_ptr);
    return mem_ptr;
}

SYSTEM_STATUS DVR_PLUGIN_Free(void* ptr)
{
    SYSTEM_STATUS status = MEMMAN_API_STATUS_FAILURE;

    DVR_PLUGIN_ENTER("DVR_PLUGIN_Free");

    status = MEMMAN_API_FreeStaticP(f_dvr_plugin_pool_handle, ptr);

    DVR_PLUGIN_EXIT(status);

    return status;
}

XSTATUS DVR_PLUGIN_ResultListCreate(PCDB_RESULT_SYSTEM_DLIST* dlist)
{
    XSTATUS  stat = X_ERROR;

    DVR_PLUGIN_ENTER("DVR_PLUGIN_ResultListCreate");
    /* Create list */
    if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_DLIST_Create(
                        (SYSTEMUTIL_DLIST_List_t*)dlist,
                        f_dvr_plugin_context,
                        SYSTEMUTIL_DLIST_COUNT_T_MAX))
    {
        stat = X_OK;
    }

    DVR_PLUGIN_EXIT(stat);
    return stat;
}

XSTATUS DVR_PLUGIN_ResultListAppendNode(void* data, PCDB_RESULT_SYSTEM_DLIST dlist)
{
    XSTATUS                         pcdb_status = X_OK;
    SYSTEM_STATUS                   dlist_status = SYSTEMUTIL_STATUS_OK;
    SYSTEMUTIL_DLIST_ListNode_t   lnode;

    DVR_PLUGIN_ENTER("DVR_PLUGIN_ResultListAppendNode");

    dlist_status  = SYSTEMUTIL_DLIST_NodeCreate((SYSTEMUTIL_DLIST_ListNode_t*)(&lnode),
                                                                    f_dvr_plugin_context, data);
    DVR_PLUGIN_CHECK_ERROR((SYSTEMUTIL_STATUS_OK == dlist_status), pcdb_status, X_ERROR);

    dlist_status  = SYSTEMUTIL_DLIST_Append((SYSTEMUTIL_DLIST_List_t)dlist,
                                      (SYSTEMUTIL_DLIST_ListNode_t)lnode);
    DVR_PLUGIN_CHECK_ERROR((SYSTEMUTIL_STATUS_OK == dlist_status), pcdb_status, X_ERROR);

    XDEBUG_EXIT_POINT;

    DVR_PLUGIN_EXIT(pcdb_status);
    return pcdb_status;
}

XSTATUS DVR_PLUGIN_UtilsGetString(PCDB_STRING_DATA*         string_in,
                                  XUCHAR**                  plain_string,
                                  PCDB_STRING_ENCODING*     result_encoding,
                                  PCDB_STRING_LANGUAGE*     result_lang,
                                  bool*                     is_default_encoding)
{
    XSTATUS             pcdb_status = X_OK;
    XULONG              string_len = 0;

    DVR_PLUGIN_ENTER("DVR_PLUGIN_UtilsGetString");

    if((PCDB_STRING_TYPE_SYSTEM_STRING == string_in->string_type)
                            &&  (NULL != string_in->string.system_string))
    {
        /*if yes, get the string from the system string and destroy the system string*/
        /*Get the langauage and Encoding for result strings fron the input string*/
        pcdb_status = DVR_PLUGIN_UtilsGetSystemString(string_in->string.system_string,
                                        result_encoding,
                                        result_lang,
                                        PCDB_MAX_SEARCH_STRING_LENGTH,
                                        plain_string);
        DVR_PLUGIN_CHECK_EXPRESSION(X_OK == pcdb_status);
        *is_default_encoding = false;

    }
    else if((PCDB_STRING_TYPE_PLAIN_STRING == string_in->string_type) &&  (NULL != plain_string))
    {
        DVR_PLUGIN_INFO(("Search_Plugin call: Allocating mem for Plain Search String"));
        string_len = MIN(PCDB_MAX_SEARCH_STRING_LENGTH,
                        string_in->string.plain_string.string_len + 1);
        *plain_string = (XUCHAR*)DVR_PLUGIN_Malloc(string_len);
        DVR_PLUGIN_CHECK_ERROR((NULL != *plain_string), pcdb_status, X_ERROR);
        memcpy(*plain_string, string_in->string.plain_string.pString, string_len);
    }

    XDEBUG_EXIT_POINT;
    if((X_OK != pcdb_status) && (NULL != plain_string) && (NULL != *plain_string))
    {
        DVR_PLUGIN_Free(*plain_string);
        *plain_string = NULL;
    }

    DVR_PLUGIN_EXIT(pcdb_status);
    return pcdb_status;
}

XSTATUS DVR_PLUGIN_UtilsGetSystemString(PCDB_SYSTEM_STRING      sm_string,
                                        PCDB_STRING_ENCODING*   encoding,
                                        PCDB_STRING_LANGUAGE*   language,
                                        XULONG                  u32MaxLength,
                                        XUCHAR**                buffer)
{
    XSTATUS         return_status = X_ERROR;
    uint32_t        length = 0;
    SYSTEM_STATUS   stat;

    DVR_PLUGIN_ENTER("DVR_PLUGIN_UtilsGetSystemString");

    *buffer = NULL;

    stat = SYSTEMSTRING_GetEncoding(sm_string, (SYSTEMSTRING_Encoding*) encoding);
    DVR_PLUGIN_CHECK_ERROR((SYSTEMSTRING_STATUS_OK == stat), return_status, X_ERROR);

    stat = SYSTEMSTRING_GetLanguage(sm_string, (SYSTEMLANG_ISO639*) language);
    DVR_PLUGIN_CHECK_ERROR((SYSTEMSTRING_STATUS_OK == stat), return_status, X_ERROR);

    stat = SYSTEMSTRING_GetByteLength(sm_string, *encoding, &length);
    DVR_PLUGIN_CHECK_ERROR((SYSTEMSTRING_STATUS_OK == stat), return_status, X_ERROR);

    if(0U != length)
    {
        *buffer = (XUCHAR*) DVR_PLUGIN_Malloc(length + 1);
    }

    DVR_PLUGIN_CHECK_EXPRESSION(NULL != *buffer);

    stat = SYSTEMSTRING_GetBytes(sm_string, *encoding, u32MaxLength, &length, *buffer);
    DVR_PLUGIN_CHECK_ERROR((SYSTEMSTRING_STATUS_OK == stat), return_status, X_ERROR);

    *(*buffer + length) = '\0';
    DVR_PLUGIN_INFO(("SYSTEM string retrieved buffer is %s", *buffer));
    return_status = X_OK;

    XDEBUG_EXIT_POINT;
    if((X_ERROR == return_status) && (NULL != *buffer))
    {
        DVR_PLUGIN_Free(*buffer);
        *buffer = NULL;
    }

    DVR_PLUGIN_EXIT(return_status);
    return return_status;
}

XSTATUS DVR_PLUGIN_UtilsDestroySystemString(PCDB_SYSTEM_STRING* pString)
{
    XSTATUS         pcdbRet = X_OK;
    SYSTEM_STATUS   stat = SYSTEMSTRING_STATUS_FAILED;

    DVR_PLUGIN_ENTER("DVR_PLUGIN_UtilsDestroySystemString");

    stat = SYSTEMSTRING_Destroy(*pString);
    *pString = NULL;
    DVR_PLUGIN_CHECK_ERROR((SYSTEMSTRING_STATUS_OK == stat), pcdbRet, X_ERROR);

    XDEBUG_EXIT_POINT;

    DVR_PLUGIN_EXIT(pcdbRet);
    return pcdbRet;
}

XSTATUS DVR_PLUGIN_UtilsFreeParam(PCDB_SEARCH_PARAM* pcdb_param)
{
    XULONG                          itr = 0;
    XSTATUS                         pcdb_status = X_OK;
    PCDB_PARAMETER_BAG_PARAMETER*   param_bag = NULL;

    DVR_PLUGIN_ENTER("DVR_PLUGIN_UtilsFreeParam");

    if(NULL != pcdb_param)
    {
        param_bag = pcdb_param->pParam_bag;
        DVR_PLUGIN_INFO(("No of Params %lu", pcdb_param->num_of_params));

        if((NULL != param_bag) && (0 != pcdb_param->num_of_params))
        {
            for(itr = 0; itr < pcdb_param->num_of_params; itr++, param_bag++)
            {
                switch(param_bag->type)
                {
                    case PCDB_PARAM_TYPE_EVENT_NAME:
                    case PCDB_PARAM_TYPE_EVENT_SYNOPSIS:
                    case PCDB_PARAM_TYPE_LOCATOR_EVENT:
                        if((PCDB_STRING_TYPE_PLAIN_STRING == param_bag->data.string_data.string_type)
                                 && (NULL != param_bag->data.string_data.string.plain_string.pString))
                        {
                            DVR_PLUGIN_Free(param_bag->data.string_data.string.plain_string.pString);
                            param_bag->data.string_data.string.plain_string.pString = NULL;
                        }
                        else if(PCDB_STRING_TYPE_SYSTEM_STRING == param_bag->data.string_data.string_type)
                        {
                            pcdb_status = PCDB_Utils_DestroySystemString(&(param_bag->data.string_data.string.system_string));
                            DVR_PLUGIN_CHECK_EXPRESSION(X_ERROR != pcdb_status);
                        }
                        break;
                    default:
                        break;
                }
            }
            DVR_PLUGIN_Free(pcdb_param->pParam_bag);
            pcdb_param->pParam_bag = NULL;
        }
        DVR_PLUGIN_Free(pcdb_param);
    }

    XDEBUG_EXIT_POINT;

    if(X_ERROR == pcdb_status)
    {
        DVR_PLUGIN_INFO(("PCDB param bag Free failed"));
    }

    DVR_PLUGIN_EXIT(pcdb_status);
    return pcdb_status;
}

XSTATUS DVR_PLUGIN_Utilsatoi(XUCHAR *str, XULONG* int_val)
{
    *int_val = (XULONG)atoi((const char *)str);
    return XSTATUS_OK;
}
/*lint +e717 */
/*lint +e801 */
/*lint +e611 */

#ifdef ENABLE_GSA_DVRPLUGIN_MEMORY_STATS
void Print_Memory(char *func, int line)
{
    MEMMAN_TEST_PrintStats(f_dvr_plugin_pool_handle, func, line);
}
#endif

