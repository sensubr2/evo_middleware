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
*  Task/Module Name     : GSA LOCALSI Plug-In
*  File Name            : localsi_plugin_util.c
*  Originated           : 08 - 25 - 2014
*
*  Description          : This File exposes the util interfaces to be by plugin
*
*
******************************************************************************/
/* private include files */
#include "localsi_plugin_prv.h"
#include "localsi_plugin_util.h"
#include "memman_common.h"
#include "memman_api.h"
#include "memman.h"

/* Unicode will have 2 bytes null termination*/
#define FIND_NULL_CHAR_LENGTH(type) (type == DVB_UNICODE_PRE ? (2): (1))

static MEMMAN_API_MemoryPoolHandle *f_localsi_plugin_pool_handle;

static SYSTEMUTIL_CTX_Context f_localsi_plugin_context;

static SYSTEMUTIL_THR_Mutex_t f_localsi_plugin_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;

DIAG_LOG_uiSegmentId_t f_localsi_plugin_segment_id;

static SYSTEM_STATUS LOCALSI_PLUGIN_InitDiag(void);
static SYSTEM_STATUS LOCALSI_PLUGIN_TermDiag(void);
static STATUS LOCALSI_PLUGIN_GetISO639LangAndSystemStringEncodingType(ULONG lang_code,
                SYSTEMSTRING_Encoding *str_encod, SYSTEMLANG_ISO639 *str_lang);
static STATUS LOCALSI_PLUGIN_GetSystemStringProperties(UBYTE *encoded_string, SYSTEMSTRING_Encoding *str_encod,
               SYSTEMLANG_ISO639 *str_lang, ULONG *lang_code_length);

/*===========================================================================*/
/**
 * \brief LOCALSI_PLUGIN_InitDiag
 *
 * \param[in] void.
 *
 * \return #DIAG_LOG_STATUS_SUCCESS - Diag registered successfully.
 * \return #DIAG_LOG_STATUS_FAILURE - Failed to register.
 *
 */
/*===========================================================================*/
static SYSTEM_STATUS LOCALSI_PLUGIN_InitDiag(void)
{
    SYSTEM_STATUS status = DIAG_LOG_STATUS_FAILURE;

    LOCALSI_PLUGIN_ENTER("LOCALSI_PLUGIN_InitDiag");

    if(DIAG_LOG_STATUS_SUCCESS != (status = DIAG_LOG_Init()))
    {
        LOCALSI_PLUGIN_ERROR(("DIAG_LOG_Init Failed"));
    }
    else if(DIAG_LOG_STATUS_SUCCESS != (status = DIAG_LOG_RegisterTraceSegment(
                                            (const char*)LOCALSI_PLUGIN_NAME, /* GSA LOCALSI PLUGIN */
                                            0,
                                            NULL,
                                            &f_localsi_plugin_segment_id)))
    {
        LOCALSI_PLUGIN_ERROR(("DIAG_LOG_RegisterTraceSegment Failed"));
    }
    LOCALSI_PLUGIN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : LOCALSI_PLUGIN_TermDiag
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
static SYSTEM_STATUS LOCALSI_PLUGIN_TermDiag(void)
{
    SYSTEM_STATUS status = DIAG_LOG_STATUS_FAILURE;

    LOCALSI_PLUGIN_ENTER("LOCALSI_PLUGIN_TermDiag");

    if(DIAG_LOG_STATUS_SUCCESS != (status = DIAG_LOG_UnregisterTraceSegment(f_localsi_plugin_segment_id)))
    {
        LOCALSI_PLUGIN_ERROR(("DIAG_LOG_UnregisterTraceSegment Failed 0x%X", status));
    }
    else if(DIAG_LOG_STATUS_SUCCESS != (status = DIAG_LOG_Term()))
    {
        LOCALSI_PLUGIN_ERROR(("DIAG_LOG_Term Failed 0x%X", status));
    }

    LOCALSI_PLUGIN_EXIT(status);

    return status;
}

static STATUS LOCALSI_PLUGIN_GetISO639LangAndSystemStringEncodingType(ULONG lang_code,
                SYSTEMSTRING_Encoding *str_encod, SYSTEMLANG_ISO639 *str_lang)
{
    STATUS status = OK;

    LOCALSI_PLUGIN_ENTER("LOCALSI_PLUGIN_GetISO639LangAndSystemStringEncodingType");

    switch (lang_code)
    {
        case LANG_CODE_ISO_8859_1:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_ENGLISH;
            *str_encod = SYSTEMSTRING_ENCODING_ISO_8859_1;
            break;
        case LANG_CODE_ISO_8859_2:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_ENGLISH;
            *str_encod = SYSTEMSTRING_ENCODING_ISO_8859_2;
            break;
        case LANG_CODE_ISO_8859_3:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_ENGLISH;
            *str_encod = SYSTEMSTRING_ENCODING_ISO_8859_3;
            break;
        case LANG_CODE_ISO_8859_4:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_ENGLISH;
            *str_encod = SYSTEMSTRING_ENCODING_ISO_8859_4;
            break;
        case LANG_CODE_ISO_6937_DVB:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_ENGLISH;
            *str_encod = SYSTEMSTRING_ENCODING_ISO_6937_DVB;
            break;
        case DVB_CYRILLIC_PRE:
        case LANG_CODE_ISO_8859_5:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_RUSSIAN;
            *str_encod = SYSTEMSTRING_ENCODING_ISO_8859_5;
            break;
        case DVB_ARABIC_PRE:
        case LANG_CODE_ISO_8859_6:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_NONE; /*arabic*/
            *str_encod = SYSTEMSTRING_ENCODING_ISO_8859_6;
            break;
        case DVB_GREEK_PRE:
        case LANG_CODE_ISO_8859_7:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_NONE;/*greek*/
            *str_encod = SYSTEMSTRING_ENCODING_ISO_8859_7;
            break;
        case DVB_HEBREW_PRE:
        case LANG_CODE_ISO_8859_8:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_HEBREW;
            *str_encod = SYSTEMSTRING_ENCODING_ISO_8859_8;
            break;
        case DVB_LATIN5_PRE:
        case LANG_CODE_ISO_8859_9:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_ENGLISH;
            *str_encod = SYSTEMSTRING_ENCODING_ISO_8859_9;
            break;
        case DVB_LATIN6_PRE:
        case LANG_CODE_ISO_8859_a:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_ENGLISH;
            *str_encod = SYSTEMSTRING_ENCODING_ISO_8859_10;
            break;
        case DVB_THAI_PRE:
        case LANG_CODE_ISO_8859_b:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_NONE; /*thai*/
            *str_encod = SYSTEMSTRING_ENCODING_ISO_8859_11;
            break;
        case DVB_INDIAN_PRE:
        case DVB_LATIN7_PRE:
        case LANG_CODE_ISO_8859_d:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_NONE; /*baltic*/
            *str_encod = SYSTEMSTRING_ENCODING_ISO_8859_13;
            break;
        case DVB_CELTIC_PRE:
        case LANG_CODE_ISO_8859_e:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_NONE; /*celtic*/
            *str_encod = SYSTEMSTRING_ENCODING_ISO_8859_14;
            break;
        case DVB_LATIN9_PRE:
        case LANG_CODE_ISO_8859_f:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_NONE; /*Western European*/
            *str_encod = SYSTEMSTRING_ENCODING_ISO_8859_15;
            break;
        case DVB_UNICODE_PRE:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_NONE; /*BMP(Unicode)*/
            *str_encod = SYSTEMSTRING_ENCODING_ISO_10646_1;
            break;
        case DVB_KOREAN_PRE:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_KOREAN; /*Korean*/
            *str_encod = SYSTEMSTRING_ENCODING_KSC5601_1987;
            break;
        case DVB_GB2312_PRE:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_NONE; /*Simplified Chinese*/
            *str_encod = SYSTEMSTRING_ENCODING_GB_2312_1980;
            break;
        case DVB_BIG5_TRADITIONAL_CHINESE_PRE:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_NONE; /*Traditional Chinese*/
            *str_encod = SYSTEMSTRING_ENCODING_BIG5_10646_1;
            break;
        case DVB_UTF8_PRE:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_NONE;
            *str_encod = SYSTEMSTRING_ENCODING_UTF8_10646_1;
            break;
        default:
            LOCALSI_PLUGIN_ERROR(("Unhandled Language code: 0x0%x", lang_code));
            status = ERROR;
            break;
    }

    LOCALSI_PLUGIN_INFO(("Language: 0x0%x Encoding: %ld, status: %d",*str_lang, *str_encod, status));
    LOCALSI_PLUGIN_EXIT(status);

    return status;
}

static STATUS LOCALSI_PLUGIN_GetSystemStringProperties(UBYTE *encoded_string, SYSTEMSTRING_Encoding *str_encod,
               SYSTEMLANG_ISO639 *str_lang, ULONG *lang_code_length)
{
    ULONG language_code = 0;
    STATUS status = ERROR;

    if ((DVB_CYRILLIC_PRE <= encoded_string[0]) && (DVB_LAST_PRE >= encoded_string[0]))
    {
        /* If first byte is 0x10 in that case it is a 3 byte language code. This is as per the A4 table
           given in DVB specification */
        if (DVB_8859_EXT_PRE == encoded_string[0]) {
            language_code = encoded_string[0];
            language_code <<= SHIFT_BYTE;
            (*lang_code_length)++;
            language_code |= encoded_string[*lang_code_length];
            language_code <<= SHIFT_BYTE;
            (*lang_code_length)++;
        }
        language_code |= encoded_string[*lang_code_length];
        (*lang_code_length)++;
    }

    status = LOCALSI_PLUGIN_GetISO639LangAndSystemStringEncodingType(language_code, str_encod, str_lang);

    return status;
}

SYSTEM_STATUS LOCALSI_PLUGIN_INT_Init(void)
{
    SYSTEM_STATUS status = MEMMAN_API_STATUS_FAILURE;

    LOCALSI_PLUGIN_ENTER("LOCALSI_PLUGIN_INT_Init");

    if(DIAG_LOG_STATUS_SUCCESS != (status = LOCALSI_PLUGIN_InitDiag()))
    {
        LOCALSI_PLUGIN_ERROR(("LOCALSI_PLUGIN_InitDiag Failed 0x%X", status));
    }
    else if(SYSTEMSTRING_STATUS_OK != (status = SYSTEMSTRING_Init()))
    {
        LOCALSI_PLUGIN_ERROR(("SYSTEMSTRING_Init Failed 0x%X", status));
    }
    else if(SYSTEMUTIL_STATUS_OK != (status = LOCALSI_PLUGIN_MutexInit()))
    {
        LOCALSI_PLUGIN_ERROR(("LOCALSI_PLUGIN_MutexInit Failed 0x%X", status));
    }
    else if(MEMMAN_API_STATUS_OK != (status = MEMMAN_API_Init()))
    {
        LOCALSI_PLUGIN_ERROR(("MEMMAN_API_Init Failed 0x%X", status));
    }
    else if(SYSTEMUTIL_STATUS_OK != (status = SYSTEMUTIL_DLIST_Init()))
    {
        LOCALSI_PLUGIN_ERROR(("SYSTEMUTIL_DLIST_Init Failed 0x%X", status));
    }
    else
    {
        /* Create Pool */
        status = MEMMAN_API_MemoryPoolCreateFixedSizeP(
                                              &f_localsi_plugin_pool_handle,
                                              LOCALSI_PLUGIN_POOL_NAME,
                                              NULL,
                                              LOCALSI_PLUGIN_POOL_SIZE);
        if((MEMMAN_API_STATUS_OK != status) && (MEMMAN_API_STATUS_POOL_EXISTS != status))
        {
            LOCALSI_PLUGIN_ERROR(("MEMMAN_API_MemoryPoolCreateFixedSizeP Failed 0x%X", status));
        }
#ifdef ENABLE_GSA_LOCALSIPLUGIN_MEMORY_STATS
        else
        {
            LOCALSI_PLUGIN_UTIL_Print_MemoryStats(__FUNCTION__, __LINE__);
        }
#endif
        /* Create SYSTEMUTIL context */
        if(SYSTEMUTIL_STATUS_OK != (status = SYSTEMUTIL_CTX_ContextCreate(&f_localsi_plugin_context,
                                                                LOCALSI_PLUGIN_Malloc,
                                                                LOCALSI_PLUGIN_Free,
                                                                NULL,
                                                                NULL)))
        {
            LOCALSI_PLUGIN_ERROR(("SYSTEMUTIL_CTX_ContextCreate Failed 0x%X", status));
        }
    }

    LOCALSI_PLUGIN_EXIT(status);
    return status;
}

void LOCALSI_PLUGIN_INT_Term(void)
{
    SYSTEM_STATUS status = MEMMAN_API_STATUS_FAILURE;

    LOCALSI_PLUGIN_ENTER("LOCALSI_PLUGIN_INT_Term");

#ifdef ENABLE_GSA_LOCALSIPLUGIN_MEMORY_STATS
        LOCALSI_PLUGIN_UTIL_Print_MemoryStats(__FUNCTION__, __LINE__);
#endif
    if(DIAG_LOG_STATUS_SUCCESS != (status = LOCALSI_PLUGIN_TermDiag()))
    {
        LOCALSI_PLUGIN_ERROR(("LOCALSI_PLUGIN_TermDiag Failed 0x%X", status));
    }
    else if(SYSTEMSTRING_STATUS_OK != (status = SYSTEMSTRING_Term()))
    {
        LOCALSI_PLUGIN_ERROR(("SYSTEMSTRING_Term Failed 0x%X", status));
    }
    else if(SYSTEMUTIL_STATUS_OK != (status = LOCALSI_PLUGIN_MutexDestroy()))
    {
        LOCALSI_PLUGIN_ERROR(("LOCALSI_PLUGIN_MutexDestroy Failed 0x%X", status));
    }
    else if(MEMMAN_API_STATUS_OK != (status = MEMMAN_API_MemoryPoolDestroyP(f_localsi_plugin_pool_handle)))
    {
        LOCALSI_PLUGIN_ERROR(("MEMMAN_API_MemoryPoolDestroyP Failed 0x%X", status));
    }
    else if(MEMMAN_API_STATUS_OK != (status = MEMMAN_API_Term()))
    {
        LOCALSI_PLUGIN_ERROR(("MEMMAN_API_Term Failed 0x%X", status));
    }
    else if(SYSTEMUTIL_STATUS_OK != (status = SYSTEMUTIL_DLIST_Term()))
    {
        LOCALSI_PLUGIN_ERROR(("SYSTEMUTIL_DLIST_Term Failed 0x%X", status));
    }
    else if(SYSTEMUTIL_STATUS_OK != (status = SYSTEMUTIL_CTX_ContextDestroy(f_localsi_plugin_context)))
    {
        LOCALSI_PLUGIN_ERROR(("SYSTEMUTIL_CTX_ContextDestroy Failed 0x%X", status));
    }
    else
    {
        LOCALSI_PLUGIN_INFO(("LOCALSI_PLUGIN_INT_Term Success"));
    }

#ifdef ENABLE_GSA_LOCALSIPLUGIN_MEMORY_STATS
        LOCALSI_PLUGIN_UTIL_Print_MemoryStats(__FUNCTION__, __LINE__);
#endif
    LOCALSI_PLUGIN_EXIT(status);
}

void* LOCALSI_PLUGIN_Malloc(uint32_t size)
{
    void *mem_ptr = NULL;
    LOCALSI_PLUGIN_ENTER("LOCALSI_PLUGIN_Malloc");

    mem_ptr = MEMMAN_API_AllocStaticP(
                                f_localsi_plugin_pool_handle,
                                size);
#ifdef ENABLE_GSA_LOCALSIPLUGIN_MEMORY_STATS
    LOCALSI_PLUGIN_UTIL_Print_MemoryStats(__FUNCTION__, __LINE__);
#endif
    if( mem_ptr )
    {
        memset(mem_ptr, 0U, size);
    }
    LOCALSI_PLUGIN_EXIT(mem_ptr);
    return mem_ptr;
}

SYSTEM_STATUS LOCALSI_PLUGIN_Free(void* ptr)
{
    SYSTEM_STATUS status = MEMMAN_API_STATUS_FAILURE;

    LOCALSI_PLUGIN_ENTER("LOCALSI_PLUGIN_Free");

    status = MEMMAN_API_FreeStaticP(f_localsi_plugin_pool_handle, ptr);
#ifdef ENABLE_GSA_LOCALSIPLUGIN_MEMORY_STATS
        LOCALSI_PLUGIN_UTIL_Print_MemoryStats(__FUNCTION__, __LINE__);
#endif
    if(status==MEMMAN_API_STATUS_OK)
    {
        ptr = NULL;
    }

    LOCALSI_PLUGIN_EXIT(status);

    return status;
}

STATUS LOCALSI_PLUGIN_ResultListCreate(SYSTEMUTIL_DLIST_List_t* dlist)
{
    STATUS stat = NOT_OK;

    LOCALSI_PLUGIN_ENTER("LOCALSI_PLUGIN_ResultListCreate");
    /* Create list */
    if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_DLIST_Create(
                        (SYSTEMUTIL_DLIST_List_t*)dlist,
                        f_localsi_plugin_context,
                        SYSTEMUTIL_DLIST_COUNT_T_MAX))
    {
        stat = OK;
    }

    LOCALSI_PLUGIN_EXIT(stat);
    return stat;
}

STATUS LOCALSI_PLUGIN_ResultListAppendNode(void* data, SYSTEMUTIL_DLIST_List_t dlist)
{
    STATUS status = NOT_OK;
    SYSTEM_STATUS dlist_status = SYSTEMUTIL_STATUS_OK;
    SYSTEMUTIL_DLIST_ListNode_t lnode;

    LOCALSI_PLUGIN_ENTER("LOCALSI_PLUGIN_ResultListAppendNode");

    dlist_status = SYSTEMUTIL_DLIST_NodeCreate((SYSTEMUTIL_DLIST_ListNode_t*)(&lnode),
                                                   f_localsi_plugin_context, data);
    if (SYSTEMUTIL_STATUS_OK == dlist_status)
    {
        dlist_status = SYSTEMUTIL_DLIST_Append((SYSTEMUTIL_DLIST_List_t)dlist,
                              (SYSTEMUTIL_DLIST_ListNode_t)lnode);
        if (SYSTEMUTIL_STATUS_OK == dlist_status)
        {
            status = OK;
        }
        else
        {
            LOCALSI_PLUGIN_INFO(("Destroying node as SYSTEMUTIL_DLIST_Append FAILED %d",dlist_status));
            SYSTEMUTIL_DLIST_NodeDestroy((SYSTEMUTIL_DLIST_ListNode_t)lnode);
        }
    }
    LOCALSI_PLUGIN_EXIT(status);
    return status;
}


STATUS LOCALSI_PLUGIN_UtilsGetSystemString(SYSTEMSTRING_Handle sm_string,
                                        SYSTEMSTRING_Encoding* encoding,
                                        SYSTEMLANG_ISO639* language,
                                        ULONG u32MaxLength,
                                        UBYTE** buffer)
{
    STATUS return_status = NOT_OK;
    uint32_t length = 0;
    SYSTEM_STATUS stat;

    LOCALSI_PLUGIN_ENTER("LOCALSI_PLUGIN_UtilsGetSystemString");

    *buffer = NULL;

    stat = SYSTEMSTRING_GetEncoding(sm_string, (SYSTEMSTRING_Encoding*) encoding);
    if (SYSTEMSTRING_STATUS_OK == stat)
    {
       stat = SYSTEMSTRING_GetLanguage(sm_string, (SYSTEMLANG_ISO639*) language);
       if (SYSTEMSTRING_STATUS_OK == stat)
       {
           stat = SYSTEMSTRING_GetByteLength(sm_string, *encoding, &length);
           if (SYSTEMSTRING_STATUS_OK == stat)
           {
               if (0U != length)
               {
                   *buffer = (UBYTE*) LOCALSI_PLUGIN_Malloc(length + 1);
                   if(NULL != *buffer)
                   {
                       stat = SYSTEMSTRING_GetBytes(sm_string, *encoding, u32MaxLength, &length, *buffer);
                       if (SYSTEMSTRING_STATUS_OK == stat)
                       {
                           *(*buffer + length) = '\0';
                       }
                       LOCALSI_PLUGIN_INFO(("SYSTEM string retrieved buffer is %s", *buffer));
                       return_status = OK;
                   }
               }
           }
       }
    }
    if((OK != return_status) && (NULL != *buffer))
    {
        LOCALSI_PLUGIN_Free(*buffer);
    }
    LOCALSI_PLUGIN_EXIT(return_status);
    return return_status;
}

STATUS LOCALSI_PLUGIN_UtilsGetUtf8String(UBYTE *encoded_string, SYSTEMLANG_ISO639 *str_lang,
                                         uint8_t **utf8_string,
                                         uint16_t *utf8_str_length)
{
    STATUS                  status = NOT_OK;
    SYSTEM_STATUS           sys_status = SYSTEMLANG_STATUS_INVALIDPARAM;
    SYSTEMSTRING_Handle     string_handle = SYSTEMSTRING_NULL_HANDLE;
    ULONG                   buff_length = 0;
    ULONG                   str_length = 0;
    ULONG                   lang_code_length = 0;
    SYSTEMSTRING_Encoding str_encod = SYSTEMSTRING_ENCODING_UNDEF;

    LOCALSI_PLUGIN_ENTER("LOCALSI_PLUGIN_UtilsGetUtf8String");

    if((NULL == encoded_string) || (SYSTEMLANG_NONE == str_lang))
    {
        sys_status = SYSTEMLANG_STATUS_INVALIDPARAM;
    }
    else
    {
        status = LOCALSI_PLUGIN_GetSystemStringProperties(encoded_string, &str_encod, str_lang, &lang_code_length);
        if(OK == status)
        {
            status = APIStrLen(encoded_string, (USHORT*)&buff_length);
            if(OK == status)
            {
                /* Removing language code length and NULL terminated character length from buff_length, because null termination is not required for UTF8 string */
                buff_length = buff_length - lang_code_length - FIND_NULL_CHAR_LENGTH(encoded_string[0]);
                sys_status = SYSTEMSTRING_CreateLong(encoded_string+lang_code_length, (uint16_t)buff_length,
                                      str_encod, *str_lang, TRUE, &string_handle);
            }
            else
            {
                status = NOT_OK;
                LOCALSI_PLUGIN_ERROR(("SYSTEMSTRING_CreateLong failed [%d]",status));
            }
        }
        else
        {
            LOCALSI_PLUGIN_ERROR(("LOCALSI_PLUGIN_GetSystemStringProperties failed [%d]",status));
        }

        if ((SYSTEMSTRING_STATUS_OK == sys_status) && (SYSTEMSTRING_NULL_HANDLE != string_handle))
        {
            sys_status = SYSTEMSTRING_GetByteLength(string_handle,
                      SYSTEMSTRING_ENCODING_UTF8, (uint32_t*)&buff_length);

            if ((0 != buff_length) && (SYSTEMSTRING_STATUS_OK == sys_status))
            {
                if(buff_length > 0xFFFF) /*maximum supported while creating system string is max(USHORT)*/
                {
                    buff_length = 0xFFFF;
                }
                /* Allocates memory for the utf8 string. */
                *utf8_string = (UBYTE *)LOCALSI_PLUGIN_Malloc(buff_length * sizeof(UBYTE));
                if (NULL != *utf8_string)
                {
                    memset(*utf8_string, 0, (buff_length * sizeof(UBYTE)));
                    /*EVOFOUTATASKY-641 : Zoran : Search suggestion feature in LS is not working
                      typecasting uint16_t poiter to  uint32_t pointer had problem in few platforms*/
                    sys_status = SYSTEMSTRING_GetBytes(string_handle, SYSTEMSTRING_ENCODING_UTF8,
                                        buff_length, &str_length, *utf8_string);
                    *utf8_str_length = (uint16_t)str_length;
                    if (SYSTEMSTRING_STATUS_OK != sys_status)
                    {
                        LOCALSI_PLUGIN_ERROR(("SYSTEMSTRING_GetBytes failed [%d]",sys_status));
                        LOCALSI_PLUGIN_Free(*utf8_string);
                        status = NOT_OK;
                    }
                }
                else
                {
                    LOCALSI_PLUGIN_ERROR(("LOCALSI_PLUGIN_Malloc failed"));
                    status = NOT_OK;
                }
            }
            else
            {
                LOCALSI_PLUGIN_ERROR(("SYSTEMSTRING_GetByteLength failed [%d]",sys_status));
                status = NOT_OK;
            }
            SYSTEMSTRING_Destroy(string_handle);
        }
    }

    LOCALSI_PLUGIN_EXIT(status);

    return status;
}

STATUS LOCALSI_PLUGIN_UtilsGetString(GSA_STRING_DATA* string_in,
                                  UBYTE** plain_string,
                                  SYSTEMSTRING_Encoding* result_encoding,
                                  SYSTEMLANG_ISO639* result_lang,
                                  bool* is_default_encoding)
{
    STATUS status = NOT_OK;
    ULONG string_len = 0;

    LOCALSI_PLUGIN_ENTER("LOCALSI_PLUGIN_UtilsGetString");

    if ((GSA_STRING_TYPE_SYSTEM_STRING == string_in->string_type) && (SYSTEMSTRING_NULL_HANDLE != string_in->string.system_string))
    {
        /*if yes, get the string from the system string and destroy the system string*/
        /*Get the langauage and Encoding for result strings fron the input string*/
        status = LOCALSI_PLUGIN_UtilsGetSystemString(string_in->string.system_string,
                                        result_encoding,
                                        result_lang,
                                        CDB_MAX_INPUT_STRING_LENGTH,
                                        plain_string);
        if (OK == status)
        {
            *is_default_encoding = false;
        }
    }
    else if((GSA_STRING_TYPE_PLAIN_STRING == string_in->string_type) && (NULL != plain_string))
    {
        LOCALSI_PLUGIN_INFO(("Search_Plugin call: Allocating mem for Plain Search String"));
        if (CDB_MAX_INPUT_STRING_LENGTH < (string_in->string.plain_string.string_len + 1))
        {
            string_len = CDB_MAX_INPUT_STRING_LENGTH;
        }
        else
        {
            string_len = string_in->string.plain_string.string_len + 1;
        }
        *plain_string = (UBYTE*)LOCALSI_PLUGIN_Malloc(string_len);
        if (NULL != *plain_string)
        {
            memcpy(*plain_string, string_in->string.plain_string.pString, string_len);
            status = OK;
        }
    }
    if ((OK != status) && (NULL != plain_string) && (NULL != *plain_string))
    {
        LOCALSI_PLUGIN_Free(*plain_string);
    }
    LOCALSI_PLUGIN_EXIT(status);
    return status;
}

STATUS LOCALSI_PLUGIN_CreateAutoCompCriteriaParambag(
                            GSA_AUTOCOMPLETE_CONFIGURATIONS*  auto_comp_config,
                            GSA_STRING_DATA*                  auto_comp_string_info,
                            GSA_PARAMETER_BAG                 criteria_bag,
                            CDB_SEARCH_PARAMS_EX*             cdb_search_param)
{
    STATUS                         cdb_status = OK;
    STATUS                         cdb_return_status = NOT_OK;
    GSA_API_STATUS                 gsa_api_status = GSA_API_STATUS_OK;
    ULONG                          itr =0;
    ULONG                          itr1 = 0;
    ULONG                          temp_criteria_bits = 0;
    UBYTE*                         auto_comp_string = NULL;
    SYSTEMLANG_ISO639              result_string_lang;
    SYSTEMSTRING_Encoding          result_string_encoding;
    NDS_TIME                       nds_time;
    USHORT                         count = 0;

    GSA_PARAMETER_BAG_PARAMETER    event_rating_parambag;

    LOCALSI_PLUGIN_ENTER("LOCALSI_PLUGIN_CreateAutoCompCriteriaParambag");
    if(NULL != auto_comp_config)
    {
        /* only expect systetm string*/
        if(GSA_STRING_TYPE_SYSTEM_STRING == auto_comp_string_info->string_type)
        {
            /*get the string from the system string and destroy the system string*/
            /*Get the langauage and Ecoding*/
            cdb_status= LOCALSI_PLUGIN_UtilsGetSystemString(auto_comp_string_info->string.system_string,
                                        &result_string_encoding,
                                        &result_string_lang,
                                        CDB_MAX_INPUT_STRING_LENGTH,
                                        &auto_comp_string );
            if(OK == cdb_status)
            {
                APIStrLen((UBYTE *)auto_comp_string,&count);
                APIStrnCpy((UBYTE *)cdb_search_param->search_criteria->input_string,(UBYTE *)auto_comp_string,count);
                LOCALSI_PLUGIN_INFO(("auto_comp_string %s",(char *)cdb_search_param->search_criteria->input_string));
                LOCALSI_PLUGIN_Free((void *)auto_comp_string);

                cdb_search_param->search_criteria->sort_field = SORT_EVENT_NAME;
                if (auto_comp_config->sort_criteria.num_sort_criterion > 0 )
                {
                    /*  search criteria is considered as first sort criteria passed.*/
                    /* Mapping GSA Sort Field Type into CDB Type */
                    if(auto_comp_config->sort_criteria.criteria[0].field_type == GSA_RESULT_SORT_FIELD_GENRE)
                    {
                        cdb_search_param->search_criteria->sort_field = SORT_EVENT_GENRE;
                    }
                    else if(auto_comp_config->sort_criteria.criteria[0].field_type == GSA_RESULT_SORT_FIELD_START_TIME)
                    {
                        cdb_search_param->search_criteria->sort_field = SORT_EVENT_TIME;
                    }
                    /* Mapping GSA Sort Order Type into CDB Type (only if descending) */
                    if(auto_comp_config->sort_criteria.criteria[0].order_type == GSA_SORT_ORDER_DESCENDING)
                    {
                        cdb_search_param->search_criteria->order_type = SORTORDER_DESCENDING;
                    }
                }
#ifdef CONFIG_GLOBAL_SEARCH_WILD_CARD
                cdb_search_param->search_criteria->type = CDB_WILD_CARD;
#else
                cdb_search_param->search_criteria->type = CDB_STARTS_WITH;
#endif
                cdb_search_param->search_criteria->search_combo = CDB_SF_EVENT_NAME; /*PCDB approach is followed, always search in event name */

                /* Set the parental value max filter (CDB_SF_EVENT_RATING_MAX) if GSA_PARAM_TYPE_PARENTAL_RATING_MAX parambag passed */
                memset(&event_rating_parambag,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));
                event_rating_parambag.type = GSA_PARAM_TYPE_PARENTAL_RATING_MAX;
                event_rating_parambag.sources = GSA_SEARCH_SOURCE_SI;
                gsa_api_status = GSA_PARAMMGR_API_ParameterBagGetParameter(criteria_bag, &event_rating_parambag, 1);
                if(GSA_API_STATUS_OK == gsa_api_status)
                {
                    cdb_search_param->search_criteria->event_rating = event_rating_parambag.data.int_value;
                    cdb_search_param->search_criteria->search_combo |= CDB_SF_EVENT_RATING_MAX;
                }

                /* set time to UTC current time*/
                APIGetUtcNdsCurrentTime(&nds_time);
                cdb_search_param->event_time.mjd = nds_time.mjd;
                cdb_search_param->event_time.mutc = nds_time.mutc;
                cdb_return_status = OK;
            }
        }
    }
    LOCALSI_PLUGIN_EXIT(cdb_return_status);
    return cdb_return_status;
}


SYSTEM_STATUS LOCALSI_PLUGIN_MutexInit(void)
{
    SYSTEM_STATUS init_status;

    LOCALSI_PLUGIN_ENTER("LOCALSI_PLUGIN_MutexInit");

    init_status = SYSTEMUTIL_THR_MutexInit(&f_localsi_plugin_mutex,
                                           NULL,
                                           NULL);

    LOCALSI_PLUGIN_EXIT(init_status);
    return(init_status);
}

SYSTEM_STATUS LOCALSI_PLUGIN_MutexDestroy(void)
{
    SYSTEM_STATUS term_status;

    LOCALSI_PLUGIN_ENTER("LOCALSI_PLUGIN_MutexDestroy");

    term_status = SYSTEMUTIL_THR_MutexDestroy(&f_localsi_plugin_mutex);

    LOCALSI_PLUGIN_EXIT(term_status);
    return(term_status);
}

SYSTEM_STATUS LOCALSI_PLUGIN_MutexLock(void)
{
    SYSTEM_STATUS sys_status;

    LOCALSI_PLUGIN_ENTER("LOCALSI_PLUGIN_MutexLock");

    sys_status = SYSTEMUTIL_THR_MutexLock(&f_localsi_plugin_mutex);
    if(SYSTEMUTIL_STATUS_OK != sys_status)
    {
        LOCALSI_PLUGIN_ERROR(("Pending on f_localsi_plugin_mutex error sys_status = %d", sys_status));
    }

    LOCALSI_PLUGIN_EXIT(sys_status);
    return sys_status;
}

SYSTEM_STATUS LOCALSI_PLUGIN_MutexUnlock(void)
{
    SYSTEM_STATUS sys_status;

    LOCALSI_PLUGIN_ENTER("LOCALSI_PLUGIN_MutexUnlock");

    sys_status = SYSTEMUTIL_THR_MutexUnlock(&f_localsi_plugin_mutex);
    if(SYSTEMUTIL_STATUS_OK != sys_status)
    {
        LOCALSI_PLUGIN_ERROR(("Posting on f_localsi_plugin_mutex error sys_status = %d \n", sys_status));
    }

    LOCALSI_PLUGIN_EXIT(sys_status);
    return sys_status;
}

#ifdef ENABLE_GSA_LOCALSIPLUGIN_MEMORY_STATS
void LOCALSI_PLUGIN_UTIL_Print_MemoryStats (const char *func, int line)
{
    uint32_t ps=0U, fs=0U;
    ps = MEMMAN_API_GetMemorySizeP(f_localsi_plugin_pool_handle,MEMMAN_API_MemInfoPoolTotalSize);
    fs = MEMMAN_API_GetMemorySizeP(f_localsi_plugin_pool_handle,MEMMAN_API_MemInfoPoolFreeSize);
    LOCALSI_PLUGIN_INFO(("LOCALSI_PLUGIN_UTIL_Print_MemoryStats: F: %s L: %ld \
                            PoolSize = %u, FreeSize = %u",func,line,ps,fs));
}
#endif

