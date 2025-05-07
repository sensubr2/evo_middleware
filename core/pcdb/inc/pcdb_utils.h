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

#include "pcdb_client.h"

#include "type.h"
#include "apitype.h"

#define PCDB_ENC_ENGLISH_6937_DVB               (0)
#define PCDB_ENC_LATIN_8859_1                   (0x100001)
#define PCDB_ENC_LATIN_8859_2                   (0x100002)
#define PCDB_ENC_LATIN_8859_3                   (0x100003)
#define PCDB_ENC_LATIN_8859_4                   (0x100004)
#define PCDB_ENC_RUSSIAN_CYRILIC_8859_5         (0x100005)
#define PCDB_ENC_RUSSIAN_CYRILIC_8859_5_SHRT    (DVB_CYRILLIC_PRE)  //= 0x01;
#define PCDB_ENC_ARABIC_8859_6                  (0x100006)
#define PCDB_ENC_ARABIC_8859_6_SHRT             (DVB_ARABIC_PRE)    //0x02
#define PCDB_ENC_GREEK_8859_7                   (0x100007)
#define PCDB_ENC_GREEK_8859_7_SHRT              (DVB_GREEK_PRE)     //0x03
#define PCDB_ENC_HEBREW_8859_8                  (0x100008)
#define PCDB_ENC_HEBREW_8859_8_SHRT             (DVB_HEBREW_PRE)    //0x04
#define PCDB_ENC_LATIN_8859_9                   (0x100009)
#define PCDB_ENC_LATIN_8859_9_SHRT              (DVB_LATIN5_PRE)    //0x05
#define PCDB_ENC_LATIN_8859_10                  (0x10000a)
#define PCDB_ENC_LATIN_8859_10_SHRT             (DVB_LATIN6_PRE)    //0x06
#define PCDB_ENC_THAI_8859_11                   (0x10000b)
#define PCDB_ENC_THAI_8859_11_SHRT              (DVB_THAI_PRE)      //0x07
#define PCDB_ENC_BALTIC_8859_13                 (0x10000d)
#define PCDB_ENC_BALTIC_8859_13_SHRT            (DVB_LATIN7_PRE)    //0x09
#define PCDB_ENC_CELTIC_8859_14                 (0x10000e)
#define PCDB_ENC_CELTIC_8859_14_SHRT            (DVB_CELTIC_PRE)    //0x0a
#define PCDB_ENC_WESTERN_EUR_8859_15            (0x10000f)
#define PCDB_ENC_WESTERN_EUR_8859_15_SHRT       (DVB_LATIN9_PRE)    //0x0b
#define PCDB_ENC_BMP_UNICODE_10646_1_SHRT       (DVB_UNICODE_PRE)   //0x11
#define PCDB_ENC_CHINESE_GB_2312_1980           (DVB_GB2312_PRE)    //0x13
#define PCDB_ENC_UTF8                           (DVB_UTF8_PRE)      //0x15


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

PUBFUNC void*	PcDb_mAllOc(XULONG size);
PUBFUNC void	PcDb_fRee (void *mem_addr);
    
PUBFUNC XULONG PCDB_GetByteLen(XCHAR* bytestreamptr, 
                               XULONG maxlength, 
                               XBOOL bIsWideChar);

PUBFUNC XSTATUS PCDB_Utils_CheckWideChar(XULONG lang_code,XBOOL* bIsWideChar);
    
#define PCDB_Malloc(x) PcDb_mAllOc(x)
#define PCDB_Free(x) PcDb_fRee(x)

/*
#define PCDB_Malloc(x) \
    printf("PCDB_Malloc(Tid:%lu,fn:%s,",X_NDS_OS_Get_Task_Handle(),\
                        _XDEBUG_PCDB_FUNC_NAME.funcName);\
    PcDb_mAllOc(x)
#define PCDB_Free(x) \
    printf("PCDB_Free(Tid:%lu,fn:%s,",X_NDS_OS_Get_Task_Handle(),\
                    _XDEBUG_PCDB_FUNC_NAME.funcName);\
    PcDb_fRee(x)
*/
/*DLIST functions*/
PUBFUNC XSTATUS PCDB_ResultList_InitSuite(void);
PUBFUNC XSTATUS PCDB_ResultList_TermSuite(void);
PUBFUNC XSTATUS PCDB_ResultList_Create(PCDB_RESULT_SYSTEM_DLIST* dList);
PUBFUNC XSTATUS PCDB_ResultList_Destroy(PCDB_RESULT_SYSTEM_DLIST* dList);

PUBFUNC XSTATUS PCDB_ResultList_Print(PCDB_RESULT_SYSTEM_DLIST list);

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


/*system String*/
PUBFUNC XSTATUS PCDB_Utils_CreateSystemString(const XUCHAR*         encodedString,
                                              PCDB_STRING_ENCODING  encoding,                                   
                                              PCDB_STRING_LANGUAGE  language,
                                              PCDB_SYSTEM_STRING*   pString,
                                              XULONG                maxlen);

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

XSTATUS PCDB_Utils_GetPropString(XUCHAR*              tempStr,
                                 XULONG               lang_code,
                                 XULONG               prop_num,
                                 PCDB_STRING_DATA*    pStr,
                                 XULONG               string_len,
                                 PCDB_STRING_ENCODING pcdbResultEncoding,
                                 PCDB_STRING_LANGUAGE pcdbResultLang);

PUBFUNC XSTATUS         PCDB_Utils_ConvertStringEncoding(
                                      XUCHAR*               tempStr,
                                      XULONG                lang_code,      
                                      PCDB_STRING_ENCODING  pcdb_out_encod,
                                      XULONG                u32MaxLen,
                                      XULONG*               convStrLen,
                                      XUCHAR**              outStr);
PUBFUNC XSTATUS PCDB_Utils_HandleSpecialChars(XUCHAR** pSearchStr);
PUBFUNC XSTATUS PCDB_Utils_FilterResultString(XUCHAR* pSearchStr, XUCHAR** resultStr);
PUBFUNC XSTATUS PCDB_Utils_StringToLower(XUCHAR* pString);
PUBFUNC XULONG  PCDB_Utils_getServicetypeFromMask(XULONG serviceTypeMask);

PUBFUNC XSTATUS PCDB_Utils_atoi(XUCHAR *str, XULONG* int_val);
/* @brief : the memory for this string(str) will be allocated internally
            should be freed by the caller*/
PUBFUNC XSTATUS PCDB_Utils_itoa( XULONG int_val, XULONG max_len, XUCHAR** str);

PUBFUNC XSTATUS PCDB_Utils_ValidateParamBag(PCDB_SEARCH_PARAM* pPcdbParam);

PUBFUNC XSTATUS PCDB_Utils_CopyParam(PCDB_SEARCH_PARAM** pPcdbParam,
                                     PCDB_SEARCH_PARAM*  pluginParam);
PUBFUNC XSTATUS PCDB_Utils_FreeParam(PCDB_SEARCH_PARAM* pPcdbParam);
PUBFUNC XSTATUS PCDB_Utils_ResultList_Free(PCDB_RESULT_SYSTEM_DLIST resultList);
PUBFUNC XSTATUS PCDB_Utils_GetResultCount(_in_ PCDB_SESSION_TYPE session_type,_in_ XULONG *prepared_statement,_out_ XUSHORT* count);
PUBFUNC XSTATUS PCDB_Utils_GetResultList(_in_ PCDB_SESSION_TYPE session_type,
                                            _in_ PCDB_RESULT_TYPE result_type, 
                                            _in_ XULONG *prepared_statement,
                                            _out_ PCDB_RESULT_SYSTEM_DLIST*  pObject_ids);

#ifdef  XTVSER_FEATURE_SIDELOADING_SUPPORT 

PUBFUNC XSTATUS PCDB_DropTranscodeMapTabl(PCDB_SESSION_HANDLE session_handle);
PUBFUNC XSTATUS PCDB_GetTransProgIds(_in_ const PCDB_SEARCH_SESSION*    pSearchSsn, 
                             _in_ const XPROGRAM_ID         program_id,
                             _in_ XULONG* ctlgDbHndl);
PUBFUNC XSTATUS PCDB_GetSignupTranscodeProfileIDs(_in_ const PCDB_SEARCH_SESSION*  pSearchSsn);

#endif /*XTVSER_FEATURE_SIDELOADING_SUPPORT*/

#ifdef XTVSER_FEATURE_XTAG
XSTATUS PCDB_GetTagHandles(_in_ const PCDB_SEARCH_SESSION*  pSearchSsn, 
                             _in_ const XPROGRAM_ID         program_id,
                             _in_ XULONG* ctlgDbHndl);

#endif

#endif /*_PCDB_UTILS_H_*/

