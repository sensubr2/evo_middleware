/*****************************************************************************
*  Copyright (c) 2014  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         : GSA
*  Task/Module Name     : LOCALSI Plug-in
*  File Name            : localsi_plugin_util.h
*  Originated           :
*
*  Description          : Private header file to localsi_plugin
*
*
******************************************************************************/
#ifndef _LOCALSI_PLUGIN_UTIL_H_
#define _LOCALSI_PLUGIN_UTIL_H_

extern DIAG_LOG_uiSegmentId_t f_localsi_plugin_segment_id;

#define LOCALSI_PLUGIN_ENTER(x)     DIAG_DECLARE_FUNCTION(x); do { DIAG_LOG_FN_ENTRY(f_localsi_plugin_segment_id); } while(0)
#define LOCALSI_PLUGIN_EXIT(value) do { DIAG_LOG_FN_EXIT(f_localsi_plugin_segment_id, value); } while(0)
#define LOCALSI_PLUGIN_PARAMS(msg) do { DIAG_LOG_PARAMS(f_localsi_plugin_segment_id, msg); } while(0)
#define LOCALSI_PLUGIN_RETURN(msg) do { DIAG_LOG_RETURN(f_localsi_plugin_segment_id, msg); } while(0)
#define LOCALSI_PLUGIN_INFO(msg)   do { DIAG_LOG_INFO(f_localsi_plugin_segment_id, msg); } while(0)
#define LOCALSI_PLUGIN_EVENT(msg)  do { DIAG_LOG_EVENT(f_localsi_plugin_segment_id, msg); } while(0)
#define LOCALSI_PLUGIN_WARN(msg)   do { DIAG_LOG_WARN(f_localsi_plugin_segment_id, msg); } while(0)
#define LOCALSI_PLUGIN_ERROR(msg)  do { DIAG_LOG_ERROR(f_localsi_plugin_segment_id, msg); } while(0)
#define LOCALSI_PLUGIN_FATAL(msg)  do { DIAG_LOG_FATAL(f_localsi_plugin_segment_id, msg); } while(0)

#define LOCALSI_PLUGIN_POOL_NAME        "LOCALSI_PLUGIN"

#define LOCALSI_PLUGIN_NAME             "LOCALSI_PLUGIN"

#define LOCALSI_PLUGIN_POOL_SIZE        (20480U) /* ((GSA_MAX_SEARCH_SESSIONS * GSA_MAX_AUTOCOMPLETE_SESSIONS) * LOCALSI_PLUGIN_SESSION_SIZE) */

#define IS_BIT_SET(str,pos) ((str) & (pos))

/* This macro will indicate the maximum value of first byte of the string. */
#define DVB_LAST_PRE (0x1F)
#define SHIFT_BYTE (8)

#define LANG_CODE_ISO_6937_DVB 0x0
#define LANG_CODE_ISO_8859_1 0x100001
#define LANG_CODE_ISO_8859_2 0x100002
#define LANG_CODE_ISO_8859_3 0x100003
#define LANG_CODE_ISO_8859_4 0x100004
#define LANG_CODE_ISO_8859_5 0x100005
#define LANG_CODE_ISO_8859_6 0x100006
#define LANG_CODE_ISO_8859_7 0x100007
#define LANG_CODE_ISO_8859_8 0x100008
#define LANG_CODE_ISO_8859_9 0x100009
#define LANG_CODE_ISO_8859_a 0x10000a
#define LANG_CODE_ISO_8859_b 0x10000b
#define LANG_CODE_ISO_8859_d 0x10000d
#define LANG_CODE_ISO_8859_e 0x10000e
#define LANG_CODE_ISO_8859_f 0x10000f

SYSTEM_STATUS LOCALSI_PLUGIN_INT_Init(void);

void LOCALSI_PLUGIN_INT_Term(void);

void* LOCALSI_PLUGIN_Malloc(uint32_t size);

SYSTEM_STATUS LOCALSI_PLUGIN_Free(void* ptr);

STATUS LOCALSI_PLUGIN_ResultListCreate(SYSTEMUTIL_DLIST_List_t* dlist);

STATUS LOCALSI_PLUGIN_ResultListAppendNode(void* data, SYSTEMUTIL_DLIST_List_t dlist);

STATUS LOCALSI_PLUGIN_UtilsGetString(GSA_STRING_DATA* string_in,
                                        UBYTE** plain_string,
                                        SYSTEMSTRING_Encoding* result_encoding,
                                        SYSTEMLANG_ISO639* result_lang,
                                        bool* is_default_encoding);

STATUS LOCALSI_PLUGIN_UtilsGetSystemString(SYSTEMSTRING_Handle sm_string,
                                        SYSTEMSTRING_Encoding* encoding,
                                        SYSTEMLANG_ISO639* language,
                                        ULONG u32MaxLength,
                                        UBYTE** buffer);

STATUS LOCALSI_PLUGIN_UtilsGetUtf8String(UBYTE *encoded_string, SYSTEMLANG_ISO639 *str_lang,
                                         uint8_t **utf8_string,
                                         uint16_t *utf8_str_length);

STATUS LOCALSI_PLUGIN_CreateAutoCompCriteriaParambag(
                            GSA_AUTOCOMPLETE_CONFIGURATIONS*  auto_comp_config,
                            GSA_STRING_DATA*                  auto_comp_string_info,
                            GSA_PARAMETER_BAG                 criteria_bag,
                            CDB_SEARCH_PARAMS_EX*             cdb_search_param);

SYSTEM_STATUS LOCALSI_PLUGIN_MutexInit(void);

SYSTEM_STATUS LOCALSI_PLUGIN_MutexDestroy(void);

SYSTEM_STATUS LOCALSI_PLUGIN_MutexLock(void);

SYSTEM_STATUS LOCALSI_PLUGIN_MutexUnlock(void);

#ifdef ENABLE_GSA_LOCALSIPLUGIN_MEMORY_STATS
void LOCALSI_PLUGIN_UTIL_Print_MemoryStats(const char *func, int line);
#endif

#endif /*_LOCALSI_PLUGIN_UTIL_H_*/

