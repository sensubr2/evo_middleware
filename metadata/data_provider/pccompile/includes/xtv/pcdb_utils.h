/*****************************************************************************
*  Copyright (c) 2011  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Compact Database
*  Task/Module Name    : PCDB
*  File Name           : pcdb_utils.h
*  Author              : Josie Kokkat 
*  Creation Date       : 6 Oct 2011
*
*  Description         : Utility funcitons for PCDB
*
******************************************************************************/
#ifndef _PCDB_UTILS_H_
#define _PCDB_UTILS_H_

#ifndef MAX
# define MAX(x,y) ((x) < (y) ? (y) : (x))
#endif
#ifndef MIN
# define MIN(x,y) ((x) > (y) ? (y) : (x))
#endif

typedef SYSTEMUTIL_DLIST_ListNode_t PCDB_RESULT_SYSTEM_DLIST_NODE;
typedef enum _PARAM_TYPE_QUALIFIER_
{
    PARAM_TYPE_QUALIFIER_INVALID,
    PARAM_TYPE_QUALIFIER_ULONG,
    PARAM_TYPE_QUALIFIER_BITFILED,
    PARAM_TYPE_QUALIFIER_STRING,
    PARAM_TYPE_QUALIFIER_DATA,
    PARAM_TYPE_QUALIFIER_OPERAND,
    PARAM_TYPE_QUALIFIER_LAST
}PARAM_TYPE_QUALIFIER;
    

PUBFUNC void*	PCDB_Malloc(XULONG size);
PUBFUNC void	PCDB_Free (void *mem_addr);

/*DLIST functions*/
PUBFUNC XSTATUS PCDB_ResultList_InitSuite(void);
PUBFUNC XSTATUS PCDB_ResultList_TermSuite(void);
PUBFUNC XSTATUS PCDB_ResultList_Create(PCDB_RESULT_SYSTEM_DLIST* dList);
PUBFUNC XSTATUS PCDB_ResultList_Destroy(PCDB_RESULT_SYSTEM_DLIST* dList);
PUBFUNC XSTATUS PCDB_ResultList_AppendNode(void* data, PCDB_RESULT_SYSTEM_DLIST dList);
PUBFUNC XSTATUS PCDB_ResultList_PrependNode(void* data, PCDB_RESULT_SYSTEM_DLIST dList);
PUBFUNC XSTATUS PCDB_ResultList_InsertBefore(void* data, 
                                        PCDB_RESULT_SYSTEM_DLIST dList,
                                        PCDB_RESULT_SYSTEM_DLIST_NODE thisNode);
PUBFUNC XSTATUS PCDB_ResultList_InsertAfter(void* data, 
                                       PCDB_RESULT_SYSTEM_DLIST dList,
                                       PCDB_RESULT_SYSTEM_DLIST_NODE thisNode);
PUBFUNC XSTATUS PCDB_ResultList_RemoveNode(PCDB_RESULT_SYSTEM_DLIST_NODE lnode,
                                   PCDB_RESULT_SYSTEM_DLIST dList);
PUBFUNC XSTATUS PCDB_ResultList_Count(PCDB_RESULT_SYSTEM_DLIST list,XULONG *count);
PUBFUNC PCDB_RESULT_SYSTEM_DLIST_NODE PCDB_ResultList_PrevNode(PCDB_RESULT_SYSTEM_DLIST dList, 
                                                            PCDB_RESULT_SYSTEM_DLIST_NODE lnode);
PUBFUNC PCDB_RESULT_SYSTEM_DLIST_NODE PCDB_ResultList_NextNode(PCDB_RESULT_SYSTEM_DLIST dList, 
                                                            PCDB_RESULT_SYSTEM_DLIST_NODE lnode);
PUBFUNC PCDB_RESULT_SYSTEM_DLIST_NODE PCDB_ResultList_FirstNode(PCDB_RESULT_SYSTEM_DLIST dList);
PUBFUNC PCDB_RESULT_SYSTEM_DLIST_NODE PCDB_ResultList_LastNode(PCDB_RESULT_SYSTEM_DLIST dList);
PUBFUNC void*   PCDB_ResultList_NodeGet(PCDB_RESULT_SYSTEM_DLIST_NODE lnode);
PUBFUNC XSTATUS PCDB_ResultList_FreeList(PCDB_RESULT_SYSTEM_DLIST resultList);

/*system String*/
PUBFUNC XSTATUS PCDB_Utils_CreateSystemString(const XUCHAR*         encodedString,
                                              PCDB_STRING_ENCODING  encoding,                                   
                                              PCDB_STRING_LANGUAGE  language,
                                              PCDB_SYSTEM_STRING*   pString);

PUBFUNC XSTATUS PCDB_Utils_CloneSystemString(PCDB_SYSTEM_STRING   srcString,
                                             PCDB_SYSTEM_STRING*   pDestString);
PUBFUNC XSTATUS PCDB_Utils_DestroySystemString(PCDB_SYSTEM_STRING*   pString);	
/* @brief : the memory for this string(buffer) will be allocated internally
            should be freed by the caller*/
PUBFUNC XSTATUS PCDB_Utils_GetSystemString(PCDB_SYSTEM_STRING sm_string, 
								 PCDB_STRING_ENCODING* encoding,									
								 PCDB_STRING_LANGUAGE* language,
								 XULONG u32MaxLength, 
								 XUCHAR**	buffer);
/* @brief : the memory for this string (pString) will be allocated internally
            should be freed by the caller*/
PUBFUNC XSTATUS PCDB_Utils_GetString(PCDB_STRING_DATA*         pInString,
                                     XUCHAR**                  pString, 
                                     PCDB_STRING_ENCODING*     resultCharEncoding,
                                     PCDB_STRING_LANGUAGE*     resultLang,
                                     XBOOL*                    bIsDefaultEncoding);

PUBFUNC XSTATUS PCDB_Utils_GetLangAndEncoding(XULONG lang_code,
                                              PCDB_STRING_ENCODING*  pcdb_encod,
                                              PCDB_STRING_LANGUAGE**  pcdb_lang);

PUBFUNC XSTATUS PCDB_Utils_ConvertStringEncoding(XUCHAR* pStr,
                                                PCDB_STRING_ENCODING     pcdb_in_encod,
                                                PCDB_STRING_LANGUAGE*    pcdb_in_lang,
                                                PCDB_STRING_ENCODING     pcdb_out_encod,
                                                XULONG                   u32MaxLen,
                                                XUCHAR**                 outStr);

PUBFUNC XSTATUS PCDB_Utils_HandleSpecialChars(XUCHAR** pSearchStr);
PUBFUNC XSTATUS PCDB_Utils_FilterResultString(XUCHAR* pSearchStr, XUCHAR** resultStr);
PUBFUNC XSTATUS PCDB_Utils_StringToLower(XUCHAR* pString);

PUBFUNC XSTATUS PCDB_Utils_atoi(XUCHAR *str, XULONG* int_val);
/* @brief : the memory for this string(str) will be allocated internally
            should be freed by the caller*/
PUBFUNC XSTATUS PCDB_Utils_itoa( XULONG int_val, XULONG max_len, XUCHAR** str);

PUBFUNC XSTATUS PCDB_Utils_ValidateParamBag(PCDB_SEARCH_PARAM* pPcdbParam);

PUBFUNC XSTATUS PCDB_Utils_CopyParam(PCDB_SEARCH_PARAM** pPcdbParam,
                                     PCDB_SEARCH_PARAM*  pluginParam);
PUBFUNC XSTATUS PCDB_Utils_FreeParam(PCDB_SEARCH_PARAM* pPcdbParam);

#endif /*_PCDB_UTILS_H_*/

