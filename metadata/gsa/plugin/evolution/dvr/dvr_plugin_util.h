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
*  Project Name       	: GSA
*  Task/Module Name     : DVR Plug-in
*  File Name           	: dvr_plugin_util.h
*  Author              	: Sairam G
*  Originated          	:
*
*  Description 		    : Private header file to dvr_plugin
*
*
******************************************************************************/
#ifndef _DVR_PLUGIN_UTIL_H_
#define _DVR_PLUGIN_UTIL_H_

extern DIAG_LOG_uiSegmentId_t g_dvr_plugin_segment_id;

#define DVR_PLUGIN_ENTER(x)     DIAG_DECLARE_FUNCTION(x); do { DIAG_LOG_FN_ENTRY(g_dvr_plugin_segment_id); } while(0)
#define DVR_PLUGIN_EXIT(value) do { DIAG_LOG_FN_EXIT(g_dvr_plugin_segment_id, value); } while(0)
#define DVR_PLUGIN_PARAMS(msg) do { DIAG_LOG_PARAMS(g_dvr_plugin_segment_id, msg); } while(0)
#define DVR_PLUGIN_RETURN(msg) do { DIAG_LOG_RETURN(g_dvr_plugin_segment_id, msg); } while(0)
#define DVR_PLUGIN_INFO(msg)   do { DIAG_LOG_INFO(g_dvr_plugin_segment_id, msg); } while(0)
#define DVR_PLUGIN_EVENT(msg)  do { DIAG_LOG_EVENT(g_dvr_plugin_segment_id, msg); } while(0)
#define DVR_PLUGIN_WARN(msg)   do { DIAG_LOG_WARN(g_dvr_plugin_segment_id, msg); } while(0)
#define DVR_PLUGIN_ERROR(msg)  do { DIAG_LOG_ERROR(g_dvr_plugin_segment_id, msg); } while(0)
#define DVR_PLUGIN_FATAL(msg)  do { DIAG_LOG_FATAL(g_dvr_plugin_segment_id, msg); } while(0)

#define DVR_PLUGIN_POOL_NAME        "DVR_PLUGIN"

#define DVR_PLUGIN_NAME             "DVR_PLUGIN"

#ifndef MAX
# define MAX(x,y) ((x) < (y) ? (y) : (x))
#endif
#ifndef MIN
# define MIN(x,y) ((x) > (y) ? (y) : (x))
#endif

#ifndef GSA_DVR_PLUGIN_POOL_SIZE				/* This allows project to define if there is any problem */
#define DVR_PLUGIN_POOL_SIZE        (20480U)	/* 20K -> default value same as defined in cmcf_memman_internal.h */
#else
#define DVR_PLUGIN_POOL_SIZE        (GSA_DVR_PLUGIN_POOL_SIZE * 1024)
#endif /* !GSA_DVR_PLUGIN_POOL_SIZE */

#define DVR_PLUGIN_CHECK_ERROR(expression,stat,err) \
    if (!(expression)) \
    { \
        DVR_PLUGIN_ERROR(("**** DVR_PLUGIN_CHECK_ERROR: %s failed", #expression)); \
        stat = err; \
        DVR_PLUGIN_ERROR(("**** DVR_PLUGIN_CHECK_ERROR: Setting %s to %s", #stat, #err)); \
        goto __XDEBUG_EXIT_LABEL; \
    }

#define DVR_PLUGIN_CHECK_EXPRESSION(expression) \
    if (!(expression)) \
    { \
        goto __XDEBUG_EXIT_LABEL; \
    }

SYSTEM_STATUS DVR_PLUGIN_INT_Init(void);

void DVR_PLUGIN_INT_Term(void);

void* DVR_PLUGIN_Malloc(uint32_t size);

SYSTEM_STATUS DVR_PLUGIN_Free(void* ptr);

XSTATUS DVR_PLUGIN_ResultListCreate(PCDB_RESULT_SYSTEM_DLIST* dlist);

XSTATUS DVR_PLUGIN_ResultListAppendNode(void* data, PCDB_RESULT_SYSTEM_DLIST dlist);

XSTATUS DVR_PLUGIN_UtilsGetString(PCDB_STRING_DATA*         string_in,
                                  XUCHAR**                  plain_string,
                                  PCDB_STRING_ENCODING*     result_encoding,
                                  PCDB_STRING_LANGUAGE*     result_lang,
                                  bool*                     is_default_encoding);

XSTATUS DVR_PLUGIN_UtilsGetSystemString(PCDB_SYSTEM_STRING      sm_string,
                                  PCDB_STRING_ENCODING*   encoding,
                                  PCDB_STRING_LANGUAGE*   language,
                                  XULONG                  u32MaxLength,
                                  XUCHAR**                buffer);

XSTATUS DVR_PLUGIN_UtilsDestroySystemString(PCDB_SYSTEM_STRING* pString);

XSTATUS DVR_PLUGIN_UtilsFreeParam(PCDB_SEARCH_PARAM* pcdb_param);

XSTATUS DVR_PLUGIN_Utilsatoi(XUCHAR *str, XULONG* int_val);

#endif /*_DVR_PLUGIN_UTIL_H_*/
