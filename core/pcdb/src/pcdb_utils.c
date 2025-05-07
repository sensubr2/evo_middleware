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
*  Project Name        : Xcatalog Compact Database
*  Task/Module Name    : PCDB
*  File Name           : pcdb_utils.c
*  Author              : Josie Kokkat
*  Creation Date       : 6 Oct 2011
*
*  Description         : Utility Fnctions for PCDB
*
******************************************************************************/
/* ANSI includes */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <assert.h>
#include <stdint.h>

#include "xdebug_ng.h"
#include "systemutil_ctx.h"
#include "systemutil_dlist.h"
#include "xmalloc.h"
#include "pcdb.h"
#include "pcdb_db.h"
#include "pcdbif.h"
#include "pcdb_client.h"
#include "pcdb_utils.h"
#include "pwrap_ctlg.h"

#include "hditype.h"
#include "hdifront.h"
#include "device.h"
#include "apisvm.h"
#include "locator.h"

XDEBUG_DEFINE_FILE("pcdb_utils.c", PCDB);

/*---------------------------------------------------------------------*\
 *	private variables
\*---------------------------------------------------------------------*/
static XULONG                   malloc_Count = 0;
static SYSTEMUTIL_CTX_Context   gContext;

/*---------------------------------------------------------------------*\
 *	Private Functions
\*---------------------------------------------------------------------*/
PRVFUNC XSTATUS         PCDB_INTL_GetNextWord(XUCHAR ** pInStr);
PRVFUNC void*           PCDB_ResultList_AllocMem(uint32_t size);
PRVFUNC SYSTEM_STATUS   PCDB_ResultList_FreeMem(void* ptr);
PRVFUNC int             PCDB_ResultList_PrintMsg(char* msg);
PRVFUNC int             PCDB_ResultList_PrintErr(char* msg);
PRVFUNC XSTATUS         PCDB_Prv_Get_Param_Type(
                                      PCDB_PARAM_TYPE param_type,
                                      PARAM_TYPE_QUALIFIER* type_qualifier);
PRVFUNC XSTATUS         PCDB_Utils_Prv_Validate_BitField(
                                      PCDB_PARAMETER_BAG_PARAMETER* pParamBag);

PRVFUNC XSTATUS         PCDB_Utils_GetLangAndEncoding(
                                      XULONG lang_code,
                                      PCDB_STRING_ENCODING*  pcdb_encod,
                                      PCDB_STRING_LANGUAGE**  pcdb_lang);

/*---------------------------------------------------------------------*\
 *  PCDB UTILITY Functions
\*---------------------------------------------------------------------*/
PUBFUNC void* PcDb_mAllOc(XULONG  size)
{
    XDEBUG_DEFINE_FUNC(PCDB_Malloc) 
	void*   retptr = NULL;
    retptr = calloc(1, size);
    if(NULL != retptr)  {
        malloc_Count++;
        XDEBUG_LOW_REPORT_3(0u, 
                        "PCDB - MALLOC (%lu), size (%lu  bytes), addr (%lu)", 
                        malloc_Count, 
                        size,
                        (XULONG)retptr);
        //printf("count:%d,sz:%d,addr:0x%x\n", malloc_Count, size, retptr);
    }
    return retptr;
}

PUBFUNC void PcDb_fRee(void* mem_addr)
{
    XDEBUG_DEFINE_FUNC(PCDB_Free) 
	malloc_Count--;
    XDEBUG_LOW_REPORT_2(0u,
                        "PCDB - FREE (%lu), addr (%lu)",
                        malloc_Count,
                        (XULONG)mem_addr);
    //printf("count:%d, addr:0x%x\n", malloc_Count, mem_addr);
    free(mem_addr);
}
PUBFUNC XSTATUS PCDB_Utils_CheckWideChar(XULONG lang_code,XBOOL* bIsWideChar)
{
    XDEBUG_DEFINE_FUNC(PCDB_Utils_CheckWideChar)
        
    XSTATUS retStat = XSTATUS_OK;
        
    PCDB_STRING_LANGUAGE*   pcdb_lang = (PCDB_STRING_LANGUAGE*)SYSTEMLANG_ISO639_NONE;
    PCDB_STRING_ENCODING    pcdb_encod =  SYSTEMSTRING_ENCODING_UNDEF;
    
    retStat= PCDB_Utils_GetLangAndEncoding(lang_code,&pcdb_encod,&pcdb_lang);
    switch(pcdb_encod) {
        case SYSTEMSTRING_ENCODING_ISO_10646_1:
        case SYSTEMSTRING_ENCODING_GB_2312_1980:
            *bIsWideChar = XTRUE;
            break;
        default:
            *bIsWideChar = XFALSE;
            break;
    }
    
    return retStat;
}
PUBFUNC XULONG PCDB_GetByteLen(XCHAR* bytestreamptr, XULONG maxlength,XBOOL bIsWideChar) 
{
    XDEBUG_DEFINE_FUNC(PCDB_GetByteLen)

    XCHAR* char_ptr = NULL;
    XULONG byte_len = 0;

    XERR_CHECK_RAISE((NULL != bytestreamptr),byte_len,0);
    char_ptr = bytestreamptr;
    if(XTRUE == bIsWideChar) { /*need 2 consecutive NULLS to find <EOS>*/
        while(maxlength > byte_len){
            if(*char_ptr == '\0') { /*hit NULL character*/
                if(maxlength > (byte_len +1)) { /*if not last byte*/
                    if(*(char_ptr+1) == '\0') { /*is next byte also NULL*/
                        break; /*2 consecutive NULLs <EOS>*/
                    }
                    else { /*next byte after NULL is not NULL; continue*/
                        char_ptr++; 
                        byte_len++;
                    }
                }
                else {
                    break; /* last byte was NULL <EOS>*/
                }
            }
            else {
                char_ptr++; 
                byte_len++;
            }
        } 
    }
    else {
        while(maxlength > byte_len){
            if(*char_ptr == '\0') { /*hit NULL character*/
                break; /* <EOS>*/
            }
            else { /*not NULL; continue*/
                char_ptr++; 
                byte_len++;
            }
        }
    }
    XDEBUG_EXIT_POINT;
    XDEBUG_HIGH_REPORT_1(0u,"ByteLenght  %u",byte_len);
    return byte_len; 
}

/*-----------Database Utilities------------------*/
#if 0

PUBFUNC XSTATUS PCDB_Dump_DBFile(XUCHAR* in_file)
{
    XSTATUS     status = X_OK;
    BFS_FILE    in_fp = NULL;
    XULONG      buf_size = 64*1024;
    XUCHAR      dump_file[100];
    XUCHAR      *buffer;
    int         fd;
    XULONG      read_bytes = 0;
    XULONG      total_bytes_read = 0;
    
    /*Allocate temp buffer*/
    buffer = PseudoMalloc(buf_size);

    /*Open BFS file*/
    in_fp = BFS_API_Open((char *)in_file, READONLY);

    /*Create Dump filename including path*/
    dump_file = strcat("/NDS/bin/", in_file);

    fd = open(dump_file, O_CREAT | O_WRONLY); 
    if (fd != -1)    {
        do {
            read_bytes = (ULONG)BFS_API_Read(buffer, (int)buf_size, in_fp));
            if(0 != read_bytes) {
                write(fd, buffer, read_bytes);
                total_bytes_read += read_bytes;
            }
        }   while (buf_size == read_bytes)
        
        close(fd);
        BFS_API_Close(in_fp);
        status = X_OK;
    }
    else {
        status = X_ERROR;
    }
	return status;
}
#endif

/*----------------Dlist Functions --------------------------------------*/

/**
 * @brief PCDB_ResultList_InitSuite
 *
 *
 *  @endif
 *
**/
PUBFUNC XSTATUS PCDB_ResultList_InitSuite(void)
{
    XDEBUG_DEFINE_FUNC(PCDB_ResultList_InitSuite) 
    XSTATUS   pcdbStat = X_ERROR;

    XDEBUG_APIENTER_0(0u, "ENTRY: in dlist init suite");

    /* Create SYSTEMUTIL context */
    if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_CTX_ContextCreate(&gContext,
                                                            PCDB_ResultList_AllocMem,
                                                            PCDB_ResultList_FreeMem,
                                                            PCDB_ResultList_PrintMsg,
                                                            PCDB_ResultList_PrintErr))
    {
        if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_DLIST_Init())
        {
            pcdbStat = X_OK;
        }
    }
    XDEBUG_APIEXIT_0(0u, "EXIT");

    return pcdbStat;
}

#ifdef PCDB_EXT_UTILS_SUPPORT
/**
 * @brief PCDB_ResultList_TermSuite
 *
 *
 *  @endif
 *
**/
PUBFUNC XSTATUS PCDB_ResultList_TermSuite(void)
{
    XDEBUG_DEFINE_FUNC(PCDB_ResultList_TermSuite) 
    XSTATUS pcdbStat = X_ERROR;
    XDEBUG_APIENTER_0(0u, "ENTRY");
    if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_DLIST_Term())
    {
        pcdbStat = X_OK;
        SYSTEMUTIL_CTX_ContextDestroy(gContext);
    }

    XDEBUG_APIEXIT_0(0u, "EXIT");
    return pcdbStat;
}
#endif

/**
 * @brief PCDB_ResultList_Create
 *
 *
 *  @endif
 *
 **/
PUBFUNC XSTATUS PCDB_ResultList_Create(PCDB_RESULT_SYSTEM_DLIST*  dList)
{
    XDEBUG_DEFINE_FUNC(PCDB_ResultList_Create) 
    XSTATUS  stat = X_ERROR;

    XDEBUG_APIENTER_0(0u, "ENTRY");
    /* Create list */
    if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_DLIST_Create(
            (SYSTEMUTIL_DLIST_List_t*)dList,gContext, SYSTEMUTIL_DLIST_COUNT_T_MAX))
    {
        stat = X_OK;
    }

    XDEBUG_APIEXIT_0(0u, "EXIT");
    return stat;
}

/**
 * @brief PCDB_ResultList_Destroy
 *
 *
 *  @endif
 *
 **/
PUBFUNC XSTATUS PCDB_ResultList_Destroy(PCDB_RESULT_SYSTEM_DLIST*    dList)
{
    XDEBUG_DEFINE_FUNC(PCDB_ResultList_Destroy) 
    XSTATUS stat = X_ERROR;
    SYSTEM_STATUS smStat = SYSTEMUTIL_STATUS_OK;

    XDEBUG_APIENTER_0(0u, "ENTRY");
    /*check if the nodes are destroyed*/
    if(NULL != SYSTEMUTIL_DLIST_First((SYSTEMUTIL_DLIST_List_t)(*dList)))
    {
        /*free them*/
        smStat = SYSTEMUTIL_DLIST_DestroyNodes((SYSTEMUTIL_DLIST_List_t)(*dList));
        XERR_CHECK_RAISE((SYSTEMUTIL_STATUS_OK == smStat), stat, X_ERROR);
        XDEBUG_LOW_REPORT_0(0u, "in dlist freed");
        stat = X_OK;
    }

    /* Destroy list */
    smStat = SYSTEMUTIL_DLIST_Destroy((SYSTEMUTIL_DLIST_List_t)(*dList));
    XERR_CHECK_RAISE((SYSTEMUTIL_STATUS_OK == smStat), stat, X_ERROR);
    *dList = NULL;
    XDEBUG_LOW_REPORT_0(0u, "in dlist Destroyed");
    stat = X_OK;

    XDEBUG_APIEXIT_0(0u, "EXIT");
    XDEBUG_EXIT_POINT;
    return stat;
}

/**
 * @brief PCDB_ResultList_AppendNode
 *
 **/
PUBFUNC XSTATUS PCDB_ResultList_AppendNode(void* data, PCDB_RESULT_SYSTEM_DLIST dList)
{
    XDEBUG_DEFINE_FUNC(PCDB_ResultList_AppendNode)

    XSTATUS                         pcdbStat = X_OK;
    SYSTEM_STATUS                   smStat = SYSTEMUTIL_STATUS_OK;
    PCDB_RESULT_SYSTEM_DLIST_NODE   lnode;

    XDEBUG_APIENTER_0(0u, "ENTRY");
    smStat  = SYSTEMUTIL_DLIST_NodeCreate((SYSTEMUTIL_DLIST_ListNode_t*)(&lnode),
                                                                    gContext, data);
    XERR_CHECK_RAISE((SYSTEMUTIL_STATUS_OK == smStat), pcdbStat, X_ERROR);

    smStat  = SYSTEMUTIL_DLIST_Append((SYSTEMUTIL_DLIST_List_t)dList, 
                                      (SYSTEMUTIL_DLIST_ListNode_t)lnode);
    XERR_CHECK_RAISE((SYSTEMUTIL_STATUS_OK == smStat), pcdbStat, X_ERROR);

    XDEBUG_APIEXIT_0(0u, "EXIT");
    XDEBUG_EXIT_POINT;
    return pcdbStat;
}

/**
 * @brief PCDB_ResultList_PrependNode
 *
 **/
PUBFUNC XSTATUS PCDB_ResultList_PrependNode(void* data, PCDB_RESULT_SYSTEM_DLIST dList)
{
    XDEBUG_DEFINE_FUNC(PCDB_ResultList_PrependNode)

    XSTATUS                         pcdbStat = X_OK;
    SYSTEM_STATUS                   smStat = SYSTEMUTIL_STATUS_OK;
    PCDB_RESULT_SYSTEM_DLIST_NODE   lnode;

    XDEBUG_APIENTER_0(0u, "ENTRY");
    smStat = SYSTEMUTIL_DLIST_NodeCreate((SYSTEMUTIL_DLIST_ListNode_t*)(&lnode), 
                                                                gContext, data);
    XERR_CHECK_RAISE((SYSTEMUTIL_STATUS_OK == smStat), pcdbStat, X_ERROR);
    
    smStat =  SYSTEMUTIL_DLIST_Prepend((SYSTEMUTIL_DLIST_List_t)dList, 
                                        (SYSTEMUTIL_DLIST_ListNode_t)lnode);
    XERR_CHECK_RAISE((SYSTEMUTIL_STATUS_OK == smStat), pcdbStat, X_ERROR);

    XDEBUG_APIEXIT_0(0u, "EXIT");
    XDEBUG_EXIT_POINT;
    return pcdbStat;
}

/**
 * @brief PCDB_ResultList_InsertBefore
 *
 **/
PUBFUNC XSTATUS PCDB_ResultList_InsertBefore(void* data, 
                                             PCDB_RESULT_SYSTEM_DLIST dList, 
                                             PCDB_RESULT_SYSTEM_DLIST_NODE thisNode)
{
    XDEBUG_DEFINE_FUNC(PCDB_ResultList_InsertBefore)

    XSTATUS                         pcdbStat = X_OK;
    SYSTEM_STATUS                   smStat = SYSTEMUTIL_STATUS_OK;
    PCDB_RESULT_SYSTEM_DLIST_NODE   lnode;

    XDEBUG_APIENTER_0(0u, "ENTRY");

    smStat = SYSTEMUTIL_DLIST_NodeCreate((SYSTEMUTIL_DLIST_ListNode_t*)(&lnode), gContext, data);
    XERR_CHECK_RAISE((SYSTEMUTIL_STATUS_OK == smStat), pcdbStat, X_ERROR);

    smStat = SYSTEMUTIL_DLIST_InsertBefore((SYSTEMUTIL_DLIST_List_t)dList, 
                                            (SYSTEMUTIL_DLIST_ListNode_t)lnode, 
                                            (SYSTEMUTIL_DLIST_ListNode_t)thisNode);
    XERR_CHECK_RAISE((SYSTEMUTIL_STATUS_OK == smStat), pcdbStat, X_ERROR);

    XDEBUG_APIEXIT_0(0u, "EXIT");
    XDEBUG_EXIT_POINT;
    return pcdbStat;
}
#ifdef PCDB_EXT_UTILS_SUPPORT
/**
 * @brief PCDB_ResultList_InsertAfter
 *
 **/
PUBFUNC XSTATUS PCDB_ResultList_InsertAfter(void* data, 
											PCDB_RESULT_SYSTEM_DLIST dList, 
											PCDB_RESULT_SYSTEM_DLIST_NODE thisNode)
{
    XDEBUG_DEFINE_FUNC(PCDB_ResultList_InsertAfter)

    XSTATUS                         pcdbStat  = X_OK;
    SYSTEM_STATUS                   smStat = SYSTEMUTIL_STATUS_OK;
    PCDB_RESULT_SYSTEM_DLIST_NODE   lnode;

    XDEBUG_APIENTER_0(0u, "ENTRY");

    smStat =    SYSTEMUTIL_DLIST_NodeCreate(&lnode, gContext, data);
    XERR_CHECK_RAISE((SYSTEMUTIL_STATUS_OK == smStat), pcdbStat , X_ERROR);
    
    smStat = SYSTEMUTIL_DLIST_InsertAfter((SYSTEMUTIL_DLIST_List_t)dList, 
                                            (SYSTEMUTIL_DLIST_ListNode_t)lnode, 
                                            (SYSTEMUTIL_DLIST_ListNode_t)thisNode);
    XERR_CHECK_RAISE((SYSTEMUTIL_STATUS_OK == smStat), pcdbStat , X_ERROR);

    XDEBUG_APIEXIT_0(0u, "EXIT");
    XDEBUG_EXIT_POINT;
    return pcdbStat;
}
#endif

/**
 * @PCDB_ResultList_RemoveNode
 *
 *
 **/
PUBFUNC XSTATUS PCDB_ResultList_RemoveNode(PCDB_RESULT_SYSTEM_DLIST_NODE lnode,
                                           PCDB_RESULT_SYSTEM_DLIST dList)
{
    XDEBUG_DEFINE_FUNC(PCDB_ResultList_RemoveNode) 

    XSTATUS         pcdbStat = X_OK;
    SYSTEM_STATUS   smStat = SYSTEMUTIL_STATUS_OK;

    XDEBUG_APIENTER_0(0u, "ENTRY");

    smStat = SYSTEMUTIL_DLIST_Remove((SYSTEMUTIL_DLIST_List_t)dList, 
                                     (SYSTEMUTIL_DLIST_ListNode_t)lnode);
    XERR_CHECK_RAISE((SYSTEMUTIL_STATUS_OK == smStat), pcdbStat, X_ERROR);
    
    smStat = SYSTEMUTIL_DLIST_NodeDestroy((SYSTEMUTIL_DLIST_ListNode_t)lnode);
    XERR_CHECK_RAISE((SYSTEMUTIL_STATUS_OK == smStat), pcdbStat, X_ERROR);

    XDEBUG_APIEXIT_0(0u, "EXIT");
    XDEBUG_EXIT_POINT;
    return pcdbStat;
}

#if 0

/**
 * @PCDB_Resultlist_Print
 only for debugging purposes
 *
 *
 **/
XSTATUS PCDB_ResultList_Print(PCDB_RESULT_SYSTEM_DLIST list)
{
    XDEBUG_DEFINE_FUNC(PCDB_ResultList_Print) 

    SYSTEM_STATUS   smStat = SYSTEMUTIL_STATUS_OK;
    XSTATUS         pcdbStat = X_OK;
    SYSTEMUTIL_DLIST_Count_t count =0;
	PCDB_RESULT_SYSTEM_DLIST_NODE	 node = NULL;
	PCDB_SEARCH_RESULT*              nodeData;

    node = PCDB_ResultList_FirstNode(list);
    while(node != NULL)     
    {
        /*Loop untill the the current result's series id 
          matches the series id of the node in the list*/
        nodeData = (PCDB_SEARCH_RESULT*) PCDB_ResultList_NodeGet(node); 
        printf("PID(%lu),Stim(%lu),GroupID(%lu)\n",	
            nodeData->programId, nodeData->startTime, nodeData->groupId);
        node = PCDB_ResultList_NextNode(list, node);
    }
    return pcdbStat;
}
#endif

/**
 * @PCDB_Resultlist_Count
 *
 *
 **/
XSTATUS PCDB_ResultList_Count(PCDB_RESULT_SYSTEM_DLIST list,
                              XULONG*         count)
{
    XDEBUG_DEFINE_FUNC(PCDB_ResultList_Count) 

    SYSTEM_STATUS   smStat = SYSTEMUTIL_STATUS_OK;
    XSTATUS         pcdbStat = XSTATUS_OK;

    XDEBUG_APIENTER_0(0u, "ENTRY");

    smStat = SYSTEMUTIL_DLIST_Count((SYSTEMUTIL_DLIST_List_t)list, count);
    XERR_CHECK_RAISE((SYSTEMUTIL_STATUS_OK == smStat), pcdbStat, X_ERROR);
    XDEBUG_LOW_REPORT_1(0u, "PCDB result list count retrieved : %lu", *count);

    XDEBUG_APIEXIT_0(0u, "EXIT");
    XDEBUG_EXIT_POINT;
    return pcdbStat;
}
#ifdef PCDB_EXT_UTILS_SUPPORT
/**
 * @brief PCDB_ResultList_PrevNode
 *
 **/
PCDB_RESULT_SYSTEM_DLIST_NODE PCDB_ResultList_PrevNode(PCDB_RESULT_SYSTEM_DLIST dList,
                                         PCDB_RESULT_SYSTEM_DLIST_NODE lnode)
{
    return SYSTEMUTIL_DLIST_Prev((SYSTEMUTIL_DLIST_List_t)dList, 
                                    (SYSTEMUTIL_DLIST_ListNode_t)lnode);
}
#endif

/**
 * @brief PCDB_ResultList_NextNode
 *
 **/
PCDB_RESULT_SYSTEM_DLIST_NODE PCDB_ResultList_NextNode(PCDB_RESULT_SYSTEM_DLIST dList,
                                         PCDB_RESULT_SYSTEM_DLIST_NODE lnode)
{
    return SYSTEMUTIL_DLIST_Next((SYSTEMUTIL_DLIST_List_t)dList, 
                                    (SYSTEMUTIL_DLIST_ListNode_t)lnode);
}

/**
 * @brief PCDB_ResultList_FirstNode
 *
 **/
PCDB_RESULT_SYSTEM_DLIST_NODE PCDB_ResultList_FirstNode(PCDB_RESULT_SYSTEM_DLIST dList)
{
    return SYSTEMUTIL_DLIST_First((SYSTEMUTIL_DLIST_List_t)dList);
}

/**
 * @brief PCDB_ResultList_LastNode
 *
 **/
PCDB_RESULT_SYSTEM_DLIST_NODE PCDB_ResultList_LastNode(PCDB_RESULT_SYSTEM_DLIST dList)
{
    return SYSTEMUTIL_DLIST_Last((SYSTEMUTIL_DLIST_List_t)dList);
}

/**
 * @brief PCDB_ResultList_NodeGet
 *
 **/
void* PCDB_ResultList_NodeGet(PCDB_RESULT_SYSTEM_DLIST_NODE lnode)
{
    return SYSTEMUTIL_DLIST_NodeGet((SYSTEMUTIL_DLIST_ListNode_t)lnode);
}

/**
 * @PCDB_Result_FreeSsnRsltList
 *
 *
 **/
PUBFUNC XSTATUS PCDB_Utils_ResultList_Free(PCDB_RESULT_SYSTEM_DLIST resultList)
{
    XDEBUG_DEFINE_FUNC(PCDB_Utils_ResultList_Free) 

    XSTATUS                     status = X_OK;
    void*                       nodeData = NULL;
    SYSTEMUTIL_DLIST_ListNode_t node = NULL;
    SYSTEM_STATUS               sysStat = SYSTEMUTIL_STATUS_FAILED;
    XUSHORT                     itr;
    SYSTEMUTIL_DLIST_Count_t    resultCount = 0;

    XDEBUG_APIENTER_0(0u, "ENTRY");
    if(resultList != NULL)
    {
        sysStat = SYSTEMUTIL_DLIST_Count((SYSTEMUTIL_DLIST_List_t)resultList, &resultCount);
        XERR_CHECK_RAISE((SYSTEMUTIL_STATUS_OK == sysStat), status, X_ERROR);
        for(itr = 0; itr < resultCount; itr++)
        {
            sysStat = SYSTEMUTIL_DLIST_RemoveFirst((SYSTEMUTIL_DLIST_List_t)resultList, &node);
            XERR_CHECK_RAISE((SYSTEMUTIL_STATUS_OK == sysStat), status, X_ERROR);
            nodeData = SYSTEMUTIL_DLIST_NodeGet(node);
            if(nodeData != NULL)
            {
                PCDB_Free(nodeData);
                nodeData = NULL;
            }
            sysStat = SYSTEMUTIL_DLIST_NodeDestroy(node);
            XERR_CHECK_RAISE((SYSTEMUTIL_STATUS_OK == sysStat), status, X_ERROR);
            node = NULL;
        }
    }
    status = PCDB_ResultList_Destroy(&resultList);
    XERR_GO(status == XSTATUS_OK);        
    resultList = NULL;

    XDEBUG_APIEXIT_0(0u, "EXIT");
    XDEBUG_EXIT_POINT;
    return status;
}



/******************* String Utility Functions **************/

/**
 * @brief PCDB_Utils_CreateSystemString
 *
 **/
PUBFUNC XSTATUS PCDB_Utils_CreateSystemString(const XUCHAR*           encodedString,
                                              PCDB_STRING_ENCODING    encoding,
                                              PCDB_STRING_LANGUAGE    language,
                                              PCDB_SYSTEM_STRING*     pString,
                                              XULONG                  maxlen)
{
    XDEBUG_DEFINE_FUNC(PCDB_Utils_CreateSystemString) 

    XSTATUS             pcdbRet = X_OK;
    XULONG              byteLength = 0;
    SYSTEM_STATUS       stat;
    XBOOL               bIsWideChar = XFALSE;
    XDEBUG_APIENTER_0(0u, "ENTRY");

    if(NULL == encodedString)
    {
        XDEBUG_LOW_REPORT_0(0u, "PCDB_Utils_CreateSystemString called with NULL STRING");
        pString = NULL;
    }
    else
    {
        switch(encoding) {
            case SYSTEMSTRING_ENCODING_ISO_10646_1:
            case SYSTEMSTRING_ENCODING_GB_2312_1980:
                bIsWideChar = XTRUE;
                break;
            default:
                bIsWideChar = XFALSE;
                break;
        }
        byteLength = PCDB_GetByteLen((XCHAR*)encodedString, maxlen, bIsWideChar);

        XDEBUG_LOW_REPORT_4(0u, "PCDB_Utils_CreateSystemString [%s(length%lu)] encoding %d, language %u",
                        encodedString, byteLength,language, encoding);
        
        stat = SYSTEMSTRING_CreateLong(encodedString,
                                   (uint16_t)byteLength,        /*downcast No Probs*/
                                   (SYSTEMSTRING_Encoding) encoding,
                                   (SYSTEMLANG_ISO639) language,
                                   XTRUE,
                                   pString);
        XDEBUG_LOW_REPORT_1(0u,"SYSTEMSTRING_Create returned 0x%x",stat);
        XERR_CHECK_RAISE((SYSTEMSTRING_STATUS_OK == stat), pcdbRet, X_ERROR);
    }

    XDEBUG_APIEXIT_0(0u, "EXIT");
    XDEBUG_EXIT_POINT;
    return pcdbRet;
}

#ifdef PCDB_EXT_UTILS_SUPPORT
PUBFUNC XSTATUS PCDB_Utils_CloneSystemString(PCDB_SYSTEM_STRING      srcString,
                                             PCDB_SYSTEM_STRING*     pDestString)
{
    XDEBUG_DEFINE_FUNC(PCDB_Utils_CloneSystemString) 
        
    XSTATUS                 pcdbRet = X_OK;
    SYSTEM_STATUS           stat = SYSTEMSTRING_STATUS_FAILED;
    XDEBUG_APIENTER_0(0u, "ENTRY");
    stat = SYSTEMSTRING_Clone(srcString, pDestString);
    XERR_CHECK_RAISE((SYSTEMSTRING_STATUS_OK == stat), pcdbRet, X_ERROR);

    XDEBUG_APIEXIT_0(0u, "EXIT");
    XDEBUG_EXIT_POINT;
    return pcdbRet;
}
#endif

/**
 * @brief PCDB_Utils_DestroySystemString
 *
 **/
PUBFUNC XSTATUS PCDB_Utils_DestroySystemString(PCDB_SYSTEM_STRING*     pString)
{
    XDEBUG_DEFINE_FUNC(PCDB_Utils_DestroySystemString) 

    XSTATUS         pcdbRet = X_OK;
    SYSTEM_STATUS   stat = SYSTEMSTRING_STATUS_FAILED;

    XDEBUG_APIENTER_0(0u, "ENTRY");
    stat = SYSTEMSTRING_Destroy(*pString);
    *pString = NULL;
    XERR_CHECK_RAISE((SYSTEMSTRING_STATUS_OK == stat), pcdbRet, X_ERROR);

    XDEBUG_APIEXIT_0(0u, "EXIT");
    XDEBUG_EXIT_POINT;
    return pcdbRet;

}

/**
 * @brief PCDB_Utils_GetSystemString
 *
 **/
PUBFUNC XSTATUS PCDB_Utils_GetSystemString(PCDB_SYSTEM_STRING      sm_string,
                                           PCDB_STRING_ENCODING*   encoding,
                                           PCDB_STRING_LANGUAGE*   language,
                                           XULONG                  u32MaxLength,
                                           XUCHAR **               buffer)
{
    XDEBUG_DEFINE_FUNC(PCDB_Utils_GetSystemString) 
        
    XSTATUS         pcdbRet = X_ERROR;
    uint32_t        u32Length = 0;
    SYSTEM_STATUS   stat;
    XDEBUG_APIENTER_0(0u, "ENTRY");

    *buffer = NULL;

    stat = SYSTEMSTRING_GetEncoding(sm_string, (SYSTEMSTRING_Encoding*) encoding);
    XERR_CHECK_RAISE((SYSTEMSTRING_STATUS_OK == stat), pcdbRet, X_ERROR);

    stat = SYSTEMSTRING_GetLanguage(sm_string, (SYSTEMLANG_ISO639*) language);
    XERR_CHECK_RAISE((SYSTEMSTRING_STATUS_OK == stat), pcdbRet, X_ERROR);

    stat = SYSTEMSTRING_GetByteLength(sm_string, *encoding, &u32Length);
    XERR_CHECK_RAISE((SYSTEMSTRING_STATUS_OK == stat), pcdbRet, X_ERROR);

    if(0 != u32Length)
    {
        *buffer = (XUCHAR*) PCDB_Malloc(u32Length + 1);
    }

    XJMP_GO(NULL != *buffer);

    stat = SYSTEMSTRING_GetBytes(sm_string, *encoding, u32MaxLength, &u32Length, *buffer);
    XERR_CHECK_RAISE((SYSTEMSTRING_STATUS_OK == stat), pcdbRet, X_ERROR);

    *(*buffer + u32Length) = '\0';
    XDEBUG_LOW_REPORT_1(0u, "SYSTEM string retrieved buffer is %s", *buffer);
    pcdbRet = X_OK;

    XDEBUG_EXIT_POINT;
    if((X_ERROR == pcdbRet) && (NULL != *buffer))
    {
        PCDB_Free(*buffer);
        *buffer = NULL;
    }

    XDEBUG_APIEXIT_0(0u, "EXIT");
    return pcdbRet;
}


/**
 * Function Name : PCDB_Utils_GetString
 * @brief        : This internal function Gets the string in the PCDB STRING format
 *                 and gives the plain string, result encoding and languate types.
 *                 The String Will be terminated at 63 characters
 **/
PUBFUNC XSTATUS PCDB_Utils_GetString(PCDB_STRING_DATA*         pInString,
                                     XUCHAR**                  pString, 
                                     PCDB_STRING_ENCODING*     resultCharEncoding,
                                     PCDB_STRING_LANGUAGE*     resultLang,
                                     XBOOL*                    bIsDefaultEncoding)       
{
    XDEBUG_DEFINE_FUNC(PCDB_Utils_GetString) 
        
    XSTATUS             pcdbStat = X_OK;
    XULONG              pcdbStrLen = 0;
    XDEBUG_APIENTER_1(0u,"ENTRY: string data %lu",(XULONG)pInString);
    
    if((PCDB_STRING_TYPE_SYSTEM_STRING == pInString->string_type) &&  
       (SYSTEMSTRING_NULL_HANDLE != pInString->string.system_string))
    {
        /*if yes, get the string from the system string and destroy the system string*/
        /*Get the langauage and Encoding for result strings fron the input string*/
        pcdbStat = PCDB_Utils_GetSystemString(pInString->string.system_string,
                                        resultCharEncoding,
                                        resultLang,
                                        PCDB_MAX_SEARCH_STRING_LENGTH,
                                        pString);
        XERR_GO(X_OK == pcdbStat);
        *bIsDefaultEncoding = XFALSE;

    }
    else if((PCDB_STRING_TYPE_PLAIN_STRING == pInString->string_type) &&  
            (NULL != pInString->string.plain_string.pString) && (NULL != pString))
    {
#ifdef XTVSER_FEATURE_XTAG
		if('\0' != *(pInString->string.plain_string.pString))
		{
#endif
        XDEBUG_LOW_REPORT_0(0u, "Search_Plugin call: Allocating mem for Plain Search String");
        pcdbStrLen = MIN(PCDB_MAX_SEARCH_STRING_LENGTH, 
                        pInString->string.plain_string.string_len + 1);
        *pString = (XUCHAR*)PCDB_Malloc(pcdbStrLen);
        XERR_CHECK_RAISE((NULL != *pString), pcdbStat, X_ERROR);
        memcpy(*pString, pInString->string.plain_string.pString, pcdbStrLen);
#ifdef XTVSER_FEATURE_XTAG
    }
#endif
    }

    XDEBUG_EXIT_POINT;
    if((X_OK != pcdbStat) && (NULL != *pString))
    {
        PCDB_Free(*pString);
        *pString = NULL;
    }
    else
    {
        XDEBUG_APIEXIT_0(0u, "success");
    }
    XDEBUG_APIEXIT_0(0u, "EXIT");
    return pcdbStat;

}

/**
 * @brief PCDB_Utils_HandleSpecialChars
 *     converts the language code in the DVB string to the  
 *     corresponding systeMSTRING language and encoding
 **/
PRVFUNC XSTATUS PCDB_Utils_GetLangAndEncoding(XULONG lang_code,
                                              PCDB_STRING_ENCODING*  pcdb_encod,
                                              PCDB_STRING_LANGUAGE** pcdb_lang)
{
    XDEBUG_DEFINE_FUNC(PCDB_Utils_GetLangAndEncoding)
    XSTATUS      pcdbStat = XSTATUS_OK;
    XDEBUG_APIENTER_1(0u,"lang code = 0x%x",lang_code);
    switch(lang_code)   {
        case PCDB_ENC_ENGLISH_6937_DVB:
            *pcdb_lang = (PCDB_STRING_LANGUAGE*)SYSTEMLANG_ISO639_ENGLISH;
            *pcdb_encod = SYSTEMSTRING_ENCODING_ISO_6937_DVB;
            break;
        case PCDB_ENC_LATIN_8859_1:
            *pcdb_lang = (PCDB_STRING_LANGUAGE*)SYSTEMLANG_ISO639_ENGLISH;
            *pcdb_encod = SYSTEMSTRING_ENCODING_ISO_8859_1;
            break;
        case PCDB_ENC_LATIN_8859_2:
            *pcdb_lang = (PCDB_STRING_LANGUAGE*)SYSTEMLANG_ISO639_ENGLISH;
            *pcdb_encod = SYSTEMSTRING_ENCODING_ISO_8859_2;
            break;
        case PCDB_ENC_LATIN_8859_3:
            *pcdb_lang = (PCDB_STRING_LANGUAGE*)SYSTEMLANG_ISO639_ENGLISH;
            *pcdb_encod = SYSTEMSTRING_ENCODING_ISO_8859_3;
            break;
        case PCDB_ENC_LATIN_8859_4:
            *pcdb_lang = (PCDB_STRING_LANGUAGE*)SYSTEMLANG_ISO639_ENGLISH;
            *pcdb_encod = SYSTEMSTRING_ENCODING_ISO_8859_4;
            break;
        case PCDB_ENC_RUSSIAN_CYRILIC_8859_5:
        case PCDB_ENC_RUSSIAN_CYRILIC_8859_5_SHRT:
            *pcdb_lang = (PCDB_STRING_LANGUAGE*)SYSTEMLANG_ISO639_RUSSIAN;
            *pcdb_encod = SYSTEMSTRING_ENCODING_ISO_8859_5;
            break;
        case PCDB_ENC_ARABIC_8859_6:
        case PCDB_ENC_ARABIC_8859_6_SHRT:         
            *pcdb_lang = (PCDB_STRING_LANGUAGE*)SYSTEMLANG_ISO639_NONE; /*arabic*/
            *pcdb_encod = SYSTEMSTRING_ENCODING_ISO_8859_6;
            break;
        case PCDB_ENC_GREEK_8859_7:
        case PCDB_ENC_GREEK_8859_7_SHRT:
            *pcdb_lang = (PCDB_STRING_LANGUAGE*)SYSTEMLANG_ISO639_NONE;/*greek*/
            *pcdb_encod = SYSTEMSTRING_ENCODING_ISO_8859_7;
            break;
        case PCDB_ENC_HEBREW_8859_8:
        case PCDB_ENC_HEBREW_8859_8_SHRT:         
            *pcdb_lang = (PCDB_STRING_LANGUAGE*)SYSTEMLANG_ISO639_HEBREW;
            *pcdb_encod = SYSTEMSTRING_ENCODING_ISO_8859_8;
            break;
        case PCDB_ENC_LATIN_8859_9:
        case PCDB_ENC_LATIN_8859_9_SHRT:
            *pcdb_lang = (PCDB_STRING_LANGUAGE*)SYSTEMLANG_ISO639_ENGLISH;
            *pcdb_encod = SYSTEMSTRING_ENCODING_ISO_8859_9;
            break;
        case PCDB_ENC_LATIN_8859_10:
        case PCDB_ENC_LATIN_8859_10_SHRT:         
            *pcdb_lang = (PCDB_STRING_LANGUAGE*)SYSTEMLANG_ISO639_ENGLISH;
            *pcdb_encod = SYSTEMSTRING_ENCODING_ISO_8859_10;
            break;
        case PCDB_ENC_THAI_8859_11:
        case PCDB_ENC_THAI_8859_11_SHRT:
            *pcdb_lang = (PCDB_STRING_LANGUAGE*)SYSTEMLANG_ISO639_NONE; /*thai*/
            *pcdb_encod = SYSTEMSTRING_ENCODING_ISO_8859_11;
            break;
        case PCDB_ENC_BALTIC_8859_13:
        case PCDB_ENC_BALTIC_8859_13_SHRT:       
            *pcdb_lang = (PCDB_STRING_LANGUAGE*)SYSTEMLANG_ISO639_NONE; /*baltic*/
            *pcdb_encod = SYSTEMSTRING_ENCODING_ISO_8859_13;
            break;
        case PCDB_ENC_CELTIC_8859_14:
        case PCDB_ENC_CELTIC_8859_14_SHRT:       
            *pcdb_lang = (PCDB_STRING_LANGUAGE*)SYSTEMLANG_ISO639_NONE; /*celtic*/
            *pcdb_encod = SYSTEMSTRING_ENCODING_ISO_8859_14;
            break;
        case PCDB_ENC_WESTERN_EUR_8859_15:
        case PCDB_ENC_WESTERN_EUR_8859_15_SHRT:
            *pcdb_lang = (PCDB_STRING_LANGUAGE*)SYSTEMLANG_ISO639_NONE; /*Western European*/
            *pcdb_encod = SYSTEMSTRING_ENCODING_ISO_8859_15;
            break;
        case PCDB_ENC_BMP_UNICODE_10646_1_SHRT:   
            *pcdb_lang = (PCDB_STRING_LANGUAGE*)SYSTEMLANG_ISO639_NONE; /*BMP(Unicode)*/
            *pcdb_encod = SYSTEMSTRING_ENCODING_ISO_10646_1;
            break;
        case PCDB_ENC_CHINESE_GB_2312_1980:  
            *pcdb_lang = (PCDB_STRING_LANGUAGE*)SYSTEMLANG_ISO639_NONE; /*Chinese*/
            *pcdb_encod = SYSTEMSTRING_ENCODING_GB_2312_1980;
            break;
        case PCDB_ENC_UTF8:         
            *pcdb_lang = (PCDB_STRING_LANGUAGE*)SYSTEMLANG_ISO639_NONE; /*UTF-8*/
            *pcdb_encod = SYSTEMSTRING_ENCODING_UTF8;
            break;
        default:
            pcdbStat = XSTATUS_ERROR;
            break;
    }

    if(XSTATUS_OK != pcdbStat)
    {
        XDEBUG_APIEXIT_0(0u, "Lanaguage not found");
    }
    else
    {
        XDEBUG_APIEXIT_2(0u, "success: Language 0x0%x, Encoding %u",
                            **pcdb_lang,
                            *pcdb_encod);
    }
    return pcdbStat;
}

PUBFUNC XSTATUS PCDB_Utils_ConvertStringEncoding(XUCHAR*               tempStr,
                                                 XULONG                lang_code,      
                                                 PCDB_STRING_ENCODING  pcdb_out_encod,
                                                 XULONG                u32MaxLen,
                                                 XULONG*               convStrLen,
                                                 XUCHAR**              outStr) 
{
    XDEBUG_DEFINE_FUNC(PCDB_Utils_ConvertStringEncoding)
    SYSTEM_STATUS           stat = XSTATUS_OK;
    XSTATUS                 pcdbStat = XSTATUS_OK;
    XULONG                  fetch_length = 0;
    XULONG                  u32Length = 0;
    PCDB_STRING_LANGUAGE*   pPcdb_lang = (PCDB_STRING_LANGUAGE*)SYSTEMLANG_ISO639_NONE;
    PCDB_STRING_ENCODING    pcdb_encod =  SYSTEMSTRING_ENCODING_UNDEF;
    PCDB_SYSTEM_STRING      pcdb_sysstr = SYSTEMSTRING_NULL_HANDLE; 
    XBOOL                   bIsWideChar = XFALSE;

    PCDB_Utils_CheckWideChar(lang_code,&bIsWideChar);

    if(XFALSE == bIsWideChar)
    {
        XERR_CHECK_RAISE((*tempStr != '\0'),pcdbStat,XSTATUS_ERROR);    
    }
    else
    {
        XERR_CHECK_RAISE(((*tempStr != '\0') || ((*tempStr +1) != '\0')),pcdbStat,XSTATUS_ERROR);    
    }    

    pcdbStat = PCDB_Utils_GetLangAndEncoding(lang_code, &pcdb_encod, &pPcdb_lang);
    if(pcdbStat == XSTATUS_OK)    {
        pcdbStat = PCDB_Utils_CreateSystemString(
                        tempStr, pcdb_encod,*pPcdb_lang, &pcdb_sysstr,u32MaxLen);
    }

    if(pcdbStat == XSTATUS_OK)  {
        
        stat = SYSTEMSTRING_GetByteLength(pcdb_sysstr, pcdb_out_encod, &u32Length);
        XERR_CHECK_RAISE((SYSTEMSTRING_STATUS_OK == stat), pcdbStat, X_ERROR);

        XDEBUG_LOW_REPORT_1(0u, "DVB string max length %lu", u32MaxLen);
        if(0 != u32Length)
        {
            *outStr = (XUCHAR*) PCDB_Malloc(u32Length+1);
        }
        XJMP_GO(NULL != *outStr);
        
        stat = SYSTEMSTRING_GetBytes(pcdb_sysstr, pcdb_out_encod, 
                            u32Length, &fetch_length, *outStr);
        XERR_CHECK_RAISE((SYSTEMSTRING_STATUS_OK == stat), pcdbStat, X_ERROR);
        
        *(*outStr + fetch_length) = '\0';
        XDEBUG_LOW_REPORT_2(0u, "Converted string(Length = %lu) retrieved buffer is %s", 
                            *convStrLen, *outStr);
        pcdbStat = XSTATUS_OK;
    }

    XDEBUG_EXIT_POINT;
    if(XSTATUS_OK != pcdbStat)    {
        XDEBUG_APIEXIT_0(0u, "Lanaguage not found");
    }
    else    {
        XDEBUG_APIEXIT_0(0u, "success");
        *convStrLen = fetch_length;
    }
    if(SYSTEMSTRING_NULL_HANDLE != pcdb_sysstr){
        PCDB_Utils_DestroySystemString(&pcdb_sysstr);
    }
    return pcdbStat;
}
PUBFUNC XSTATUS PCDB_Utils_GetPropString(XUCHAR*             tempStr,
                                        XULONG               lang_code,
                                        XULONG               prop_num,
                                        PCDB_STRING_DATA*    pStr,
                                        XULONG               string_len,
                                        PCDB_STRING_ENCODING pcdbResultEncoding,
                                        PCDB_STRING_LANGUAGE pcdbResultLang)
{
    XDEBUG_DEFINE_FUNC(PCDB_Utils_GetPropString)

    XULONG      ret_length = 0;
    XUCHAR*     pUTF8_String = NULL;
    XSTATUS     retstat = XSTATUS_ERROR;
    
    if(NULL != tempStr){
        switch(prop_num)
        {
            case E_PCDB_PROP_EVENT_NAME:
            case E_PCDB_PROP_EXT_EVENT_DESCR:
            case E_PCDB_PROP_SUGGESSION_STRING:                
#ifdef XTVSER_FEATURE_XTAG
            case E_PCDB_PROP_USER_TAG_NAME:
#endif
            XDEBUG_LOW_REPORT_1(0u,"using event lang code = 0x%x", lang_code);
                break;
            default:
			lang_code = 0;
            if((0x01 <= *tempStr) && (0x1F >= *tempStr))
            {
                /*See if it is a language code, cut and save it sm where*/
                if(0x10 == *tempStr)  {
                    lang_code |= *tempStr;
                    lang_code <<= 8;
                    tempStr++;
                    lang_code |= *tempStr;
                    lang_code <<= 8;
                    tempStr++;
                }
                lang_code |= *tempStr;
                tempStr++;                
            }
            XDEBUG_LOW_REPORT_1(0u,"using string lang code = 0x%x",lang_code);
                break;
        }
        
        if(PCDB_STRING_TYPE_SYSTEM_STRING != pStr->string_type)
            {
            string_len = MIN(pStr->string.plain_string.string_len, string_len);
        }

        if(pStr->string_type == PCDB_STRING_TYPE_DVB_STRING)  {
            memcpy(pStr->string.plain_string.pString, tempStr, string_len + 1);
            pStr->string.plain_string.string_len = string_len;
            retstat = XSTATUS_OK;
        }   
        else {
            XDEBUG_LOW_REPORT_1(0u, "plain string max length %lu", string_len);
            retstat = PCDB_Utils_ConvertStringEncoding(
                tempStr,
                lang_code,
                pcdbResultEncoding,
                string_len,
                &ret_length,
                &pUTF8_String);
            if((retstat == XSTATUS_OK) && (NULL != pUTF8_String))  {
                XDEBUG_LOW_REPORT_1(0u, "Converted string length %lu",ret_length);
				if(PCDB_STRING_TYPE_SYSTEM_STRING == pStr->string_type)
                {
                    retstat = PCDB_Utils_CreateSystemString(
                                    pUTF8_String, pcdbResultEncoding, 
                                    pcdbResultLang, &pStr->string.system_string,
                                    ret_length);
                }
                else if(PCDB_STRING_TYPE_PLAIN_STRING == pStr->string_type) {
				/*Fix for string length issue Tatasky- HIndi string(unicode)*/
                    if(ret_length>string_len) {
                        if(ret_length < pStr->string.plain_string.string_len) {
                            string_len = ret_length;
                        }
                        else {
                            string_len = pStr->string.plain_string.string_len;
                        }
                    }
                    memcpy(pStr->string.plain_string.pString, 
                           pUTF8_String, string_len);
                    pStr->string.plain_string.string_len = string_len;
                }
            }
            else {
                XDEBUG_LOW_REPORT_1(0u, "String conversion failed Prop %u",prop_num);
                retstat = XSTATUS_ERROR;
            }
        }
    }
    else {
        XDEBUG_LOW_REPORT_0(0u,"invalid params");
    }
   
   if(NULL != pUTF8_String)    {
       PCDB_Free(pUTF8_String);
   }
   return retstat;
}


/**
 * @brief PCDB_Utils_HandleSpecialChars
 *     Handles the special characters recognised by the sqlite 
 *     and generates the string with the escape characters inserted 
 **/
PUBFUNC XSTATUS PCDB_Utils_HandleSpecialChars(XUCHAR **    pSearchStr)
{
    XDEBUG_DEFINE_FUNC(PCDB_Utils_HandleSpecialChars) 
        
    XUSHORT   destStrLen = 0;
    XUCHAR    tempInputString[512] = { 0 };
    XUCHAR*   src = *pSearchStr;
    XUCHAR*   dest = tempInputString;
    XSTATUS   pcdbStat = X_OK;
    XBOOL     bIsSpecialCharPresent = XFALSE;

    XDEBUG_APIENTER_0(0u, "ENTRY");

    /* Handling input string for Escaping sqlite special characters to use with GLOB
		keyword and esacaping double quote also with in input string */
    if(src != NULL)
    {
        for(; *src != '\0'; src++)
        {
            switch(*src)
            {
                case '*':
                case '?':
                case '[':
                    *(dest + destStrLen) = '[';
                    *(dest + destStrLen + 1) = *src;
                    *(dest + destStrLen + 2) = ']';
                    destStrLen += 3;
                    bIsSpecialCharPresent = XTRUE;
                    break;

                case '"':
                    *(dest + destStrLen) = *src;
                    *(dest + destStrLen + 1) = '"';
                    destStrLen += 2;
                    bIsSpecialCharPresent = XTRUE;
                    break;

                default:
                    *(dest + destStrLen) = *src;
                    destStrLen++;
                    break;
            }
        }
        *(dest + destStrLen) = '\0';
    }

    if(XTRUE == bIsSpecialCharPresent)
    {
        if(*pSearchStr != NULL)
        {
            PCDB_Free(*pSearchStr);
        }

        /*allocate memory for dest string including delimiter*/
        *pSearchStr = (XUCHAR*) PCDB_Malloc(destStrLen + 1);
        XERR_CHECK_RAISE((NULL != *pSearchStr), pcdbStat, X_ERROR);
        strncpy((char*)*pSearchStr, (const char*)tempInputString, destStrLen);
    }

    XDEBUG_APIEXIT_0(0u, "EXIT");
    XDEBUG_EXIT_POINT;

    return pcdbStat;
}

/***************************************************************************************************/

/** Func Name     :PCDB_FilterResultString
	Params        :pSearchStr - the user input search string(IN)
                   resultStr  - the result string retrieved from database(IN/OUT)
	@brief        :The result string will be pointing to the start of match with 'pSearchStr'
                   If it is a partial match from the begining of 'resultStr', pointer wont be altered
*/
PUBFUNC XSTATUS PCDB_Utils_FilterResultString(XUCHAR*     pSearchStr,
                                              XUCHAR **    resultStr)
{
    XDEBUG_DEFINE_FUNC(PCDB_Utils_FilterResultString)

    XSTATUS	       pcdbRetStat = X_ERROR;
    XSTATUS        tempRetStat = X_ERROR;
    XUCHAR         rChar;
    XUCHAR         lChar;
    XUCHAR*        pInStr = NULL;
    XUCHAR*        pSearchStrTemp;
    XUCHAR*        pInStrTemp;

    XDEBUG_APIENTER_2(0u, "Search \"%s\" in (\"%s\")",pSearchStr,*resultStr);

    XERR_GO((NULL != *resultStr) && (NULL != pSearchStr) && ('\0' != *pSearchStr));
    pInStr = *resultStr;
    /*earlier the conversion was done for the full string 
      now byte by byte conversion is used*/
    while(*pInStr)
    {
        if((PCDB_XPUSH_SERIESNAME_DELIM == *pInStr) || (PCDB_XPUSH_CHAPTER_DELIM == *pInStr) ||
            (PCDB_XPUSH_EPISODE_DELIM == *pInStr))
        {
            pInStr++;
        }
        PCDB_LOWER_CASE(*pSearchStr, rChar);
        PCDB_LOWER_CASE(*pInStr, lChar);
        if(lChar == rChar)
        {
            /* Matched starting char; loop through remaining chars. */
            pInStrTemp = pInStr + 1;
            pSearchStrTemp = pSearchStr + 1;
            for(; *pInStrTemp && *pSearchStrTemp; ++pInStrTemp, ++pSearchStrTemp)
            {
                PCDB_LOWER_CASE(*pSearchStrTemp, rChar);
                PCDB_LOWER_CASE(*pInStrTemp, lChar);
                if(lChar != rChar)  {
                    break;
                }
            }
            if('\0' == *pSearchStrTemp)     /* matched all of 'pSearchStr' to null termination */
            {
                *resultStr = pInStr;    /* return the start of the match */
                pcdbRetStat = X_OK;
                break; /* break out of the while loop*/
            }
        }

        tempRetStat = PCDB_INTL_GetNextWord(&pInStr);
        if(X_OK != tempRetStat)
        {
            break;
        }
    }

    XDEBUG_EXIT_POINT;
    if(X_ERROR == pcdbRetStat)    {
        XDEBUG_APIEXIT_0(0u, "search string not found in result string");
    }
    else {
        XDEBUG_APIEXIT_0(0u, "substring found");
    }

    return pcdbRetStat;
}

/*********************************************************************************/

/** Func Name     :PCDB_StringToLower
	Params        :pString- the user input search string(IN/OUT)

	@brief        :the string will be converted to the lowe case and replaced
*/
PUBFUNC XSTATUS PCDB_Utils_StringToLower(XUCHAR*     pString)
{
    XDEBUG_DEFINE_FUNC(PCDB_Utils_StringToLower)
        
    XSTATUS pcdbRetStat = X_OK;
    
    XDEBUG_APIENTER_0(0u, "ENTRY");
    if((NULL != pString) && ('\0' != *pString))
    {
        while('\0' != *pString)
        {
            PCDB_LOWER_CASE(*pString, *pString);
            pString++;
        }
    }
    else
    {
        XDEBUG_LOW_REPORT_0(0u,"Empty String");
        pcdbRetStat = X_ERROR;
    }

    XDEBUG_APIEXIT_0(0u, "EXIT");
    return pcdbRetStat;
}

/*********************************************************************************/

/** Func Name     :PCDB_Utils_getServicetypeFromMask
	Params        :serviceTypeMask

	@brief        :return actual (DVB) service type
*/
PUBFUNC XULONG PCDB_Utils_getServicetypeFromMask(XULONG serviceTypeMask) {
	XULONG serviceType = PCDB_INVALID_LONG;

	switch(serviceTypeMask) {
		case SERV_TYPE_MASK_DIGITAL_TV:
            serviceType = SRVC_TYPE_DIGITAL_TV;
            break;

        case SERV_TYPE_MASK_DIGITAL_RADIO:
            serviceType = SRVC_TYPE_DIGITAL_RADIO;
            break;

        case SERV_TYPE_MASK_TELETEXT:
            serviceType = SRVC_TYPE_TELETEXT;
            break;

        case SERV_TYPE_MASK_NVOD_REF:
            serviceType = SRVC_TYPE_NVOD_REFERENCE;
            break;

        case SERV_TYPE_MASK_NVOD_SHIFTED:
            serviceType = SRVC_TYPE_NVOD_TIME_SHIFT;
            break;

        case SERV_TYPE_MASK_MOSAIC:
            serviceType = SRVC_TYPE_MOSAIC;
            break;

        case SERV_TYPE_MASK_PAL_CODED:
            serviceType = SRVC_TYPE_PAL_CODED;
            break;

        case SERV_TYPE_MASK_SECAM_CODED:
            serviceType = SRVC_TYPE_SECAM_CODED;
            break;

        case SERV_TYPE_MASK_DD2_MAC:
            serviceType = SRVC_TYPE_D_D2_MAC_CODED;
            break;

        case SERV_TYPE_MASK_FM_RADIO:
            serviceType = SRVC_TYPE_FM_RADIO;
            break;

        case SERV_TYPE_MASK_NTSC_CODED:
            serviceType = SRVC_TYPE_NTSC_CODED;
            break;

        case SERV_TYPE_MASK_DATA_BROADCAST:
            serviceType = SRVC_TYPE_DATA_BROADCAST;
            break;

        case SERV_TYPE_MASK_PURE_INTERACTIVE:
            serviceType = SRVC_TYPE_PURE_INTERACTIVE;
            break;

        case SERV_TYPE_MASK_RECORD_INTERACTIVE:
            serviceType = SRVC_TYPE_RECORDABLE_INTERACTIVE;
            break;

        case SERV_TYPE_MASK_AVC_SD_DIGITAL_TV:
            serviceType = SRVC_TYPE_AVC_SD_DIGITAL_TV;
            break;

        case SERV_TYPE_MASK_AVC_SD_NVOD_REF:
            serviceType = SRVC_TYPE_AVC_SD_NVOD_REFERENCE;
            break;

        case SERV_TYPE_MASK_AVC_SD_NVOD_SHIFT:
            serviceType = SRVC_TYPE_AVC_SD_NVOD_TIME_SHIFT;
            break;

        case SERV_TYPE_MASK_AVC_HD_DIGITAL_TV:
            serviceType = SRVC_TYPE_AVC_HD_DIGITAL_TV;
            break;

        case SERV_TYPE_MASK_AVC_HD_NVOD_REF:
            serviceType = SRVC_TYPE_AVC_HD_NVOD_REFERENCE;
            break;

        case SERV_TYPE_MASK_AVC_HD_NVOD_SHIFT:
            serviceType = SRVC_TYPE_AVC_HD_NVOD_TIME_SHIFT;
            break;

        case SERV_TYPE_MASK_MPEG2_HD_DIGITAL_TV:
            serviceType = SRVC_TYPE_MPEG2_HD_DIGITAL_TV;
            break;

        case SERV_TYPE_MASK_AVC_HD_FRAME_COMPATIBLE_3D_DIGITAL_TV:
            serviceType = SRVC_TYPE_3D_HD_DIGITAL_TV;
            break;

        case SERV_TYPE_MASK_AVC_HD_FRAME_COMPATIBLE_3D_TIME_SHIFT:
            serviceType = SRVC_TYPE_3D_HD_NVOD_TIME_SHIFT;
            break;

        case SERV_TYPE_MASK_AVC_HD_FRAME_COMPATIBLE_3D_REFERENCE:
            serviceType = SRVC_TYPE_3D_HD_NVOD_REFERENCE;
            break;

        case SERV_TYPE_MASK_MULTIFEED:
            serviceType = SRVC_TYPE_MULTIFEED_TYPE_1;
            break;
			
		default:
			break;
		}
	return serviceType;

}
            
PUBFUNC XSTATUS PCDB_Utils_atoi(XUCHAR *str, XULONG* int_val)
{
    *int_val = atoi((const char*)str);
    return XSTATUS_OK;
}

PUBFUNC XSTATUS PCDB_Utils_itoa( XULONG int_val, XULONG max_len, XUCHAR** str)
{
    max_len = MIN(max_len, PCDB_INTEGER_STRING_LEN);
    *str = PCDB_Malloc(max_len);
    if(NULL != *str)    {
        sprintf((char*)*str, "%lu", int_val);
    }
    return XSTATUS_OK;
}

/*************Param bag Utility Functions ****************/

/** Func Name     :PCDB_Utils_FreeParamBag
	Params        :pPcdbParam - pointer to the search paramer struct(IN)
    
	@brief        :validate the paramer bags
*/
PUBFUNC XSTATUS PCDB_Utils_ValidateParamBag(PCDB_SEARCH_PARAM*  pPcdbParam)
{
    XDEBUG_DEFINE_FUNC(PCDB_Utils_ValidateParamBag)

    XSTATUS                             pcdbStat = XSTATUS_OK;
    XUCHAR*								pcdbString = NULL;
    XULONG                              itr = 0;
	XULONG                              numOpenParnthesis = 0;
    XULONG                              stringlen = 0;
    XBOOL                               bIsSeperatorPresent = XFALSE;
    PCDB_SORT_FIELD                     fieldType;
    PCDB_STRING_ENCODING                encoding;
    PCDB_STRING_LANGUAGE                language;
    PARAM_TYPE_QUALIFIER                type_qual1;
    PARAM_TYPE_QUALIFIER                type_qual2;
    XBOOL								bIsGroupSet = XFALSE;
    PCDB_PARAMETER_BAG_PARAMETER*       pParamBag = NULL;
	XBOOL								isPvrSortSet = XFALSE;
	XBOOL								isTranscodeSortSet = XFALSE;

#ifdef XTVSER_FEATURE_PLANNER_OFFLINE_CACHE
    if(XTRUE == pPcdbParam->is_OfflineCacheEn)   {
        XERR_CHECK_RAISE(((offline_Cache_ssn_count + 1) <= PCDB_NumOfflineCacheSessions),
                         pcdbStat, X_ERROR);
    }
#endif

    if(XFALSE == pPcdbParam->is_Autorefresh)
    {
        for(itr = 0; itr < pPcdbParam->sort_criteria.num_sort_criterion; itr++)
        {
            fieldType = pPcdbParam->sort_criteria.criteria[itr].field_type;
            if (( fieldType <= PCDB_RESULT_SORT_FIELD_UNDEF) || (fieldType >= PCDB_RESULT_SORT_FIELD_LAST_VALUE))
            {
                switch(fieldType)
                {
                    case    PCDB_RESULT_SORT_FIELD_RESULT_NAME:
                    case    PCDB_RESULT_SORT_FIELD_START_TIME:
                    case    PCDB_RESULT_SORT_FIELD_RELEVANCY:
                    case    PCDB_RESULT_SORT_FIELD_CHANNEL_NUMBER:
                    case    PCDB_RESULT_SORT_FIELD_EXPIRATION_TIME:
                    case    PCDB_RESULT_SORT_FIELD_EVENT_GROUP:
                    case    PCDB_RESULT_SORT_FIELD_DOWNLOAD_END_TIME:
                    case    PCDB_RESULT_SORT_FIELD_DURATION_REAL:
                    case    PCDB_RESULT_SORT_FIELD_PDL_RESUME_ORDER:
                    case    PCDB_RESULT_SORT_FIELD_LIST_POSITION:
    					isPvrSortSet = XTRUE;
    					break;
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT                     
                    case    PCDB_RESULT_SORT_FIELD_TRANSCODE_LIST_POSN:  
    					isTranscodeSortSet = XTRUE;
    					break;
#endif                    
#ifdef XTVSER_FEATURE_METADATA
                    case PCDB_RESULT_SORT_FIELD_SEASON_NUMBER:
                    case PCDB_RESULT_SORT_FIELD_EPISODE_NUMBER:
                        break;
#endif                        
                    default:
    					pcdbStat = XSTATUS_ERROR;
                break;
            }
        }

			if((XTRUE == isPvrSortSet) && (XTRUE == isTranscodeSortSet))
				pcdbStat = XSTATUS_ERROR;
 
			if(XSTATUS_ERROR == pcdbStat )
				PCDB_SET_JMP(pcdbStat,XSTATUS_ERROR);
        }
    }
    else if(0 != pPcdbParam->sort_criteria.num_sort_criterion)  {
        /*if autorefresh is set, results cannot be sorted*/
		XDEBUG_LOW_REPORT_0(0u,"autorefresh cannot be set for sortedresults");
        PCDB_SET_JMP(pcdbStat,X_ERROR);
    }
    
    if(pPcdbParam->num_of_params > 0) {
        XERR_CHECK_RAISE((NULL != pPcdbParam->pParam_bag),pcdbStat,X_ERROR);
        pParamBag = pPcdbParam->pParam_bag;
    }
    
    for(itr = 0; itr < pPcdbParam->num_of_params; itr++, pParamBag++)
    {
        switch(pParamBag->type)
        {
            case PCDB_PARAM_TYPE_EVENT_NAME:
            case PCDB_PARAM_TYPE_EVENT_SYNOPSIS:
                if(PCDB_STRING_TYPE_PLAIN_STRING == pParamBag->data.string_data.string_type)
                {
					XERR_CHECK_RAISE((
                        (NULL != pParamBag->data.string_data.string.plain_string.pString) &&
                        ('\0' != *(pParamBag->data.string_data.string.plain_string.pString))),
                        pcdbStat, X_ERROR);
                }
                else if(PCDB_STRING_TYPE_SYSTEM_STRING == pParamBag->data.string_data.string_type)
                {
                    switch(pParamBag->type)
                    {
                        case PCDB_PARAM_TYPE_EVENT_NAME:
                            stringlen = PCDB_MAX_EVENT_NAME_LENGTH;
                            break;        
                        case PCDB_PARAM_TYPE_EVENT_SYNOPSIS:
                            stringlen = PCDB_MAX_EVENT_SYNOPSIS_LENGTH;
                            break;                                 
                        default:
                            break;
                    }
                    PCDB_Utils_GetSystemString(pParamBag->data.string_data.string.system_string,
                                               &encoding,
                                               &language,
                                               stringlen,
                                               &pcdbString); 
					XERR_CHECK_RAISE(((NULL != pcdbString) && 
                                     ('\0' != *pcdbString)), pcdbStat, X_ERROR);
                }
               
                XERR_CHECK_RAISE(
                    ((PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO == pParamBag->mOperator)||
                    (PCDB_PARAMETER_MATH_OPERATOR_NOT_EQUAL_TO == pParamBag->mOperator)||
                    (PCDB_PARAMETER_MATH_OPERATOR_CONTAINS== pParamBag->mOperator)||
                    (PCDB_PARAMETER_MATH_OPERATOR_NOT_CONTAIN== pParamBag->mOperator)),
                    pcdbStat, X_ERROR);
                break;
#ifdef  XTVSER_FEATURE_XTAG
            case PCDB_PARAM_TYPE_USER_TAG_NAME:
	            if(PCDB_STRING_TYPE_SYSTEM_STRING == pParamBag->data.string_data.string_type)
                {
                    stringlen = XTAG_MAX_TAG_NAME_LENGTH;
                    PCDB_Utils_GetSystemString(pParamBag->data.string_data.string.system_string,
                                               &encoding,
                                               &language,
                                               stringlen,
                                               &pcdbString); 
                }
               
                XERR_CHECK_RAISE(
                    ((PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO == pParamBag->mOperator)||
                    (PCDB_PARAMETER_MATH_OPERATOR_CONTAINS== pParamBag->mOperator)),
                    pcdbStat, X_ERROR);

				break;
#endif
            case PCDB_PARAM_TYPE_LOCATOR_EVENT:
			case PCDB_PARAM_TYPE_DVB_SERIES_LOCATOR:

                if(PCDB_STRING_TYPE_PLAIN_STRING == 
                    pParamBag->data.string_data.string_type)    {
					XERR_CHECK_RAISE((
                        (NULL != pParamBag->data.string_data.string.plain_string.pString) &&
                        ('\0' != *(pParamBag->data.string_data.string.plain_string.pString))),
                        pcdbStat, X_ERROR);
                }
                else if(PCDB_STRING_TYPE_SYSTEM_STRING == 
                        pParamBag->data.string_data.string_type)    {
						stringlen  = PCDB_MAX_LOC_EVENT_LENGTH;
                    PCDB_Utils_GetSystemString(pParamBag->data.string_data.string.system_string,
                                               &encoding,
                                               &language,
                                               stringlen,
                                               &pcdbString); 
					XERR_CHECK_RAISE(((NULL != pcdbString) && 
                                     ('\0' != *pcdbString)), pcdbStat, X_ERROR);
                }
                XERR_CHECK_RAISE(
                   ((PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO == pParamBag->mOperator)||
                    (PCDB_PARAMETER_MATH_OPERATOR_NOT_EQUAL_TO == pParamBag->mOperator)),
                     pcdbStat, X_ERROR);                
		        break;
				
            case PCDB_PARAM_TYPE_COMPARE_OPERANDS:
                XERR_CHECK_RAISE((pParamBag->data.compare_types[0] != 
                        pParamBag->data.compare_types[1]), pcdbStat, X_ERROR);
                
                PCDB_Prv_Get_Param_Type(pParamBag->data.compare_types[0], &type_qual1);
                XERR_CHECK_RAISE(((PARAM_TYPE_QUALIFIER_ULONG == type_qual1) ||
                   (PARAM_TYPE_QUALIFIER_STRING == type_qual1)), pcdbStat, X_ERROR);

                PCDB_Prv_Get_Param_Type(pParamBag->data.compare_types[1], &type_qual2);
                XERR_CHECK_RAISE(((PARAM_TYPE_QUALIFIER_ULONG == type_qual2) ||
                   (PARAM_TYPE_QUALIFIER_STRING == type_qual2)), pcdbStat, X_ERROR);

                XERR_CHECK_RAISE((type_qual1 == type_qual2), pcdbStat, X_ERROR);
                if(PARAM_TYPE_QUALIFIER_STRING == type_qual1)
                {
                    XERR_CHECK_RAISE(
                        ((PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO == pParamBag->mOperator)||
                        (PCDB_PARAMETER_MATH_OPERATOR_NOT_EQUAL_TO == pParamBag->mOperator)),
                        pcdbStat, X_ERROR);
                }
                break;
            
            case PCDB_PARAM_TYPE_CLOSE_PARANTHESIS:
                /* if there are two successful close param bags 
                   with the previous seperator not handled*/
                XERR_CHECK_RAISE((XTRUE != bIsSeperatorPresent), pcdbStat, X_ERROR);

                /* if there are no open paranthesis and trying to close now*/
                XERR_CHECK_RAISE((0 != numOpenParnthesis), pcdbStat, X_ERROR);
                numOpenParnthesis--;
                break;
            case PCDB_PARAM_TYPE_OPEN_PARANTHESIS:
                numOpenParnthesis++;
                break;
            case PCDB_PARAM_TYPE_STREAM_DEFINITION:
            case PCDB_PARAM_TYPE_PPV_STAT:
            case PCDB_PARAM_TYPE_EVENT_TYPE:
            case PCDB_PARAM_TYPE_IS_VIEWED:
            case PCDB_PARAM_TYPE_STRATEGY_SERIES:                
            case PCDB_PARAM_TYPE_IS_SIGNUP_BOOKING_SAVE:
            case PCDB_PARAM_TYPE_KEEP:
            case PCDB_PARAM_TYPE_IS_EVENT_LOCKED:
            case PCDB_PARAM_TYPE_IS_USER_SHAREABLE:
            case PCDB_PARAM_TYPE_IS_SYSTEM_SHAREABLE:
            case PCDB_PARAM_TYPE_IS_PLAYBACK_RECOMMENDED:
            case PCDB_PARAM_TYPE_EVENT_STATE:         
            case PCDB_PARAM_TYPE_IS_HEP_PURCHASED:
            case PCDB_PARAM_TYPE_IS_CLEAR:
            case PCDB_PARAM_TYPE_IS_SUBSCRIPTION:
            case PCDB_PARAM_TYPE_IS_SFRB:
            case PCDB_PARAM_TYPE_IS_REVIEW_BUFFER:
            case PCDB_PARAM_TYPE_IS_BTO:
#ifdef  XTVSER_FEATURE_CSTREAMING_SUPPORT                 
            case PCDB_PARAM_TYPE_IS_STREAMABLE:
#endif                
#ifdef  XTVSER_FEATURE_SIDELOADING_SUPPORT
            case PCDB_PARAM_TYPE_IS_SIDELOADABLE:
#endif                  
                XERR_CHECK_RAISE((X_OK == PCDB_Utils_Prv_Validate_BitField(pParamBag)),
                                    pcdbStat, X_ERROR);
                XERR_CHECK_RAISE(
                    ((PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO == pParamBag->mOperator)||
                    (PCDB_PARAMETER_MATH_OPERATOR_NOT_EQUAL_TO == pParamBag->mOperator)),
                    pcdbStat, X_ERROR);
                break;
            case PCDB_PARAM_TYPE_DO_COLLAPSE:
				XERR_CHECK_RAISE((XFALSE == bIsGroupSet), pcdbStat, X_ERROR);
                XERR_CHECK_RAISE(
                        ((XTRUE == pParamBag->data.int_value)||(XFALSE == pParamBag->data.int_value)),
                        pcdbStat, X_ERROR);
                /*if autorefresh is set, results cannot be collapsed*/
                XERR_CHECK_RAISE((XFALSE == pPcdbParam->is_Autorefresh), pcdbStat, X_ERROR);
				bIsGroupSet = XTRUE;
                break;
			case PCDB_PARAM_TYPE_GROUP_TYPE:
				XERR_CHECK_RAISE((XFALSE == bIsGroupSet), pcdbStat, X_ERROR);

#ifdef XTVSER_FEATURE_GROUP_PROP_IN_HDD 
                XERR_CHECK_RAISE(
                        (((PCDB_GROUP_TYPE_SERIES_ID & pParamBag->data.int_value) != 0)||
                        ((PCDB_GROUP_TYPE_PRESENTATION & pParamBag->data.int_value) != 0)||
                        ((PCDB_GROUP_TYPE_SHOW & pParamBag->data.int_value) != 0)||
                        ((PCDB_GROUP_TYPE_PRIME_TIME & pParamBag->data.int_value) != 0)||
                        ((PCDB_GROUP_TYPE_SIGNUP_ID & pParamBag->data.int_value) != 0)),
                        pcdbStat, X_ERROR);
#else 
              XERR_CHECK_RAISE(
                        (((PCDB_GROUP_TYPE_SERIES_ID & pParamBag->data.int_value) != 0)||
                        ((PCDB_GROUP_TYPE_PRIME_TIME & pParamBag->data.int_value) != 0)||
                        ((PCDB_GROUP_TYPE_SIGNUP_ID & pParamBag->data.int_value) != 0)),
                        pcdbStat, X_ERROR);
#endif
                /*if autorefresh is set, results cannot be collapsed*/
                XERR_CHECK_RAISE((XFALSE == pPcdbParam->is_Autorefresh), pcdbStat, X_ERROR);
                bIsGroupSet = XTRUE;
                break;
            case PCDB_PARAM_TYPE_IS_CIRC_NAV_ENABLED:
                XERR_CHECK_RAISE(
                    (PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO == pParamBag->mOperator),
                    pcdbStat, X_ERROR);
                break;
            case PCDB_PARAM_TYPE_GENRE:                
            case PCDB_PARAM_TYPE_SUB_GENRE:                
                if(pParamBag->data.int_value > PCDB_MAX_NIBBLE_VAL) {
                    pcdbStat = X_ERROR;
                    break;  /*break only if there is an error*/
                }
            case PCDB_PARAM_TYPE_START_TIME:  
            case PCDB_PARAM_TYPE_END_TIME:
            case PCDB_PARAM_TYPE_DOWNLOAD_END_TIME:
            case PCDB_PARAM_TYPE_PARENTAL_RATING:      
            case PCDB_PARAM_TYPE_SERIES_ID:
            case PCDB_PARAM_TYPE_SIGNUP_ID:                
            case PCDB_PARAM_TYPE_LOGICAL_CHANNEL:
            case PCDB_PARAM_TYPE_FED:
            case PCDB_PARAM_TYPE_PROGRAM_ID:
            case PCDB_PARAM_TYPE_RECORD_STATUS:
            case PCDB_PARAM_TYPE_PDL_DOWNLOAD_STATUS:
            case PCDB_PARAM_TYPE_REMINDER_STATUS:
            case PCDB_PARAM_TYPE_PDL_CONTENT_TYPE:
            case PCDB_PARAM_TYPE_CONTENT_STATUS:
            case PCDB_PARAM_TYPE_BOOKING_TYPE:
            case PCDB_PARAM_TYPE_BASE_BOOKING_TYPE:
            case PCDB_PARAM_TYPE_BOOKING_SOURCE:
            case PCDB_PARAM_TYPE_PROP_FLAGS:
            case PCDB_PARAM_TYPE_EPG_INFO:
			case PCDB_PARAM_TYPE_SERVICE_TYPE_MASK:
#ifdef XTVSER_FEATURE_METADATA
            case PCDB_PARAM_TYPE_SEASON_NUMBER:
#endif
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
/* Validate the transcode search param bags */
            case PCDB_PARAM_TYPE_TRANSCODE_PROGRAM_ID:
            case PCDB_PARAM_TYPE_TRANSCODE_BOOKING_STATUS:
            case PCDB_PARAM_TYPE_TRANSCODE_COMPLETION_TIME:
            case PCDB_PARAM_TYPE_TRANSCODE_SESSION_STATE:                
#endif   
#ifdef XTVSER_FEATURE_GROUP_PROP_IN_HDD
            case PCDB_PARAM_TYPE_GROUP_SET_ID:
#endif             
                XERR_CHECK_RAISE(
                    ((PCDB_PARAMETER_MATH_OPERATOR_CONTAINS != pParamBag->mOperator)&&
                    (PCDB_PARAMETER_MATH_OPERATOR_NOT_CONTAIN != pParamBag->mOperator)),
                    pcdbStat, X_ERROR);
                break;
            case PCDB_PARAM_TYPE_IS_ARCHIVED_CONTENT:
                XERR_CHECK_RAISE(((XTRUE == pParamBag->data.int_value)||(XFALSE == pParamBag->data.int_value)),
                                                                        pcdbStat, X_ERROR);
                XERR_CHECK_RAISE((PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO == pParamBag->mOperator),
                                                                        pcdbStat, X_ERROR);
                break;

            default:
                XDEBUG_LOW_REPORT_0(0u,"Unsupported param bag");
                XERR_RAISE(pcdbStat, X_ERROR);
                break;
        }
        bIsSeperatorPresent = XFALSE;
        if((PCDB_PARAMETER_LOGIC_OPERATOR_OR == pParamBag->lOperator)
        ||  (PCDB_PARAMETER_LOGIC_OPERATOR_AND == pParamBag->lOperator))
        {
            bIsSeperatorPresent = XTRUE;
        }
        /*for all non paranthesis param bags, need valid Math operator is required*/
        if((PCDB_PARAM_TYPE_CLOSE_PARANTHESIS != pParamBag->type) &&
            (PCDB_PARAM_TYPE_OPEN_PARANTHESIS != pParamBag->type))
        {
            XERR_CHECK_RAISE(
                ((PCDB_PARAMETER_MATH_OPERATOR_NONE < pParamBag->mOperator)&&
                (PCDB_PARAMETER_MATH_OPERATOR_LAST_VALUE > pParamBag->mOperator)),
                pcdbStat, X_ERROR);
        }
        if(NULL != pcdbString)
        {
            PCDB_Free(pcdbString);
            pcdbString = NULL;
        }
    }
    /* all logical operators should have a follwing param bag*/
    XERR_CHECK_RAISE((XFALSE == bIsSeperatorPresent), pcdbStat, X_ERROR);

    /* all open paranthesis should be handled*/
    XERR_CHECK_RAISE((0 == numOpenParnthesis), pcdbStat, X_ERROR);

    XDEBUG_EXIT_POINT;
    if(NULL != pcdbString)
    {
        PCDB_Free(pcdbString);
        pcdbString = NULL;
    }

    if(X_ERROR == pcdbStat)
    {
        XDEBUG_LOW_REPORT_0(0u, "PCDB param bag validation failed");
    }

    return pcdbStat;
}

/*********************************************************************************/

/** Func Name     :PCDB_Utils_CopyParam
	Params        :pPcdbParam - pointer to pointer to of the destination parmam struct(OUT)
	               pluginParam- pointer to the search paramer struct from Plugin(IN)
	@brief        :validate the paramer bags
*/
PUBFUNC XSTATUS PCDB_Utils_CopyParam(PCDB_SEARCH_PARAM** pPcdbParam,
                                         PCDB_SEARCH_PARAM*  pluginParam)
{
    XDEBUG_DEFINE_FUNC(PCDB_Utils_CopyParam)

    XULONG                          itr = 0;
    XSTATUS                         pcdbStat = X_OK;
    XULONG                          maxStrLen = 0;
    XULONG                          numCriteria = 0;
    PCDB_PARAMETER_BAG_PARAMETER*   pluginParamBag = NULL;
    PCDB_PARAMETER_BAG_PARAMETER*   pcdbParamBag = NULL;
    PCDB_STRING_ENCODING            encoding;
    PCDB_STRING_LANGUAGE            language;

    XDEBUG_APIENTER_0(0u, "ENTRY");

    XERR_CHECK_RAISE((NULL != pluginParam), pcdbStat, XSTATUS_INVALID_PARAMS);
	if(pluginParam->num_of_params > 0) {
        XERR_CHECK_RAISE((NULL != pluginParam->pParam_bag),pcdbStat,XSTATUS_INVALID_PARAMS);
        numCriteria = pluginParam->num_of_params;
        pluginParamBag = pluginParam->pParam_bag;
    }

    *pPcdbParam = (PCDB_SEARCH_PARAM*) PCDB_Malloc(sizeof(PCDB_SEARCH_PARAM));
    XERR_CHECK_RAISE((NULL != *pPcdbParam), pcdbStat, XSTATUS_PCDB_OUT_OF_MEMORY);

    memcpy(*pPcdbParam, pluginParam, sizeof(PCDB_SEARCH_PARAM));
    
    XDEBUG_LOW_REPORT_1(0u,"No Of PCDB param bags to Copy = %lu", numCriteria);
    if(0 != numCriteria)
    {
        (*pPcdbParam)->pParam_bag = (PCDB_PARAMETER_BAG_PARAMETER*) PCDB_Malloc(numCriteria * sizeof(PCDB_PARAMETER_BAG_PARAMETER));
        XERR_CHECK_RAISE((NULL != (*pPcdbParam)->pParam_bag), pcdbStat, X_ERROR);
        memcpy((*pPcdbParam)->pParam_bag,
                pluginParam->pParam_bag,
                numCriteria * sizeof(PCDB_PARAMETER_BAG_PARAMETER));
        pcdbParamBag = (*pPcdbParam)->pParam_bag;
        for(itr = 0; itr < numCriteria; itr++, pcdbParamBag++, pluginParamBag++)
        {
            switch(pluginParamBag->type)
            {
                case PCDB_PARAM_TYPE_EVENT_NAME:
                case PCDB_PARAM_TYPE_EVENT_SYNOPSIS:
                case PCDB_PARAM_TYPE_LOCATOR_EVENT:
				case PCDB_PARAM_TYPE_DVB_SERIES_LOCATOR:
                case PCDB_PARAM_TYPE_GROUP_SET_ID_STR:
                    if((PCDB_STRING_TYPE_PLAIN_STRING == pluginParamBag->data.string_data.string_type)
                   &&  (NULL != pluginParamBag->data.string_data.string.plain_string.pString)
                   &&  (0 != pluginParamBag->data.string_data.string.plain_string.string_len))
                    {
                        maxStrLen = MIN(PCDB_MAX_SEARCH_STRING_LENGTH,
                            pluginParamBag->data.string_data.string.plain_string.string_len + 1);
                        pcdbParamBag->data.string_data.string.plain_string.pString = 
                                (XUCHAR*) PCDB_Malloc(maxStrLen * sizeof(XUCHAR));
                        XERR_CHECK_RAISE((NULL != pcdbParamBag->data.string_data.string.plain_string.pString), 
                                            pcdbStat, X_ERROR);
                        memcpy(pcdbParamBag->data.string_data.string.plain_string.pString,
                               pluginParamBag->data.string_data.string.plain_string.pString,
                               maxStrLen);
                        pcdbParamBag->data.string_data.string.plain_string.string_len = 
							maxStrLen;
                        pcdbParamBag->data.string_data.string_type = PCDB_STRING_TYPE_PLAIN_STRING;
                    }
                    else if(PCDB_STRING_TYPE_SYSTEM_STRING == pluginParamBag->data.string_data.string_type)
                    {
                        pcdbStat = PCDB_Utils_GetSystemString(
                            pluginParamBag->data.string_data.string.system_string,
                            &encoding, &language, PCDB_MAX_SEARCH_STRING_LENGTH,
                            &pcdbParamBag->data.string_data.string.plain_string.pString);
                        XERR_CHECK_RAISE((NULL != pcdbParamBag->data.string_data.string.plain_string.pString),
                            pcdbStat, X_ERROR);
                        pcdbParamBag->data.string_data.string.plain_string.string_len = 
                            strlen((const char*)(pcdbParamBag->data.string_data.string.plain_string.pString) +1);
                        pcdbParamBag->data.string_data.string_type = PCDB_STRING_TYPE_PLAIN_STRING;
                    }
                    break;
#ifdef  XTVSER_FEATURE_XTAG                            
                case PCDB_PARAM_TYPE_USER_TAG_NAME:
                    if((PCDB_STRING_TYPE_PLAIN_STRING == pluginParamBag->data.string_data.string_type)
                   &&  (NULL != pluginParamBag->data.string_data.string.plain_string.pString)
                   &&  (0 != pluginParamBag->data.string_data.string.plain_string.string_len))
                    {
                        maxStrLen = MIN(PCDB_MAX_SEARCH_STRING_LENGTH,
                            pluginParamBag->data.string_data.string.plain_string.string_len + 1);
                        pcdbParamBag->data.string_data.string.plain_string.pString = 
                                (XUCHAR*) PCDB_Malloc(maxStrLen * sizeof(XUCHAR));
                        XERR_CHECK_RAISE((NULL != pcdbParamBag->data.string_data.string.plain_string.pString), 
                                            pcdbStat, X_ERROR);
                        memcpy(pcdbParamBag->data.string_data.string.plain_string.pString,
                               pluginParamBag->data.string_data.string.plain_string.pString,
                               maxStrLen);
                        pcdbParamBag->data.string_data.string.plain_string.string_len = 
							maxStrLen;
                        pcdbParamBag->data.string_data.string_type = PCDB_STRING_TYPE_PLAIN_STRING;
                    }
                    else if(PCDB_STRING_TYPE_SYSTEM_STRING == pluginParamBag->data.string_data.string_type)
                    {
						if(SYSTEMSTRING_NULL_HANDLE != pluginParamBag->data.string_data.string.system_string)
						{
							pcdbStat = PCDB_Utils_GetSystemString(
								pluginParamBag->data.string_data.string.system_string,
								&encoding, &language, PCDB_MAX_SEARCH_STRING_LENGTH,
								&pcdbParamBag->data.string_data.string.plain_string.pString);
							if(NULL != pcdbParamBag->data.string_data.string.plain_string.pString)
							{
								pcdbParamBag->data.string_data.string.plain_string.string_len = 
								strlen((const char*)(pcdbParamBag->data.string_data.string.plain_string.pString) +1);
								pcdbParamBag->data.string_data.string_type = PCDB_STRING_TYPE_PLAIN_STRING;
							}
						}
                    }

#endif  
                case PCDB_PARAM_TYPE_GENRE:                
                case PCDB_PARAM_TYPE_SUB_GENRE:                
                case PCDB_PARAM_TYPE_START_TIME:               
                case PCDB_PARAM_TYPE_PARENTAL_RATING: 
                case PCDB_PARAM_TYPE_STREAM_DEFINITION:
                case PCDB_PARAM_TYPE_PPV_STAT:
                case PCDB_PARAM_TYPE_EVENT_TYPE:
                case PCDB_PARAM_TYPE_IS_VIEWED:
                case PCDB_PARAM_TYPE_STRATEGY_SERIES:                    
                case PCDB_PARAM_TYPE_IS_SIGNUP_BOOKING_SAVE:                    
                case PCDB_PARAM_TYPE_KEEP:
                case PCDB_PARAM_TYPE_IS_EVENT_LOCKED:
                case PCDB_PARAM_TYPE_IS_USER_SHAREABLE:
                case PCDB_PARAM_TYPE_IS_SYSTEM_SHAREABLE:
                case PCDB_PARAM_TYPE_IS_PLAYBACK_RECOMMENDED:
                case PCDB_PARAM_TYPE_EVENT_STATE:                     
                case PCDB_PARAM_TYPE_SERIES_ID:
                case PCDB_PARAM_TYPE_SIGNUP_ID:                    
                case PCDB_PARAM_TYPE_PROGRAM_ID:
                case PCDB_PARAM_TYPE_LOGICAL_CHANNEL:
                case PCDB_PARAM_TYPE_DOWNLOAD_END_TIME:
                case PCDB_PARAM_TYPE_FED:
                case PCDB_PARAM_TYPE_END_TIME:               
                case PCDB_PARAM_TYPE_OPEN_PARANTHESIS:
                case PCDB_PARAM_TYPE_CLOSE_PARANTHESIS:
                case PCDB_PARAM_TYPE_COMPARE_OPERANDS:
                case PCDB_PARAM_TYPE_RECORD_STATUS:
                case PCDB_PARAM_TYPE_PDL_DOWNLOAD_STATUS:
                case PCDB_PARAM_TYPE_REMINDER_STATUS:
                case PCDB_PARAM_TYPE_PDL_CONTENT_TYPE:
                case PCDB_PARAM_TYPE_CONTENT_STATUS:
                case PCDB_PARAM_TYPE_BOOKING_TYPE:
                case PCDB_PARAM_TYPE_BASE_BOOKING_TYPE:
                case PCDB_PARAM_TYPE_BOOKING_SOURCE:
                case PCDB_PARAM_TYPE_PROP_FLAGS:
                case PCDB_PARAM_TYPE_DO_COLLAPSE:
                case PCDB_PARAM_TYPE_IS_HEP_PURCHASED:
                case PCDB_PARAM_TYPE_IS_SUBSCRIPTION:
                case PCDB_PARAM_TYPE_IS_CLEAR: 
                case PCDB_PARAM_TYPE_IS_SFRB:
                case PCDB_PARAM_TYPE_IS_REVIEW_BUFFER:
                case PCDB_PARAM_TYPE_GROUP_TYPE:
                case PCDB_PARAM_TYPE_IS_CIRC_NAV_ENABLED:
                case PCDB_PARAM_TYPE_EPG_INFO:
				case PCDB_PARAM_TYPE_SERVICE_TYPE_MASK:
                case PCDB_PARAM_TYPE_IS_BTO:
#ifdef  XTVSER_FEATURE_CSTREAMING_SUPPORT                 
                case PCDB_PARAM_TYPE_IS_STREAMABLE:
#endif                
#ifdef  XTVSER_FEATURE_SIDELOADING_SUPPORT
                case PCDB_PARAM_TYPE_TRANSCODE_PROGRAM_ID:
                case PCDB_PARAM_TYPE_TRANSCODE_BOOKING_STATUS:
                case PCDB_PARAM_TYPE_TRANSCODE_COMPLETION_TIME:
                case PCDB_PARAM_TYPE_TRANSCODE_SESSION_STATE:                    
                case PCDB_PARAM_TYPE_IS_SIDELOADABLE:                    
#endif
#ifdef XTVSER_FEATURE_GROUP_PROP_IN_HDD
                case PCDB_PARAM_TYPE_GROUP_SET_ID:
#endif 
#ifdef XTVSER_FEATURE_METADATA
                case PCDB_PARAM_TYPE_SEASON_NUMBER:
#endif
                case PCDB_PARAM_TYPE_IS_ARCHIVED_CONTENT:
                    break;
                default:
                    XDEBUG_LOW_REPORT_1(0u,"Invalid Param type %d", pluginParamBag->type);
                    pcdbStat = X_ERROR;
                    XERR_GO_S(X_ERROR == pcdbStat);
                    break;
            }
        }
    }

    XDEBUG_APIEXIT_0(0u, "EXIT");
    XDEBUG_EXIT_POINT;

    if(X_ERROR == pcdbStat)
    {
        XDEBUG_LOW_REPORT_0(0u, "PCDB param bag copy failed");
    }
    return pcdbStat;
}

/*********************************************************************************/

/** Func Name     :PCDB_Utils_FreeParam
	Params        :pPcdbParam - pointer to the search paramer struct pointer(IN/OUT)

	@brief        :
*/
PUBFUNC XSTATUS PCDB_Utils_FreeParam(PCDB_SEARCH_PARAM* pPcdbParam)
{
    XDEBUG_DEFINE_FUNC(PCDB_Utils_FreeParam)

    XULONG                          itr = 0;
    XSTATUS                         pcdbStat = X_OK;
    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag = NULL;

    XDEBUG_APIENTER_0(0u, "ENTRY");

    if(NULL != pPcdbParam)
    {
        pParamBag = pPcdbParam->pParam_bag;
        XDEBUG_LOW_REPORT_1(0u,"No of Params %lu",pPcdbParam->num_of_params);
        if((NULL != pParamBag) && (0 != pPcdbParam->num_of_params))
        {
            for(itr = 0; itr < pPcdbParam->num_of_params; itr++, pParamBag++)
            {
                switch(pParamBag->type)
                {
                    case PCDB_PARAM_TYPE_EVENT_NAME:
                    case PCDB_PARAM_TYPE_EVENT_SYNOPSIS:
                    case PCDB_PARAM_TYPE_LOCATOR_EVENT:
					case PCDB_PARAM_TYPE_DVB_SERIES_LOCATOR:
#ifdef XTVSER_FEATURE_XTAG
                    case PCDB_PARAM_TYPE_USER_TAG_NAME:
#endif
                        if((PCDB_STRING_TYPE_PLAIN_STRING == pParamBag->data.string_data.string_type)
                                 && (NULL != pParamBag->data.string_data.string.plain_string.pString))
                        {
                            PCDB_Free(pParamBag->data.string_data.string.plain_string.pString);
                            pParamBag->data.string_data.string.plain_string.pString = NULL;
                        }
                        else if((PCDB_STRING_TYPE_SYSTEM_STRING == pParamBag->data.string_data.string_type )
									&& ( SYSTEMSTRING_NULL_HANDLE != pParamBag->data.string_data.string.system_string))
                        {
                            pcdbStat = PCDB_Utils_DestroySystemString(&(pParamBag->data.string_data.string.system_string));
                            XERR_GO(X_ERROR != pcdbStat);
                        }
                        break;
                    default:
                        break;
                }
            }
            PCDB_Free(pPcdbParam->pParam_bag);
            pPcdbParam->pParam_bag = NULL;
        }
        PCDB_Free(pPcdbParam);
    }

    XDEBUG_APIEXIT_0(0u, "EXIT");
    XDEBUG_EXIT_POINT;

    if(X_ERROR == pcdbStat)
    {
        XDEBUG_LOW_REPORT_0(0u, "PCDB param bag Free failed");
    }

    return pcdbStat;
}


/*---------------------------------------------------------------------*\
 *	Private Functions
\*---------------------------------------------------------------------*/

/*gets the pointer to the 1st character of next word*/
PRVFUNC XSTATUS PCDB_INTL_GetNextWord(XUCHAR **    pInStr)
{
    XDEBUG_DEFINE_FUNC(PCDB_INTL_GetNextWord)

    XSTATUS     pcdbRetStat = X_ERROR;
    XUCHAR*     pTempInStr = *pInStr;
    XUCHAR      cTemp = '\0';

    XDEBUG_APIENTER_1(0u, "%s",*pInStr);
    while('\0' != *pTempInStr)
    {
        cTemp = *pTempInStr;

        if((PCDB_XPUSH_SERIESNAME_DELIM == cTemp) || (PCDB_XPUSH_CHAPTER_DELIM == cTemp) ||
            (PCDB_XPUSH_EPISODE_DELIM == cTemp))
        {
            *pInStr = pTempInStr;
            pcdbRetStat = X_OK;
            break;
        }

        /*look for the next word / starts after a ' ' or '.' or ':' or ','or '\'' */
        if((' ' == cTemp) || ('.' == cTemp) || 
            (':' == cTemp) || (',' == cTemp) || ('\'' == cTemp))
        {
            pTempInStr++;   /*1st character of the next word*/
            *pInStr = pTempInStr;
            pcdbRetStat = X_OK;
            break;
        }

        pTempInStr++;       /*loop till any of the above is reached*/
    }

    if('\0' == *pTempInStr)
    {
        /*reached the end of the result string, match not found*/
        /*this behaviour is not expected*/
        pcdbRetStat = X_ERROR;
    }

    XDEBUG_APIEXIT_1(0u, "%s",*pInStr);
    return pcdbRetStat;
}

PRVFUNC void* PCDB_ResultList_AllocMem(uint32_t    size)
{
    XDEBUG_DEFINE_FUNC(PCDB_ResultList_AllocMem)

    XDEBUG_LOW_REPORT_1(0u, "PCDB - DList Malloc for %lu Bytes", size);
    return PCDB_Malloc(size);
}

PRVFUNC SYSTEM_STATUS PCDB_ResultList_FreeMem(void* ptr)
{
    PCDB_Free(ptr);
    return 0;
}

PRVFUNC int PCDB_ResultList_PrintMsg(char*   msg)
{
    return 0;
}

PRVFUNC int PCDB_ResultList_PrintErr(char*   msg)
{
    return 0;
}
PRVFUNC XSTATUS   PCDB_Prv_Get_Param_Type(
                                  PCDB_PARAM_TYPE param_type,
                                  PARAM_TYPE_QUALIFIER* type_qualifier)
{
    XDEBUG_DEFINE_FUNC(PCDB_Prv_Get_Param_Type)
    XSTATUS pcdb_stat = X_OK;

    switch(param_type)
    {
        case PCDB_PARAM_TYPE_EVENT_NAME:
        case PCDB_PARAM_TYPE_EVENT_SYNOPSIS:
        case PCDB_PARAM_TYPE_LOCATOR_EVENT:
		case PCDB_PARAM_TYPE_DVB_SERIES_LOCATOR:
            
#ifdef XTVSER_FEATURE_XTAG
        case PCDB_PARAM_TYPE_USER_TAG_NAME:
#endif            
            *type_qualifier = PARAM_TYPE_QUALIFIER_STRING;
            break;
        case PCDB_PARAM_TYPE_GENRE:                
        case PCDB_PARAM_TYPE_SUB_GENRE:                
        case PCDB_PARAM_TYPE_START_TIME:               
        case PCDB_PARAM_TYPE_PARENTAL_RATING:      
        case PCDB_PARAM_TYPE_SERIES_ID:
        case PCDB_PARAM_TYPE_SIGNUP_ID:            
        case PCDB_PARAM_TYPE_PROGRAM_ID:
        case PCDB_PARAM_TYPE_LOGICAL_CHANNEL:
        case PCDB_PARAM_TYPE_DOWNLOAD_END_TIME:
        case PCDB_PARAM_TYPE_FED:
        case PCDB_PARAM_TYPE_END_TIME:
        case PCDB_PARAM_TYPE_RECORD_STATUS:
		case PCDB_PARAM_TYPE_PDL_DOWNLOAD_STATUS:
		case PCDB_PARAM_TYPE_REMINDER_STATUS:
		case PCDB_PARAM_TYPE_PDL_CONTENT_TYPE:
		case PCDB_PARAM_TYPE_CONTENT_STATUS:
		case PCDB_PARAM_TYPE_BOOKING_TYPE:
		case PCDB_PARAM_TYPE_BASE_BOOKING_TYPE:
		case PCDB_PARAM_TYPE_BOOKING_SOURCE:
		case PCDB_PARAM_TYPE_PROP_FLAGS:
        case PCDB_PARAM_TYPE_IS_CIRC_NAV_ENABLED:
#ifdef  XTVSER_FEATURE_SIDELOADING_SUPPORT
        case PCDB_PARAM_TYPE_TRANSCODE_PROGRAM_ID:
        case PCDB_PARAM_TYPE_TRANSCODE_BOOKING_STATUS:
        case PCDB_PARAM_TYPE_TRANSCODE_COMPLETION_TIME:
        case PCDB_PARAM_TYPE_TRANSCODE_SESSION_STATE:            
#endif            
#ifdef XTVSER_FEATURE_GROUP_PROP_IN_HDD                        
        case PCDB_PARAM_TYPE_GROUP_SET_ID:
#endif
#ifdef XTVSER_FEATURE_METADATA
        case PCDB_PARAM_TYPE_SEASON_NUMBER:
#endif
		case PCDB_PARAM_TYPE_SERVICE_TYPE_MASK:
        case PCDB_PARAM_TYPE_IS_ARCHIVED_CONTENT:
            *type_qualifier = PARAM_TYPE_QUALIFIER_ULONG;
            break;
        case PCDB_PARAM_TYPE_STREAM_DEFINITION:
        case PCDB_PARAM_TYPE_PPV_STAT:
        case PCDB_PARAM_TYPE_EVENT_TYPE:
        case PCDB_PARAM_TYPE_IS_VIEWED:
        case PCDB_PARAM_TYPE_STRATEGY_SERIES:            
        case PCDB_PARAM_TYPE_IS_SIGNUP_BOOKING_SAVE:            
        case PCDB_PARAM_TYPE_KEEP:
        case PCDB_PARAM_TYPE_IS_EVENT_LOCKED:
        case PCDB_PARAM_TYPE_IS_USER_SHAREABLE:
        case PCDB_PARAM_TYPE_IS_SYSTEM_SHAREABLE:
        case PCDB_PARAM_TYPE_IS_PLAYBACK_RECOMMENDED:
        case PCDB_PARAM_TYPE_EVENT_STATE:         
        case PCDB_PARAM_TYPE_IS_HEP_PURCHASED:
        case PCDB_PARAM_TYPE_IS_SUBSCRIPTION:
        case PCDB_PARAM_TYPE_IS_CLEAR:
        case PCDB_PARAM_TYPE_IS_SFRB:
        case PCDB_PARAM_TYPE_IS_REVIEW_BUFFER:
        case PCDB_PARAM_TYPE_EPG_INFO:
        case PCDB_PARAM_TYPE_IS_BTO:
#ifdef  XTVSER_FEATURE_CSTREAMING_SUPPORT                 
        case PCDB_PARAM_TYPE_IS_STREAMABLE:
#endif                
#ifdef  XTVSER_FEATURE_SIDELOADING_SUPPORT
        case PCDB_PARAM_TYPE_IS_SIDELOADABLE:
#endif    
            *type_qualifier = PARAM_TYPE_QUALIFIER_BITFILED;
            break;
        case PCDB_PARAM_TYPE_OPEN_PARANTHESIS:  
        case PCDB_PARAM_TYPE_CLOSE_PARANTHESIS:
        case PCDB_PARAM_TYPE_COMPARE_OPERANDS:
            *type_qualifier = PARAM_TYPE_QUALIFIER_OPERAND;
            break;
        default:
            pcdb_stat = X_ERROR;
            break;
    }           
    return pcdb_stat;
}

PRVFUNC XSTATUS  PCDB_Utils_Prv_Validate_BitField(
                                      PCDB_PARAMETER_BAG_PARAMETER* pParamBag)
{
    XDEBUG_DEFINE_FUNC(PCDB_Utils_Prv_Validate_BitField)
    XSTATUS pcdb_stat = X_OK;
    XULONG  bit_field_mask = 0;

    XERR_CHECK_RAISE(
                ((PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO == pParamBag->mOperator)||
                (PCDB_PARAMETER_MATH_OPERATOR_NOT_EQUAL_TO == pParamBag->mOperator)),
                pcdb_stat, X_ERROR);
    
    switch(pParamBag->type)
    {
        case PCDB_PARAM_TYPE_STREAM_DEFINITION:
            bit_field_mask = PCDB_PBAG_STREAM_DEF_MASK;
            break;
        case PCDB_PARAM_TYPE_PPV_STAT:
            bit_field_mask = PCDB_PBAG_PPV_STAT_FLAGS_MASK;
            break;
        case PCDB_PARAM_TYPE_EVENT_TYPE:
            bit_field_mask = PCDB_PBAG_EVENT_TYPE_MASK;
            break;
        case PCDB_PARAM_TYPE_IS_VIEWED:
            bit_field_mask = PCDB_SEARCH_PROP_FLAG_IS_VIEWED;
            break;
        case PCDB_PARAM_TYPE_IS_SFRB:
            bit_field_mask = PCDB_SEARCH_PROP_FLAG_IS_SFRB;
            break;
		case PCDB_PARAM_TYPE_IS_REVIEW_BUFFER: 
			bit_field_mask = PCDB_SEARCH_PROP_FLAG_IS_REVIEW_BUFFER; 
			break;
        case PCDB_PARAM_TYPE_STRATEGY_SERIES:
            bit_field_mask = PCDB_SEARCH_PROP_FLAG_VALID_SIGNUP;
            break;
        case PCDB_PARAM_TYPE_IS_SIGNUP_BOOKING_SAVE:
            bit_field_mask = PCDB_SEARCH_PROP_FLAG_SIGNUP_BOOKING_SAVE;
            break;            
        case PCDB_PARAM_TYPE_KEEP:
            bit_field_mask = PCDB_SEARCH_PROP_FLAG_IS_KEEP;
            break;
        case PCDB_PARAM_TYPE_IS_EVENT_LOCKED:
            bit_field_mask = PCDB_SEARCH_PROP_FLAG_IS_LOCKED;
            break;
        case PCDB_PARAM_TYPE_IS_USER_SHAREABLE:
            bit_field_mask = PCDB_SEARCH_PROP_FLAG_IS_USER_SHAREABLE;
            break;
        case PCDB_PARAM_TYPE_IS_SYSTEM_SHAREABLE:
            bit_field_mask = PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE;
            break;
        case PCDB_PARAM_TYPE_IS_PLAYBACK_RECOMMENDED:
            bit_field_mask = PCDB_SEARCH_PROP_FLAG_IS_PLAYBACK_RECOMMENDED;
            break;
        case PCDB_PARAM_TYPE_EVENT_STATE:
            bit_field_mask = PCDB_PBAG_EVENT_STATE_FLAG_MASK;
            break;
        case PCDB_PARAM_TYPE_IS_HEP_PURCHASED:
            bit_field_mask = PCDB_SEARCH_PROP_FLAG_IS_HEP_PURCHASED;
            break;
        case PCDB_PARAM_TYPE_IS_SUBSCRIPTION:
            bit_field_mask = PCDB_SEARCH_PROP_FLAG_IS_SUBSCRIPTION;
            break;
        case PCDB_PARAM_TYPE_IS_CLEAR:
            bit_field_mask = PCDB_SEARCH_PROP_FLAG_IS_CLEAR;
            break;
        case PCDB_PARAM_TYPE_IS_BTO:
            bit_field_mask = PCDB_SEARCH_PROP_FLAG_IS_BTO;
            break;
#ifdef  XTVSER_FEATURE_CSTREAMING_SUPPORT
        case PCDB_PARAM_TYPE_IS_STREAMABLE:
            bit_field_mask = PCDB_SEARCH_PROP_FLAG_IS_STREAMABLE;
            break;
#endif
#ifdef  XTVSER_FEATURE_SIDELOADING_SUPPORT
        case PCDB_PARAM_TYPE_IS_SIDELOADABLE:
            bit_field_mask = PCDB_SEARCH_PROP_FLAG_IS_SIDELOADABLE;
            break;
#endif            
        default:
            bit_field_mask = 0;
            pcdb_stat = X_ERROR;
            break;  
    }
    
    XERR_CHECK_RAISE((0 != (bit_field_mask & pParamBag->data.int_value)), 
                       pcdb_stat, X_ERROR);
    XDEBUG_EXIT_POINT;
    return pcdb_stat;
}

/*TBD: when single wrapper is impemented for DB, this function should be removed*/
PUBFUNC XSTATUS PCDB_Utils_GetResultCount(_in_ PCDB_SESSION_TYPE session_type,_in_ XULONG *prepared_statement,_out_ XUSHORT* count)
{
    XDEBUG_DEFINE_FUNC(PCDB_GetCount)

	XSTATUS                     status = XSTATUS_OK;
   	XSTATUS				        dbStat = X_OK;
    XULONG                      result_count    = 0;

	XDEBUG_APIENTER_0(0u, "ENTRY");

    if((NULL == prepared_statement)|| (status == XSTATUS_ERROR)) {
        status = XSTATUS_ERROR;
    }
    if(PCDB_SESSION_TYPE_UPDATE == session_type)
    {
        status = PCDB_StepUpdateDBStmt(prepared_statement); 
        dbStat = PCDB_ReadColumnUpdateInt(prepared_statement, 
                            0, 
                            (XULONG*)&result_count);
        XERR_CHECK_RAISE((dbStat == X_OK), status, X_ERROR);            
        *count = (XUSHORT)result_count;
        status = PCDB_ResetUpdateDBStmt(prepared_statement);
        if(NULL != prepared_statement)   {
            PCDB_UpdateDB_Finalize(prepared_statement);
            prepared_statement = NULL;
        } 
    }
    else if(PCDB_SESSION_TYPE_SEARCH == session_type) {
        status = PCDB_StepDBStmt(prepared_statement); 
        dbStat = PCDB_ReadColumnInt(prepared_statement, 
                            0, 
                            (XULONG*)&result_count);
        XERR_CHECK_RAISE((dbStat == X_OK), status, X_ERROR);                   
        *count = (XUSHORT)result_count;
        status = PCDB_ResetDBStmt(prepared_statement);
        if(NULL != prepared_statement)   {
            PCDB_DB_Finalize(prepared_statement);
            prepared_statement = NULL;
        }       
    }
    else {     
        XDEBUG_LOW_REPORT_0(0u,"Invalid Session Type specified");
    }
	XDEBUG_APIEXIT_0(0u, "EXIT");
	XDEBUG_EXIT_POINT;
    if(PCDB_SESSION_TYPE_UPDATE == session_type)
    {   
        if(NULL != prepared_statement)
        {
            status = PCDB_ResetUpdateDBStmt(prepared_statement);
            status = PCDB_UpdateDB_Finalize(prepared_statement);
            prepared_statement = NULL;
        }
    }
    else 
    {
        if(NULL != prepared_statement)
        {
            status = PCDB_ResetDBStmt(prepared_statement);
            status = PCDB_DB_Finalize(prepared_statement);
            prepared_statement = NULL;
        }
    }       
	return status;   
}


PUBFUNC XSTATUS PCDB_Utils_GetResultList(_in_ PCDB_SESSION_TYPE session_type,
                                            _in_ PCDB_RESULT_TYPE result_type, 
                                            _in_ XULONG *prepared_statement,
                                            _out_ PCDB_RESULT_SYSTEM_DLIST*  pObject_ids)
{
    XDEBUG_DEFINE_FUNC(PCDB_Utils_GetResultList)

	PCDB_RESULT_LIST_DATA*		resultListData = NULL;
	XSTATUS                     status = XSTATUS_OK;
    XBOOL                       isComplete  = XFALSE;
    XULONG                      int_val = 0;
	XULONG						count		   = 0;

	XDEBUG_APIENTER_0(0u, "ENTRY");    

    if((NULL == prepared_statement)|| (status == XSTATUS_ERROR))
       status = XSTATUS_ERROR;
    while(XFALSE == isComplete)
    {
        if(PCDB_SESSION_TYPE_UPDATE == session_type)
        {
            status = PCDB_StepUpdateDBStmt(prepared_statement); 
        }
        else {
            status = PCDB_StepDBStmt(prepared_statement); 
        }
        if(status == XSTATUS_PCDB_DB_ROW_FETCHED)
        {
            count++;
            resultListData = (PCDB_RESULT_LIST_DATA*)PCDB_Malloc(sizeof(PCDB_RESULT_LIST_DATA));
            if(PCDB_SESSION_TYPE_UPDATE == session_type)
            {
                status = PCDB_ReadColumnUpdateInt(prepared_statement, 0, (XULONG*)&int_val);
            }
            else 
            {
                status = PCDB_ReadColumnInt(prepared_statement, 0, (XULONG*)&int_val);
            }
            switch(result_type) {
                case PCDB_RESULT_TYPE_PROGRAM_ID:
                    resultListData->list_data.prog_id = int_val;
                    break;
                case PCDB_RESULT_TYPE_PROP_ID:
                    resultListData->list_data.prog_id = int_val;
                    break;
                case PCDB_RESULT_TYPE_TRANSCODE_PROGRAM_ID:
                    resultListData->list_data.prog_id = int_val;
                    break;
                default:
                    break;
            }
            status = PCDB_ResultList_AppendNode(resultListData, *pObject_ids);
            XERR_CHECK_RAISE((status == X_OK), status, XSTATUS_LIST_FULL);                    
            //free(resultListData);
        }
        else if(status == XSTATUS_PCDB_DB_DONE)
        {
            isComplete = XTRUE;
            XDEBUG_LOW_REPORT_0(0u,"Finished Creating the list");
        }
        else
        {
            XDEBUG_LOW_REPORT_0(0u,"Error in creating the list");
            isComplete = XTRUE;
            XERR_GO(status == XSTATUS_OK); 
        }
    }
	if(0 == count) {
		status = XSTATUS_ERROR;
    }
	else{
		status = XSTATUS_OK;
	}
	XDEBUG_EXIT_POINT;
    if(XSTATUS_OK != status) {
        XDEBUG_APIEXIT_1(0u, "Returned : %u",status);
    }
    return status;    
}


#ifdef  XTVSER_FEATURE_SIDELOADING_SUPPORT 
PUBFUNC XSTATUS PCDB_DropTranscodeMapTabl(PCDB_SESSION_HANDLE session_handle)
{
    XDEBUG_DEFINE_FUNC(PCDB_DropTranscodeMapTabl)

    XSTATUS 				status = XSTATUS_ERROR;
    PCDB_SEARCH_SESSION*	pSearchSsn = NULL;
    XUSHORT 				consumedCount;
    XUCHAR					mapTableName[SEARCH_TABLE_NAME_SIZE] = {'\0'};
    XCHAR					dropMapTable[PCDB_LEN_128] = {'\0'};
    XULONG* 				dbHandle = NULL;
    XSTATUS 				dbStat = XSTATUS_ERROR;
    
    XERR_CHECK_RAISE((XSTATUS_OK == PCDB_CLIENT_GetSearchSession(session_handle, &pSearchSsn)),
                      status, X_ERROR);

    dbStat = PCDB_GetDBHandle(PCDB_DB_TYPE_CATALOG, &dbHandle);
    XERR_CHECK_RAISE((dbStat == XSTATUS_OK), status, X_ERROR);
    
    consumedCount = sprintf(mapTableName,"map_tbl_%x",(unsigned int)(pSearchSsn->hSessionHandle));
    consumedCount = sprintf(dropMapTable,"DROP TABLE %s;", mapTableName);
    status = PCDB_QueryDB(dbHandle, dropMapTable, NULL, NULL, NULL);

    XDEBUG_EXIT_POINT;
    return status;
}

/*=======================================================================*/

XSTATUS PCDB_GetTransProgIds(_in_ const PCDB_SEARCH_SESSION*    pSearchSsn, 
                             _in_ const XPROGRAM_ID         program_id,
                             _in_ XULONG* ctlgDbHndl)
{
    XDEBUG_DEFINE_FUNC(PCDB_GetTransProgIds)
                
    XSTATUS pcdbStat = XSTATUS_ERROR;
    XSTATUS dbStat   = XSTATUS_ERROR;
    PCDB_RETRIEVE_COUNT retrieve_count;
    XUSHORT         consumedCount;
    XUCHAR          mapTableName[SEARCH_TABLE_NAME_SIZE] = {'\0'};
    XCHAR           selectQuery[PCDB_LEN_128] = {'\0'};
    XULONG*		    preparedSelctStmt = NULL;
    XUSHORT         transCount = 0;
	XPROGRAM_ID     prog_Id = XPROGRAM_ID_ILLEGAL;
    XULONG          index_itr;
    XBOOL           error_case = XFALSE;
    
    XERR_CHECK_RAISE((NULL != pSearchSsn),pcdbStat, XSTATUS_PARAM_ERROR); 
    
    XDEBUG_APIENTER_2(0u, "Session Handle %lu, Prog Id = %lu",pSearchSsn->hSessionHandle, program_id);
    
    /* To get the count of transcode items corresponding to a record program ID */
    if(pSearchSsn->session_flags & PCDB_SESSION_FLAG_TRANSCODE_AVAILABLE)
    {
        consumedCount = sprintf(mapTableName,"map_tbl_%x",(unsigned int)(pSearchSsn->hSessionHandle));
        consumedCount = sprintf(selectQuery,"SELECT COUNT(transId) from %s where recpId = %d;",mapTableName,program_id);
    }
    else
    {
        consumedCount = sprintf(selectQuery,"SELECT COUNT(tpId) from transcode_tbl where srcpId = %d;",program_id);
    }        
    pcdbStat = PCDB_PrepareDBStmt(ctlgDbHndl, selectQuery, strlen(selectQuery),
                                                    &preparedSelctStmt, (void*) 0);

    XERR_CHECK_RAISE(((NULL != preparedSelctStmt)&&(pcdbStat != XSTATUS_ERROR)),
                        pcdbStat, XSTATUS_PARAM_ERROR);


    dbStat = PCDB_StepDBStmt(preparedSelctStmt);

    if(XSTATUS_PCDB_DB_ROW_FETCHED == dbStat)
    {
        dbStat = PCDB_ReadColumnInt(preparedSelctStmt,0, (XULONG*)&transCount);
        XDEBUG_LOW_REPORT_2(0u,"Record Program ID = %d Transcode count = %d",program_id,transCount);
    }

    if(NULL != preparedSelctStmt)
    {
        PCDB_DB_Finalize(preparedSelctStmt);
        preparedSelctStmt = NULL;
    }

    error_case = ((0 == transCount) && (pSearchSsn->session_flags & PCDB_SESSION_FLAG_TRANSCODE_AVAILABLE));

    XERR_CHECK_RAISE((XFALSE == error_case),
                      pcdbStat,
                      X_ERROR);

     pSearchSsn->resElement.pvr_resultElement->transProgHandleList.transProgCount = transCount;
                
    memset(selectQuery,'\0',PCDB_LEN_128);

    /*Check whether result elements has transocded entities, if so get the transcode prog id list from mapping table*/
    if(pSearchSsn->session_flags & PCDB_SESSION_FLAG_TRANSCODE_AVAILABLE)
    {
        consumedCount = sprintf(selectQuery,"SELECT transId FROM %s WHERE recpId = %d;",mapTableName,program_id);
    }
    else
    {
        consumedCount = sprintf(selectQuery,"SELECT tpId FROM transcode_tbl WHERE srcpId = %d;",program_id);
    }
    pcdbStat = PCDB_PrepareDBStmt(ctlgDbHndl, selectQuery, strlen(selectQuery),
                                                    &preparedSelctStmt, (void*) 0);

    XERR_CHECK_RAISE(((NULL != preparedSelctStmt)&&(pcdbStat != XSTATUS_ERROR)),
                        pcdbStat, XSTATUS_PARAM_ERROR);


    for(index_itr = 0; index_itr < transCount; index_itr++)
    {
        dbStat = PCDB_StepDBStmt(preparedSelctStmt);
        if(XSTATUS_PCDB_DB_ROW_FETCHED == dbStat)		
        {
            XDEBUG_LOW_REPORT_0(0u, "pcdbif_pvr:Row is fetched");
            dbStat = PCDB_ReadColumnInt(preparedSelctStmt,0, &prog_Id);

            pcdbStat = PCDB_WRAP_CATALOG_FindById(pSearchSsn->sessionCatHandle,
				(XULONG*)&pSearchSsn->resElement.pvr_resultElement->transProgHandleList.transProgHandles[index_itr],
				prog_Id);
			
            XERR_CHECK_RAISE((dbStat == X_OK), pcdbStat, X_ERROR);
        }
        else if(XSTATUS_PCDB_DB_DONE == dbStat)
        {
            XDEBUG_LOW_REPORT_0(0u, "pcdbif_pvr:completed retrieving all the rows");
			dbStat = PCDB_ResetDBStmt(preparedSelctStmt);
			if(dbStat != X_OK)
            {
                XDEBUG_LOW_REPORT_0(0u, "pcdbif_pvr: Reset DB Failed");
                pcdbStat = X_ERROR;
			}
            
            PCDB_DB_Finalize(preparedSelctStmt);
            preparedSelctStmt = NULL;
            break;
        }
    }

    XDEBUG_EXIT_POINT;    
    if(NULL != preparedSelctStmt)
    {
        PCDB_DB_Finalize(preparedSelctStmt);
        preparedSelctStmt = NULL;
    }

    return pcdbStat;
}

PUBFUNC XSTATUS PCDB_GetSignupTranscodeProfileIDs(_in_ const PCDB_SEARCH_SESSION*    pSearchSsn)
{
    XDEBUG_DEFINE_FUNC(PCDB_GetSignupTranscodeProfileIDs)

    XSTATUS                 pcdbStat = XSTATUS_ERROR;
    XSIGNUP_HANDLE          signup_handle = {0,0};    
    XUSHORT                 itr = 0;
	XULONG                  profileID = TRANSCODE_PROFILE_ILLEGAL;    

    XERR_CHECK_RAISE((NULL != pSearchSsn),pcdbStat, XSTATUS_PARAM_ERROR); 
    XERR_CHECK_RAISE((NULL != pSearchSsn->resElement.pvr_resultElement),pcdbStat, XSTATUS_PARAM_ERROR); 
    XDEBUG_APIENTER_1(0u, "Session Handle %lu ",pSearchSsn->hSessionHandle);
    
    XDEBUG_LOW_REPORT_2(0u, "signuphandle_id = %lu Program Id = %lu",pSearchSsn->resElement.pvr_resultElement->signuphandle_id,
        pSearchSsn->resElement.pvr_resultElement->program_id);

    pcdbStat = XSIGNUP_FindById(PCDB_SignupHandle,&signup_handle,
                                pSearchSsn->resElement.pvr_resultElement->signuphandle_id);
    if(XSTATUS_OK != pcdbStat)
    {
        XDEBUG_LOW_REPORT_0(0u, "xsignup_FindById failed");
    }
    else {
        pcdbStat = XSIGNUP_GetTranscodeProfiles (
                    PCDB_SignupHandle,
                    signup_handle,
                    pSearchSsn->resElement.pvr_resultElement->transcodeSignupProfiles.transcode_profiles,
                    &pSearchSsn->resElement.pvr_resultElement->transcodeSignupProfiles.count);
        if(XSTATUS_OK != pcdbStat)
        {
            XDEBUG_LOW_REPORT_1(0u, "XSIGNUP_GetPropData failed for signup:%d",signup_handle.id);        
        }
    }
    XDEBUG_EXIT_POINT;

    return pcdbStat;


}

/*=======================================================================*/
#endif /*XTVSER_FEATURE_SIDELOADING_SUPPORT*/

#ifdef XTVSER_FEATURE_XTAG
XSTATUS PCDB_GetTagHandles(_in_ const PCDB_SEARCH_SESSION*  pSearchSsn, 
                             _in_ const XPROGRAM_ID         program_id,
                             _in XULONG* ctlgDbHndl)
        {       
    XDEBUG_DEFINE_FUNC(PCDB_GetTagHandles)

    XSTATUS                 status = XSTATUS_ERROR;
    PCDB_SEARCH_SESSION*    pSearchSsn = NULL;
    XUCHAR                  selectQuery[PCDB_LEN_128] = {'\0'};
    XULONG*		            preparedSelctStmt = NULL;
    XUSHORT                 consumedCount = 0;
    XSTATUS                 dbStat = XSTATUS_ERROR;
    XULONG                  tag_lb = 0;
    XULONG                  tag_ub = 0;
    XULONG                  shift_val = 1;
    XUSHORT                 itr = 0;

    
    XERR_CHECK_RAISE((NULL != pSearchSsn),status, XSTATUS_PARAM_ERROR); 
    XERR_CHECK_RAISE((NULL != pSearchSsn->resElement.pvr_resultElement),status, XSTATUS_PARAM_ERROR); 
    
    XDEBUG_APIENTER_2(0u, "Session Handle %lu, Prog Id = %lu",pSearchSsn->hSessionHandle, program_id);
    

    consumedCount = sprintf((char*)selectQuery,"SELECT %s,%s from %s WHERE %s = %d;",
                                PCDB_Get_Schema_field(PCDB_CTLG_TABLE_TAG_INFO_LB),
                                PCDB_Get_Schema_field(PCDB_CTLG_TABLE_TAG_INFO_UB),
                                schema_table_name,
                                PCDB_Get_Schema_field(PCDB_CTLG_TABLE_PROG_ID),
                                (int)program_id);


    status = PCDB_PrepareDBStmt(ctlgDbHndl, selectQuery, strlen(selectQuery),
                                                    &preparedSelctStmt, (void*) 0);

    XERR_CHECK_RAISE(((NULL != preparedSelctStmt)&&(status != XSTATUS_ERROR)),
                        status, XSTATUS_PARAM_ERROR);

    dbStat = PCDB_StepDBStmt(preparedSelctStmt);

    if(XSTATUS_PCDB_DB_ROW_FETCHED == dbStat)       
    {
        dbStat = PCDB_ReadColumnInt(preparedSelctStmt,
                0, 
                (XULONG*)&tag_lb);
        XERR_CHECK_RAISE((dbStat == XSTATUS_OK), status, XSTATUS_ERROR);
        dbStat = PCDB_ReadColumnInt(preparedSelctStmt,
                1, 
                (XULONG*)&tag_ub);
        XERR_CHECK_RAISE((dbStat == XSTATUS_OK), status, XSTATUS_ERROR);
        XDEBUG_LOW_REPORT_2(0u, "tag_lb = %u and tag_ub = %u fetched",tag_lb,tag_ub);
        if(0 != tag_lb)
        {
            for(itr = 0 ; itr < 32 ; itr++)
            {
                if(0 != (tag_lb & shift_val))
                {
                   pSearchSsn->resElement.pvr_resultElement->tag_result.tag_hdl[pSearchSsn->resElement.pvr_resultElement->tag_result.count] = itr;
                   pSearchSsn->resElement.pvr_resultElement->tag_result.count++; 
                }
                shift_val = shift_val << 1;

            }
        }

        shift_val = 1;

        if(0 != tag_ub)
        {
            for(itr = 0 ; itr < 32 ; itr++)
            {
                if(0 != (tag_ub & shift_val))
                {
                   pSearchSsn->resElement.pvr_resultElement->tag_result.tag_hdl[pSearchSsn->resElement.pvr_resultElement->tag_result.count] = 32 + itr;
                   pSearchSsn->resElement.pvr_resultElement->tag_result.count++; 
        }
                shift_val = shift_val << 1;

    }
        }       
    
    }
    else if(XSTATUS_PCDB_DB_DONE == dbStat)
    {
       XDEBUG_LOW_REPORT_0(0u,"No rows fetched for the corresponding program ID");
    }    
    
    dbStat = PCDB_ResetDBStmt(preparedSelctStmt);

    XDEBUG_EXIT_POINT;

    if(NULL != preparedSelctStmt)
    {
        PCDB_DB_Finalize(preparedSelctStmt);
        preparedSelctStmt = NULL;
    }
    return status;
}

#endif

/*=========================================================================*/


