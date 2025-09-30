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

/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/

#include <string.h>
#include "diag_log.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "system_common.h"


#include "gsa_types.h"
#include "gsa.h"
#include "gsa_int.h"
#include "gsa_plugin.h"
#include "gsa_api.h"
#include "gsa_mem_port.h"
#include "gsa_util.h"
#include "gsa_parammgr.h"
/*lint +e19 +e612* +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/

#define MAX_VALUE(x,y) (((x)>(y))?(x):(y))
#define SIZE_OF_SYS_LANG_CHAR 3U

#define         DUPLICATE_PRESENT           1
#define         DUPLICATE_NOT_PRESENT       0



typedef enum _gsa_int_util_string_type
{
    GSA_INT_UTIL_STRING_TYPE_START,
    GSA_INT_UTIL_STRING_TYPE_PLAIN_STR,
    GSA_INT_UTIL_STRING_TYPE_SYSTEM_STR,
    GSA_INT_UTIL_STRING_TYPE_END
}GSA_INT_UTIL_STRING_TYPE;

extern DIAG_LOG_uiSegmentId_t g_gsaDiagSegId;

static GSA_BASIC_STATUS GSA_INT_create_string(const SYSTEMSTRING_Character * CharArr,
                                             GSA_SYSTEM_STRING *output_string,
                                                            uint32_t num_elem,
                                                SYSTEMSTRING_Encoding encoding,
                                                        SYSTEMLANG_ISO639 lang);
static GSA_BASIC_STATUS GSA_INT_sort_system_strings_With_CharacterArray(
                                SYSTEMSTRING_Character **IOCharacterArr,
                                SYSTEMSTRING_Handle string_handle ,
                                uint32_t InumofChar  ,
                                uint32_t *out_num_Char_elem,
                                SYSTEMLANG_ISO639 lang,
                                SYSTEMSTRING_Encoding encoding);


static GSA_BASIC_STATUS   GSA_INT_sort_2_system_strings(
                                        SYSTEMSTRING_Handle string_handle_one,
                                        SYSTEMSTRING_Handle string_handle_two ,
                                        SYSTEMSTRING_Character **OutCharArr,
                                        uint32_t *out_num_Char_elem ,
                                        SYSTEMLANG_ISO639 lang,
                                        SYSTEMSTRING_Encoding encoding);

static GSA_BASIC_STATUS GSA_INT_system_string_Char_sort(
                                            SYSTEMSTRING_Character *CharArr,
                                            int32_t total_elem,
                                            SYSTEMSTRING_Encoding encoding,
                                            SYSTEMLANG_ISO639 lang);

static GSA_BASIC_STATUS  GSA_INT_get_system_string_Character_from_Handle(
                                    SYSTEMSTRING_Handle string_handle,
                                    SYSTEMSTRING_Character *CharArr,
                                    uint32_t numOfChar);


static GSA_BASIC_STATUS GSA_INT_remove_duplicates(const SYSTEMSTRING_Character *OCharArr, SYSTEMSTRING_Character *FinalCharArr , uint32_t result_elem,uint32_t *result_after_rem_duplicate) ;



uint32_t GSA_INT_Get_Severity(GSA_BASIC_STATUS status)
{

   uint32_t severity;
   switch(status)
    {
        case GSA_STATUS_OK:
        case GSA_STATUS_ASYNC:
        {
            severity = SEVERITY_NONE;
            break;
        }
        default:
        {
            severity = SEVERITY_SEVERE;
            break;
        }

    }
   return severity;
}

/****************************************************************************
 *
 *  Function Name : GSA_INT_ResultStringCompare
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *
 *
 ******************************************************************************/
int GSA_INT_ResultStringCompare( GSA_RESULT_STRING *str1,
                                 GSA_RESULT_STRING *str2,
                                 GSA_SEARCH_LANGUAGE search_lang)
{
    int return_val = 0;

    GSA_RESULT_STRING *l_str1 = str1;
    GSA_RESULT_STRING *l_str2 = str2;
    SYSTEM_STATUS sys_status;
    SYSTEMLANG_ISO639 language;
    SYSTEMSTRING_CompareResult compare_result;


    GSA_DBG_ENTER(("GSA_INT_ResultStringCompare"));


    if( l_str1->string_type == l_str2->string_type )
    {
        switch(l_str1->string_type)
        {
            case GSA_STRING_TYPE_PLAIN_STRING:
            {
                if ((l_str1->string.plain_string.pString==NULL)
                    || (l_str2->string.plain_string.pString==NULL))
                {
                    /* if both strings are NULL, they are considered equal */
                    if ((l_str1->string.plain_string.pString==NULL)
                        && (l_str2->string.plain_string.pString==NULL))
                    {
                        return_val = 0;
                    }
                    /* if first string is NULL and second string has valid value,
                    NULL string is considered greater */
                    else if(l_str1->string.plain_string.pString==NULL)
                    {
                        return_val = 1;
                    }
                    /* if second string is NULL and first string has valid value,
                    NULL string is considered greater */
                    else
                    {
                        return_val = (-1);
                    }
                    break;
                }
                /* I blive to have the same encoding in both the strings,
                hence can do memory compare  */
                return_val = GSA_PORT_StringCmp( (int8_t *)l_str1->string.plain_string.pString,
                                                     (int8_t *)l_str2->string.plain_string.pString);
                break;
            }
            case GSA_STRING_TYPE_SYSTEM_STRING:
            {
#if 1
                if (((SYSTEMSTRING_Handle)l_str1->string.system_string==NULL)
                    || ((SYSTEMSTRING_Handle)l_str2->string.system_string==NULL))
                {
                    /* if both strings are NULL, they are considered equal */
                    if (((SYSTEMSTRING_Handle)l_str1->string.system_string==NULL)
                        && ((SYSTEMSTRING_Handle)l_str2->string.system_string==NULL))
                    {
                        return_val = 0;
                    }
                    /* if first string is NULL and second string has valid value,
                    NULL string is considered greater */
                    else if((SYSTEMSTRING_Handle)l_str1->string.system_string==NULL)
                    {
                        return_val = 1;
                    }
                    /* if second string is NULL and first string has valid value,
                    NULL string is considered greater */
                    else
                    {
                        return_val = (-1);
                    }
                    break;
                }
                /*Call the systemstring function to get the language*/
                sys_status = SYSTEMSTRING_GetLanguage(
                            (SYSTEMSTRING_Handle)l_str1->string.system_string,
                                                                    &language);
                if(SYSTEMSTRING_STATUS_OK != sys_status)
                {
                    GSA_DBG_ERROR(("SYSTEMSTRING_GetLanguage failed"));
                    return_val = -1;
                    break;
                }

                compare_result = SYSTEMSTRING_COMPARE_RESULT_UNDEF;
                sys_status = SYSTEMSTRING_Compare((SYSTEMSTRING_Handle)l_str1->string.system_string,
                                    (SYSTEMSTRING_Handle)l_str2->string.system_string,
                                    language,
                                    &compare_result);
                if(SYSTEMSTRING_STATUS_OK != sys_status)
                {
                    GSA_DBG_ERROR(("SYSTEMSTRING_Compare failed\n"));
                }
                if(SYSTEMSTRING_COMPARE_RESULT_EQUAL == compare_result )
                {
                    return_val = 0;
                }
                else if (SYSTEMSTRING_COMPARE_RESULT_GREATER == compare_result )
                {
                    return_val = -1;
                }
                else if ((SYSTEMSTRING_COMPARE_RESULT_LESSER== compare_result ))
                {
                    return_val = 1;
                }
                else
                {
                    GSA_DBG_ERROR(("invalid result from SYSTEMSTRING_Compare"));
                }
#endif
#if 0
                (void)SYSTEMSTRING_GetByteLength((SYSTEMSTRING_Handle)l_str1->string.system_string,
                                            SYSTEMSTRING_ENCODING_UTF8,
                                            &str1_len );

                (void)SYSTEMSTRING_GetByteLength( (SYSTEMSTRING_Handle)l_str2->string.system_string,
                                            SYSTEMSTRING_ENCODING_UTF8,
                                            &str2_len );
                utf8_str1 = (uint8_t *)GSA_PORT_malloc(str1_len);
                utf8_str2 = (uint8_t *)GSA_PORT_malloc(str2_len);

                if( (NULL != (void*)utf8_str1) &&
                    (NULL != (void*)utf8_str2))
                {
                    (void)SYSTEMSTRING_GetBytes( (SYSTEMSTRING_Handle)l_str1->string.system_string,
                                           SYSTEMSTRING_ENCODING_UTF8,
                                           str1_len,
                                           &str1_len,
                                           utf8_str1 );
                    (void)SYSTEMSTRING_GetBytes( (SYSTEMSTRING_Handle)l_str2->string.system_string,
                                           SYSTEMSTRING_ENCODING_UTF8,
                                           str2_len,
                                           &str2_len,
                                           utf8_str2 );
                    return_val = memcmp( utf8_str1,
                                         utf8_str2,
                                         MAX_VALUE(str1_len, str2_len));
                }
                if(NULL != utf8_str1)
                {
                    (void)GSA_PORT_free((void*)utf8_str1);
                    utf8_str1 = (uint8_t*)NULL;
                }
                if(NULL != utf8_str2)
                {
                    (void)GSA_PORT_free((void*)utf8_str2);
                    utf8_str2 = (uint8_t*)NULL;
                }

#endif
                break;
            }
            default:
            {
                /* DBG_Trace - Unkown String type */
                break;
            }
        }
    }
    GSA_DBG_INFO(("Return value = %d",return_val));
    GSA_DBG_EXIT(0);
    return return_val;
}


/****************************************************************************
*
*  Function Name : GSA_INT_ResultStringCompare
*
******************************************************************************/
/*!
*  \brief
*
*
*
******************************************************************************/
int GSA_INT_APICriStringCompare( const GSA_STRING_DATA *str1,
                                 const GSA_STRING_DATA *str2 )
{
    int return_val = -1;


    SYSTEM_STATUS sys_status;
    SYSTEMLANG_ISO639 language;

    SYSTEMSTRING_CompareResult compare_result;

    /*uint32_t str1_len, str2_len;
    uint8_t  *utf8_str1 = NULL, *utf8_str2 = NULL;*/

    GSA_DBG_ENTER(("GSA_INT_APICriStringCompare"));

    if( str1->string_type == str2->string_type )
    {
        switch(str1->string_type)
        {
            case GSA_STRING_TYPE_PLAIN_STRING:
            {/* I blive to have the same encoding in both the strings,
                hence can do memory compare  */
                return_val = GSA_PORT_StringCmp( (int8_t *)str1->string.plain_string.pString,
                                                 (int8_t *)str2->string.plain_string.pString );
                break;
            }
            case GSA_STRING_TYPE_SYSTEM_STRING:
            {
#if 1

                /*Call the systemstring function to get the language*/
                sys_status = SYSTEMSTRING_GetLanguage(
                            (SYSTEMSTRING_Handle)str1->string.system_string,
                                                                    &language);
                if(SYSTEMSTRING_STATUS_OK != sys_status)
                {
                    GSA_DBG_ERROR(("SYSTEMSTRING_GetLanguage failed"));
                    return_val = -1;
                    break;
                }

                compare_result = SYSTEMSTRING_COMPARE_RESULT_UNDEF;
                sys_status = SYSTEMSTRING_Compare((SYSTEMSTRING_Handle)str1->string.system_string,
                                    (SYSTEMSTRING_Handle)str2->string.system_string,
                                    language,
                                    &compare_result);
                if(SYSTEMSTRING_STATUS_OK != sys_status)
                {
                    GSA_DBG_ERROR(("SYSTEMSTRING_Compare failed\n"));
                }
                if(SYSTEMSTRING_COMPARE_RESULT_EQUAL == compare_result )
                {
                    return_val = 0;
                }
                else if (SYSTEMSTRING_COMPARE_RESULT_GREATER == compare_result )
                {
                    return_val = 1;
                }
                else if ((SYSTEMSTRING_COMPARE_RESULT_LESSER== compare_result ))
                {
                    return_val = -1;
                }
                else
                {
                    GSA_DBG_ERROR(("invalid result from SYSTEMSTRING_Compare"));
                }

                break;
#endif
#if 0
                (void)SYSTEMSTRING_GetByteLength( (SYSTEMSTRING_Handle)str1->string.system_string,
                                            SYSTEMSTRING_ENCODING_UTF8,
                                            &str1_len );

                (void)SYSTEMSTRING_GetByteLength( (SYSTEMSTRING_Handle)str2->string.system_string,
                                            SYSTEMSTRING_ENCODING_UTF8,
                                            &str2_len );
                utf8_str1 = (uint8_t *)GSA_PORT_malloc(str1_len);
                utf8_str2 = (uint8_t *)GSA_PORT_malloc(str2_len);

                if( (NULL != (void*)utf8_str1) &&
                    (NULL != (void*)utf8_str2))
                {
                    (void)SYSTEMSTRING_GetBytes( (SYSTEMSTRING_Handle)str1->string.system_string,
                                           SYSTEMSTRING_ENCODING_UTF8,
                                           str1_len,
                                           &str1_len,
                                           utf8_str1 );
                    (void)SYSTEMSTRING_GetBytes( (SYSTEMSTRING_Handle)str2->string.system_string,
                                           SYSTEMSTRING_ENCODING_UTF8,
                                           str2_len,
                                           &str2_len,
                                           utf8_str2 );
                    return_val = memcmp( utf8_str1,
                                         utf8_str2,
                                         MAX_VALUE(str1_len, str2_len));
                }
                if(NULL != utf8_str1)
                {
                    (void)GSA_PORT_free((void*)utf8_str1);
                    utf8_str1 = NULL;
                }
                if(NULL != utf8_str2)
                {
                    (void)GSA_PORT_free((void*)utf8_str2);
                    utf8_str2 = NULL;
                }
                break;
#endif
            }
            default:
            {
                /* DBG_Trace - Unkown String type */
                break;
            }
        }
    }
    GSA_DBG_EXIT(0);
    return return_val;
}


/****************************************************************************
*
*  Function Name : GSA_INT_ResultStringCompare
*
******************************************************************************/
/*!
*  \brief
*
*
*
******************************************************************************/
/* Every type of string basically has same structure inside. So we will use it here */
GSA_BASIC_STATUS GSA_INT_StringCopy( void *dest_str,
                                     GSA_UTIL_STRING_TYPE dest_str_type,
                                     void *src_str,
                                     GSA_UTIL_STRING_TYPE src_str_type )
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    uint8_t   *l_src_plain_text = NULL;
    uint32_t l_src_plain_str_len = 0U;
    uint8_t   *l_dest_plain_text = NULL;
    SYSTEMSTRING_Handle *l_src_sys_str = NULL;
    SYSTEMSTRING_Handle *l_dest_sys_str = NULL;
    GSA_STRING_DATA *temp_api_cri_str;
    GSA_RESULT_STRING *temp_result_str;
    GSA_INT_UTIL_STRING_TYPE str_type = GSA_INT_UTIL_STRING_TYPE_START;

    /*GSA_BOOLEAN isClonable = GSA_FALSE;*/
    bool isClonable= false;

    GSA_DBG_ENTER(("GSA_INT_StringCopy"));

    switch(src_str_type)
    {
        case GSA_UTIL_STRING_TYPE_API_CRI_STR:
        {
            temp_api_cri_str = src_str;
            if( GSA_STRING_TYPE_PLAIN_STRING == temp_api_cri_str->string_type)
            {
                l_src_plain_text = temp_api_cri_str->string.plain_string.pString;
                l_src_plain_str_len = temp_api_cri_str->string.plain_string.string_len;

                str_type = GSA_INT_UTIL_STRING_TYPE_PLAIN_STR;
            }
            else if( GSA_STRING_TYPE_SYSTEM_STRING == temp_api_cri_str->string_type )
            {
                l_src_sys_str = (SYSTEMSTRING_Handle)&(temp_api_cri_str->string.system_string);

                str_type = GSA_INT_UTIL_STRING_TYPE_SYSTEM_STR;
            }
            else
            {
                /* Debug trace */
                GSA_DBG_INFO(("temp_api_cri_str->string_type: %d ",temp_api_cri_str->string_type));
            }
            break;
        }
        case GSA_UTIL_STRING_TYPE_API_RESULT_STR:
        {
            temp_result_str = src_str;
            if( GSA_STRING_TYPE_PLAIN_STRING ==
                temp_result_str->string_type )
            {
                l_src_plain_text = temp_result_str->string.plain_string.pString;
                l_src_plain_str_len = temp_result_str->string.plain_string.string_len;

                str_type = GSA_INT_UTIL_STRING_TYPE_PLAIN_STR;
            }
            else if( GSA_STRING_TYPE_SYSTEM_STRING ==
                     temp_result_str->string_type )
            {
                l_src_sys_str = (SYSTEMSTRING_Handle *)&(temp_result_str->string.system_string);

                str_type = GSA_INT_UTIL_STRING_TYPE_SYSTEM_STR;
            }
            else
            {
                GSA_DBG_INFO(("temp_result_str->string_type: %d ",temp_result_str->string_type));
            }
            break;
        }
        default:
        {
            status = GSA_STATUS_INVALID_PARAM;
            break;
        }
    }

    /* Now we know the String type and its excpected that the destination should also have a
       same string type. So based on the string_type, prepare the destination string */

    if( GSA_INT_UTIL_STRING_TYPE_PLAIN_STR == str_type )
    {
        switch(dest_str_type)
        {
            case GSA_UTIL_STRING_TYPE_API_CRI_STR:
            {
                temp_api_cri_str = dest_str;

                temp_api_cri_str->string_type = GSA_STRING_TYPE_PLAIN_STRING;
                temp_api_cri_str->string.plain_string.pString = GSA_PORT_malloc(l_src_plain_str_len+1U);
                temp_api_cri_str->string.plain_string.string_len = l_src_plain_str_len;

                l_dest_plain_text = temp_api_cri_str->string.plain_string.pString;
                break;
            }
            case GSA_UTIL_STRING_TYPE_API_RESULT_STR:
            {
                temp_result_str = dest_str;

                temp_result_str->string_type = GSA_STRING_TYPE_PLAIN_STRING;
                temp_result_str->string.plain_string.string_len = l_src_plain_str_len;
                temp_result_str->string.plain_string.pString =GSA_PORT_malloc(l_src_plain_str_len+1U);
                l_dest_plain_text = temp_result_str->string.plain_string.pString;
                break;
            }



            default:
            {
                status = GSA_STATUS_INVALID_PARAM;
                break;
            }

        }
    }
    else if( GSA_INT_UTIL_STRING_TYPE_SYSTEM_STR == str_type )
    {
        switch(dest_str_type)
        {
            case GSA_UTIL_STRING_TYPE_API_CRI_STR:
            {
                temp_api_cri_str = dest_str;

                temp_api_cri_str->string_type = GSA_STRING_TYPE_SYSTEM_STRING;
                l_dest_sys_str = (SYSTEMSTRING_Handle *)&(temp_api_cri_str->string.system_string);
                break;
            }
            case GSA_UTIL_STRING_TYPE_API_RESULT_STR:
            {
                temp_result_str = dest_str;

                temp_result_str->string_type = GSA_STRING_TYPE_SYSTEM_STRING;
                l_dest_sys_str = (SYSTEMSTRING_Handle *)&(temp_result_str->string.system_string);
                break;
            }
            default:
            {
                status = GSA_STATUS_INVALID_PARAM;
                break;
            }
        }
    }
    else
    {
        /* Unknown type. Debug trace */
        GSA_DBG_INFO(("Empty else clause - MISRA "));
    }

    /* Now the required strings are extracted into (l_src_sys_str , l_dest_sys_str) or
       (l_src_plain_text, l_dest_plain_text) */
    if( GSA_INT_UTIL_STRING_TYPE_PLAIN_STR == str_type )
    {
        (void)GSA_PORT_StringCopy(l_dest_plain_text,
                                  l_src_plain_text,
                                  (uint16_t)l_src_plain_str_len );
    }
    else if( (l_src_sys_str) && (GSA_INT_UTIL_STRING_TYPE_SYSTEM_STR == str_type) )
    {
        (void)SYSTEMSTRING_IsClonable(*l_src_sys_str, &isClonable);
        if(GSA_TRUE == (GSA_BOOLEAN) isClonable)
        {
            (void)SYSTEMSTRING_Clone(*l_src_sys_str, l_dest_sys_str);
        }
        else
        {
            if(l_dest_sys_str)
            {
                *l_dest_sys_str = *l_src_sys_str;
            }
        }
    }
    else
    {
        status = GSA_STATUS_INVALID_PARAM;
    }
    GSA_DBG_EXIT(status);
    return status;
}

GSA_BASIC_STATUS GSA_INT_StringFree(void *pString, GSA_UTIL_STRING_TYPE util_str_type)
{
    SYSTEM_STATUS sys_status = 0U;
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    GSA_STRING_DATA *api_cri_str = NULL;
    GSA_RESULT_STRING *result_str = NULL;

    GSA_DBG_ENTER(("GSA_INT_StringFree"));

    if (pString != NULL)
    {
        if(GSA_UTIL_STRING_TYPE_API_CRI_STR == util_str_type)
        {
            api_cri_str = (GSA_STRING_DATA *)pString;

            if (api_cri_str->string_type == GSA_STRING_TYPE_SYSTEM_STRING)
            {
                if(SYSTEMSTRING_NULL_HANDLE != api_cri_str->string.system_string)
                {
                    sys_status = SYSTEMSTRING_Destroy((SYSTEMSTRING_Handle)api_cri_str->string.system_string);

                    if(SYSTEMSTRING_STATUS_OK != sys_status)
                    {
                        GSA_DBG_ERROR(("SYSTEMSTRING_Destroyfailed for string:%d",sys_status));
                    }
                    else
                    {
                        api_cri_str->string.system_string = SYSTEMSTRING_NULL_HANDLE;
                        status = GSA_STATUS_OK;
                    }
                }
                else
                {
                    GSA_DBG_ERROR(("NULL systemstring handle passed"));
                }
            }
            else if (api_cri_str->string_type == GSA_STRING_TYPE_PLAIN_STRING)
            {
                if(NULL != api_cri_str->string.plain_string.pString)
                {
                    GSA_PORT_free(api_cri_str->string.plain_string.pString);
                    api_cri_str->string.plain_string.pString = NULL;
                    api_cri_str->string.plain_string.string_len = 0;
                    status = GSA_STATUS_OK;
                }
                else
                {
                    GSA_DBG_ERROR(("NULL plain_string pointer is passed"));
                }
            }
            else
            {
                GSA_DBG_INFO(("api_cri_str->string_type: %d ",api_cri_str->string_type));
            }
        }
        else if(GSA_UTIL_STRING_TYPE_API_RESULT_STR == util_str_type)
        {
            result_str = (GSA_RESULT_STRING *)pString;

            if (result_str->string_type == GSA_STRING_TYPE_SYSTEM_STRING)
            {
                if(SYSTEMSTRING_NULL_HANDLE != result_str->string.system_string)
                {
                    sys_status = SYSTEMSTRING_Destroy((SYSTEMSTRING_Handle)result_str->string.system_string);

                    if(SYSTEMSTRING_STATUS_OK != sys_status)
                    {
                        GSA_DBG_ERROR(("SYSTEMSTRING_Destroyfailed for string:%d",sys_status));
                    }
                    else
                    {
                        result_str->string.system_string = SYSTEMSTRING_NULL_HANDLE;
                        status = GSA_STATUS_OK;
                    }
                }
                else
                {
                    GSA_DBG_ERROR(("NULL systemstring handle passed"));
                }
            }
            else if (result_str->string_type == GSA_STRING_TYPE_PLAIN_STRING)
            {
                if(NULL != result_str->string.plain_string.pString)
                {
                    GSA_PORT_free(result_str->string.plain_string.pString);
                    result_str->string.plain_string.pString = NULL;
                    result_str->string.plain_string.string_len = 0;
                    status = GSA_STATUS_OK;
                }
                else
                {
                    GSA_DBG_ERROR(("NULL plain_string pointer is passed"));
                }
            }
            else
            {
                GSA_DBG_INFO(("result_str->string_type: %d ",result_str->string_type));
            }
        }
        else
        {
            GSA_DBG_INFO(("util_str_type: %d ",util_str_type));
        }
    }
    else
    {
        GSA_DBG_ERROR(("GSA_INT_StringFree.String Data pointer provided is null"));
        status = GSA_STATUS_INVALID_PARAM;
    }
    GSA_DBG_EXIT(status);
    return status;
}


/****************************************************************************
*
*  Function Name : GSA_INT_DestroyAutoCompleteResultElem
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*  \param[in]
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/

static void GSA_INT_DestroyAutoCompleteResultElem(GSA_AUTOCOMPLETE_RESULT_ELEMENT *result_elem)
{
    SYSTEM_STATUS sys_status = 0U;

     GSA_DBG_ENTER(("GSA_INT_DestroyAutoCompleteResultElem"));
    if(GSA_STRING_TYPE_SYSTEM_STRING == result_elem->result_name.string_type)
    {
        GSA_DBG_INFO(("system string handle going to detroy = 0x%x",
                                result_elem->result_name.string.system_string));
        sys_status = SYSTEMSTRING_Destroy((SYSTEMSTRING_Handle )result_elem->result_name.string.system_string);
        if(SYSTEMSTRING_STATUS_OK != sys_status)
        {
            GSA_DBG_ERROR(("SYSTEMSTRING_Destroyfailed for autocomplete string"));
        }
    }
    else if((GSA_STRING_TYPE_PLAIN_STRING == result_elem->result_name.string_type)&&
                (NULL != result_elem->result_name.string.plain_string.pString))
    {
        GSA_DBG_INFO(("plain string pstring going to be destroyed = 0x%x",
                                result_elem->result_name.string.plain_string.pString));
        GSA_PORT_free(result_elem->result_name.string.plain_string.pString);
    }
    else
    {
        GSA_DBG_INFO(("result_elem->result_name.string_type: %d ",result_elem->result_name.string_type));
    }
    GSA_PORT_free(result_elem);
    GSA_DBG_EXIT((sys_status));
    return;
}

/****************************************************************************
*
*  Function Name : GSA_INT_DestroyQueryParamResultElem
*
******************************************************************************/
/*!
*  \brief :  This function is freeing the memory
*  \param[in] Pointer to reult parma value
*  \return
*
******************************************************************************/

static void GSA_INT_DestroyQueryParamResultElem(GSA_RESULT_PARAM_VALUE *result_elem)
{
    SYSTEM_STATUS sys_status = 0U;

    GSA_DBG_ENTER(("GSA_INT_DestroyQueryParamResultElem"));

    if( (result_elem->param > GSA_PARAM_TYPE_INTEGER_INVALID_LOW) &&
        (result_elem->param < GSA_PARAM_TYPE_SIGNED_INTEGER_INVALID_HIGH)   )
    {
        GSA_DBG_INFO(("Integer param.. Nothing to free.."));
    }
    else if( (result_elem->param > GSA_PARAM_TYPE_STRING_INVLAID_LOW) &&
             (result_elem->param < GSA_PARAM_TYPE_STRING_INVLAID_HIGH)   )
    {
        GSA_DBG_INFO(("String param.."));
        if(GSA_STRING_TYPE_SYSTEM_STRING == result_elem->data.string_data.string_type)
        {
            sys_status = SYSTEMSTRING_Destroy(result_elem->data.string_data.string.system_string);
            if(SYSTEMSTRING_STATUS_OK != sys_status)
            {
                GSA_DBG_ERROR(("SYSTEMSTRING_Destroy failed"));

            }
        }
        else
        {
            GSA_DBG_WARN(("string data is not system string.."));
        }
    }
    else if( (result_elem->param > GSA_PARAM_TYPE_AGGREGATE_INVALID_LOW) &&
             (result_elem->param < GSA_PARAM_TYPE_AGGREGATE_INVALID_HIGH)   )
    {
        GSA_DBG_INFO(("Aggre param.."));
        if(NULL != result_elem->data.aggr_data.pData)
        {
            GSA_PORT_free(result_elem->data.aggr_data.pData);
        }
        else
        {
            GSA_DBG_ERROR(("Pdata NULL"));
        }
    }
    else
    {
        GSA_DBG_INFO(("Invalid parameter type - [%d] passed to GSA_INT_DestroyQueryParamResultElem ",result_elem->param));
    }

    GSA_PORT_free(result_elem);
    GSA_DBG_EXIT((sys_status));
    return;
}


/****************************************************************************
*
*  Function Name : GSA_API_GetResultElement
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*  \param[in]
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/

void* GSA_INT_GetResultElement(GSA_RESULT_TYPE result_type)
{
    void *result_elem = NULL;
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;

    GSA_DBG_ENTER(("GSA_INT_GetResultElement"));
    status = status;  /* To remove PC lint warning */
    switch(result_type)
    {
        case GSA_RESULT_TYPE_SEARCH_RESULT_ELEM:
        {
            status = GSA_STATUS_OUT_OF_MEMORY;
            result_elem = GSA_PORT_malloc(sizeof(GSA_RESULT_ELEM));
            if(NULL != result_elem)
            {
                (void)GSA_PORT_memset( result_elem,
                                 0,
                                 sizeof(GSA_RESULT_ELEM) );
                status = GSA_STATUS_OK;
            }
            break;
        }
        case GSA_RESULT_TYPE_AUTOCOMPLETE_RESULT_ELEM:
        {
            status = GSA_STATUS_OUT_OF_MEMORY;
            result_elem = GSA_PORT_malloc(sizeof(GSA_AUTOCOMPLETE_RESULT_ELEMENT));
            if(NULL != result_elem)
            {
                (void)GSA_PORT_memset( result_elem,
                                 0,
                                 sizeof(GSA_AUTOCOMPLETE_RESULT_ELEMENT) );
                status = GSA_STATUS_OK;
            }
            break;
        }
        case GSA_RESULT_TYPE_QUERY_PARAM_RESULT_ELEM:
        {
            status = GSA_STATUS_OUT_OF_MEMORY;
            result_elem = GSA_PORT_malloc(sizeof(GSA_RESULT_PARAM_VALUE));
            if(NULL != result_elem)
            {
                (void)GSA_PORT_memset( result_elem,
                                 0,
                                 sizeof(GSA_RESULT_PARAM_VALUE) );
                status = GSA_STATUS_OK;
            }
            break;
        }
        default:
        {
            status = GSA_STATUS_INVALID_PARAM;
            GSA_DBG_ERROR(("Unknown result type has been requested. type = %d", result_type));
            break;
        }
    }
    GSA_DBG_EXIT((status));
    return result_elem;
}

/****************************************************************************
*
*  Function Name : GSA_INT_GetMemory
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*  \param[in]
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/

void* GSA_INT_GetMemory(GSA_MEM_TYPE mem_type, uint32_t Num)
{
    void *result_elem = NULL;
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;

    GSA_DBG_ENTER(("GSA_INT_GetMemory"));
    status = status;

    status = GSA_STATUS_OUT_OF_MEMORY;

    switch(mem_type)
    {
        case GSA_MEM_GSA_RESULT_STRING_TYPE:
        {
            result_elem = GSA_PORT_malloc( Num * (sizeof(GSA_RESULT_STRING)));
            if(NULL != result_elem)
            {
                (void)GSA_PORT_memset( result_elem,
                                 0,
                                 Num * (sizeof(GSA_RESULT_STRING)));
                status = GSA_STATUS_OK;
            }
            break;
        }
        case GSA_MEM_GSA_DLNA_OBJECT_LOCATOR:
        {
            result_elem = GSA_PORT_malloc( Num * (sizeof(GSA_DLNA_OBJECT_LOCATOR)));
            if(NULL != result_elem)
            {
                (void)GSA_PORT_memset( result_elem,
                                       0,
                                       Num * (sizeof(GSA_DLNA_OBJECT_LOCATOR)));
                status = GSA_STATUS_OK;
            }
            break;
        }
        case GSA_MEM_GSA_SERIALIZED_LOCATOR:
        case GSA_MEM_GSA_RESULT_PLAIN_STRING_TYPE:
        {
            result_elem = GSA_PORT_malloc( Num * (sizeof(uint8_t)));    /*SYSTEMLOCATOR_Serialize accepts the pointer with type uint8_t*/
            if(NULL != result_elem)
            {
                (void)GSA_PORT_memset( result_elem,
                                 0,
                                 Num * (sizeof(uint8_t)) );
                status = GSA_STATUS_OK;
            }
            break;

        }

        case GSA_MEM_GSA_DVB_EVENT_REF_TYPE:
        {
            result_elem = GSA_PORT_malloc( Num * (sizeof(GSA_DVB_EVENT_REF)));
            if(NULL != result_elem)
            {
                (void)GSA_PORT_memset( result_elem,
                                 0,
                                 Num * (sizeof(GSA_DVB_EVENT_REF)) );
                status = GSA_STATUS_OK;
            }
            break;
        }

        default:
        {
            status = GSA_STATUS_INVALID_PARAM;
            GSA_DBG_ERROR(("Unknown result type has been requested. type = %d", mem_type));
            break;
        }
    }
    GSA_DBG_EXIT((status));
    return result_elem;
}


/****************************************************************************
*
*  Function Name : GSA_INT_DestroyGSALocator
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*  \param[in]
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void GSA_INT_DestroyGSALocator(GSA_LOCATOR *result_loc)
{

    SYSTEM_STATUS sys_status = SYSTEMSTRING_STATUS_OK;

    GSA_DBG_ENTER(("GSA_INT_DestroyGSALocator"));

    if(result_loc != NULL)
    {
        if((GSA_LOCATOR_TYPE_SERIALIZED_SYSTEM_LOCATOR == result_loc->type)||
            (GSA_LOCATOR_TYPE_DVB_REF == result_loc->type) ||
            (GSA_LOCATOR_TYPE_SERVICE_REF == result_loc->type))
        {
            GSA_PORT_free(result_loc->locator.aggr_id.pData);
        }
        else if(GSA_LOCATOR_TYPE_SYSTEM_LOCATOR == result_loc->type)
        {
            if((SYSTEMLOCATOR_ILLEGAL_HANDLE != result_loc->locator.locator_handle) &&
                (SYSTEMLOCATOR_NULL_HANDLE != result_loc->locator.locator_handle))
            {
                sys_status = SYSTEMLOCATOR_Delete(result_loc->locator.locator_handle);
                if(SYSTEMLOCATOR_STATUS_OK != sys_status)
                {
                    GSA_DBG_ERROR(("SYSTEMLOCATOR_Delete failed "));
                }
            }
            else
            {
                GSA_DBG_ERROR(("SYSTEMLOCATOR handle for result is ILLEGAL or NULL handle"));
            }
        }
        else if(GSA_LOCATOR_TYPE_DLNA_OBJECT == result_loc->type)
        {
            GSA_DLNA_OBJECT_LOCATOR* pDlna_locator = (GSA_DLNA_OBJECT_LOCATOR*)result_loc->locator.aggr_id.pData;
            if(pDlna_locator != NULL)
            {
                (void)GSA_INT_StringFree(&pDlna_locator->object_id,
                                            GSA_UTIL_STRING_TYPE_API_RESULT_STR);
                (void)GSA_INT_StringFree(&pDlna_locator->server_udn,
                                            GSA_UTIL_STRING_TYPE_API_RESULT_STR);
                GSA_PORT_free(pDlna_locator);
                result_loc->locator.aggr_id.data_len = 0U;
            }
        }
        else
        {
            GSA_DBG_INFO(("result_loc->type : %d ",result_loc->type));
        }
    }

    GSA_DBG_EXIT((0));
}

/****************************************************************************
*
*  Function Name : GSA_INT_DestroySearchResultElem
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*  \param[in]
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/

static void GSA_INT_DestroySearchResultElem(GSA_RESULT_ELEM *result_elem)
{

    SYSTEM_STATUS sys_status = SYSTEMSTRING_STATUS_OK;
    uint32_t loop_count;
    GSA_RESULT_ELEMENT_DLNA_AUDIO_ASSET* paudio_asset = NULL;
    GSA_RESULT_ELEMENT_DLNA_IMAGE_ASSET* pImage_asset = NULL;
    GSA_RESULT_ELEMENT_DLNA_VIDEO_ASSET* pVideo_asset = NULL;
    GSA_PARAMETER_BAG* pParam_bag = NULL;
    GSA_DLNA_OBJECT_LOCATOR* pDlna_locator = NULL;
    GSA_RESULT_ELEMENT_DLNA_CONTAINER* pContainer = NULL;
    GSA_RESULT_ELEMENT_DLNA_GENRE*     pGenre = NULL;
    GSA_RESULT_ELEMENT_DLNA_ALBUM* pAlbum = NULL;
    GSA_RESULT_ELEMENT_DLNA_MUSIC_ALBUM* pMusic_album = NULL;
    GSA_RESULT_ELEMENT_DLNA_TEXT_ITEM*		pText_item = NULL;
    GSA_RESULT_ELEMENT_DLNA_PLAYLIST_ITEM*		pPlaylist_item = NULL;

    GSA_DBG_ENTER(("GSA_INT_DestroySearchResultElem"));

    if(true == result_elem->is_collapsed)
    {
        if(SYSTEMSTRING_NULL_HANDLE != result_elem->collapsed_info.collapse_title)
        {
            sys_status = SYSTEMSTRING_Destroy((SYSTEMSTRING_Handle )result_elem->collapsed_info.collapse_title);
            if(SYSTEMSTRING_STATUS_OK != sys_status)
            {
                GSA_DBG_ERROR(("SYSTEMSTRING_Destroy failed for collapse title system string"));
            }
        }
        if(SYSTEMSTRING_NULL_HANDLE != result_elem->collapsed_info.collapse_id)
        {
            sys_status = SYSTEMSTRING_Destroy((SYSTEMSTRING_Handle )result_elem->collapsed_info.collapse_id);
            if(SYSTEMSTRING_STATUS_OK != sys_status)
            {
                GSA_DBG_ERROR(("SYSTEMSTRING_Destroy failed for collapse id system string"));
            }
        }
    }

    GSA_DBG_INFO(("Result_elem type to be deleted :%d",result_elem->type));
    switch(result_elem->type)
    {
        /* Inside each case destroy anything that is particular to that result element */
        case GSA_RESULT_ELEM_TYPE_SI_EVENT:
        {
            GSA_DBG_INFO(("Deleting GSA_RESULT_ELEM_TYPE_SI_EVENT"));

            (void)GSA_INT_StringFree(&(result_elem->elem.si_info.result_name), GSA_UTIL_STRING_TYPE_API_RESULT_STR);

            (void)GSA_INT_StringFree(&(result_elem->elem.si_info.sort_name), GSA_UTIL_STRING_TYPE_API_RESULT_STR);

            if(result_elem->elem.si_info.thumbnail_url != SYSTEMSTRING_NULL_HANDLE)
            {
                sys_status = SYSTEMSTRING_Destroy((SYSTEMSTRING_Handle)result_elem->elem.si_info.thumbnail_url);
                if(SYSTEMSTRING_STATUS_OK != sys_status)
                {
                    GSA_DBG_ERROR(("SYSTEMSTRING_Destroyfailed for si thumbnail_url"));
                }
            }

            if((GSA_LOCATOR_TYPE_SERIALIZED_SYSTEM_LOCATOR == result_elem->elem.si_info.locator.type) ||
                (GSA_LOCATOR_TYPE_DVB_REF == result_elem->elem.si_info.locator.type) ||
                (GSA_LOCATOR_TYPE_SERVICE_REF == result_elem->elem.si_info.locator.type))
            {
                GSA_PORT_free(result_elem->elem.si_info.locator.locator.aggr_id.pData);
            }
            else if(GSA_LOCATOR_TYPE_DLNA_OBJECT == result_elem->elem.si_info.locator.type)
            {
                pDlna_locator = (GSA_DLNA_OBJECT_LOCATOR*)result_elem->elem.si_info.locator.locator.aggr_id.pData;
                if(pDlna_locator != NULL)
                {
                    (void)GSA_INT_StringFree(&pDlna_locator->object_id,
                                                GSA_UTIL_STRING_TYPE_API_RESULT_STR);
                    (void)GSA_INT_StringFree(&pDlna_locator->server_udn,
                                                GSA_UTIL_STRING_TYPE_API_RESULT_STR);
                    GSA_PORT_free(pDlna_locator);
                }
            }
            else if(GSA_LOCATOR_TYPE_SYSTEM_LOCATOR == result_elem->elem.si_info.locator.type)
            {
                if((SYSTEMLOCATOR_ILLEGAL_HANDLE != result_elem->elem.si_info.locator.locator.locator_handle) &&
                    (SYSTEMLOCATOR_NULL_HANDLE != result_elem->elem.si_info.locator.locator.locator_handle))
                {
                    sys_status = SYSTEMLOCATOR_Delete(result_elem->elem.si_info.locator.locator.locator_handle);
                    if(SYSTEMLOCATOR_STATUS_OK != sys_status)
                    {
                        GSA_DBG_ERROR(("SYSTEMLOCATOR_Delete failed"));
                    }
                }
                else
                {
                    GSA_DBG_ERROR(("SYSTEMLOCATOR handle for GSA_RESULT_ELEM_TYPE_SI_EVENT is ILLEGAL or NULL handle"));
                }
            }
            else
            {
                GSA_DBG_INFO(("result_elem->elem.si_info.locator.type : %d ",result_elem->elem.si_info.locator.type));
            }

            if( GSA_INVALID_HANDLE !=
                result_elem->elem.si_info.extended_info)
            {
                (void)GSA_PARAMMGR_ParameterBagDestroy(result_elem->elem.si_info.extended_info);
            }
            break;
        }
        case GSA_RESULT_ELEM_TYPE_DVR_EVENT:
        {
            GSA_DBG_INFO(("Deleting GSA_RESULT_ELEM_TYPE_DVR_EVENT"));

            (void)GSA_INT_StringFree(&(result_elem->elem.dvr_info.result_name), GSA_UTIL_STRING_TYPE_API_RESULT_STR);

            (void)GSA_INT_StringFree(&(result_elem->elem.dvr_info.sort_name), GSA_UTIL_STRING_TYPE_API_RESULT_STR);

            if(result_elem->elem.dvr_info.thumbnail_url != SYSTEMSTRING_NULL_HANDLE)
            {
                sys_status = SYSTEMSTRING_Destroy((SYSTEMSTRING_Handle)result_elem->elem.dvr_info.thumbnail_url);
                if(SYSTEMSTRING_STATUS_OK != sys_status)
                {
                    GSA_DBG_ERROR(("SYSTEMSTRING_Destroyfailed for dvr_info thumbnail_url"));
                }
            }

            if((GSA_LOCATOR_TYPE_SERIALIZED_SYSTEM_LOCATOR == result_elem->elem.dvr_info.locator.type) ||
                (GSA_LOCATOR_TYPE_DVB_REF == result_elem->elem.dvr_info.locator.type) ||
                (GSA_LOCATOR_TYPE_SERVICE_REF == result_elem->elem.dvr_info.locator.type))
            {
                GSA_PORT_free(result_elem->elem.dvr_info.locator.locator.aggr_id.pData);
            }
            else if(GSA_LOCATOR_TYPE_SYSTEM_LOCATOR == result_elem->elem.dvr_info.locator.type)
            {
                if((SYSTEMLOCATOR_ILLEGAL_HANDLE != result_elem->elem.dvr_info.locator.locator.locator_handle) &&
                    (SYSTEMLOCATOR_NULL_HANDLE != result_elem->elem.dvr_info.locator.locator.locator_handle))
                {
                    sys_status = SYSTEMLOCATOR_Delete(result_elem->elem.dvr_info.locator.locator.locator_handle);
                    if(SYSTEMLOCATOR_STATUS_OK != sys_status)
                    {
                        GSA_DBG_ERROR(("SYSTEMLOCATOR_Delete failed"));
                    }
                }
                else
                {
                    GSA_DBG_ERROR(("SYSTEMLOCATOR handle for GSA_RESULT_ELEM_TYPE_DVR_EVENT is ILLEGAL or NULL handle"));
                }

                if((SYSTEMLOCATOR_ILLEGAL_HANDLE != result_elem->elem.dvr_info.channel_locator.locator.locator_handle) &&
                    (SYSTEMLOCATOR_NULL_HANDLE != result_elem->elem.dvr_info.channel_locator.locator.locator_handle))
                {
                    sys_status = SYSTEMLOCATOR_Delete(result_elem->elem.dvr_info.channel_locator.locator.locator_handle);
                    if(SYSTEMLOCATOR_STATUS_OK != sys_status)
                    {
                        GSA_DBG_ERROR(("SYSTEMLOCATOR_Delete failed"));
                    }
                }
                else
                {
                    GSA_DBG_ERROR(("SYSTEMLOCATOR handle for GSA_RESULT_ELEM_TYPE_DVR_EVENT is ILLEGAL or NULL handle"));
                }

            }
            else if(GSA_LOCATOR_TYPE_DLNA_OBJECT == result_elem->elem.dvr_info.locator.type)
            {
                pDlna_locator = (GSA_DLNA_OBJECT_LOCATOR*)result_elem->elem.dvr_info.locator.locator.aggr_id.pData;
                if(pDlna_locator != NULL)
                {
                    (void)GSA_INT_StringFree(&pDlna_locator->object_id,
                                                GSA_UTIL_STRING_TYPE_API_RESULT_STR);
                    (void)GSA_INT_StringFree(&pDlna_locator->server_udn,
                                                GSA_UTIL_STRING_TYPE_API_RESULT_STR);

                    GSA_PORT_free(pDlna_locator);
                }
            }
            else
            {
                GSA_DBG_INFO(("result_elem->elem.dvr_info.locator.type: %d ",result_elem->elem.dvr_info.locator.type));
            }
            if( GSA_INVALID_HANDLE !=
                result_elem->elem.dvr_info.extended_info)
            {
                (void)GSA_PARAMMGR_ParameterBagDestroy(result_elem->elem.dvr_info.extended_info);
            }
            break;
        }

        case GSA_RESULT_ELEM_TYPE_VOD_ASSET:
        {
            GSA_DBG_INFO(("Deleting GSA_RESULT_ELEM_TYPE_VOD_ASSET"));

            (void)GSA_INT_StringFree(&(result_elem->elem.vod_info.result_name), GSA_UTIL_STRING_TYPE_API_RESULT_STR);

            (void)GSA_INT_StringFree(&(result_elem->elem.vod_info.sort_name), GSA_UTIL_STRING_TYPE_API_RESULT_STR);

            if(result_elem->elem.vod_info.thumbnail_url != SYSTEMSTRING_NULL_HANDLE)
            {
                sys_status = SYSTEMSTRING_Destroy((SYSTEMSTRING_Handle)result_elem->elem.vod_info.thumbnail_url);
                if(SYSTEMSTRING_STATUS_OK != sys_status)
                {
                    GSA_DBG_ERROR(("SYSTEMSTRING_Destroyfailed for vod_info thumbnail_url"));
                }
            }

            if((GSA_LOCATOR_TYPE_SERIALIZED_SYSTEM_LOCATOR == result_elem->elem.vod_info.locator.type)||
                (GSA_LOCATOR_TYPE_DVB_REF == result_elem->elem.vod_info.locator.type) ||
                (GSA_LOCATOR_TYPE_SERVICE_REF == result_elem->elem.vod_info.locator.type))
            {
                GSA_PORT_free(result_elem->elem.vod_info.locator.locator.aggr_id.pData);
            }
            else if(GSA_LOCATOR_TYPE_DLNA_OBJECT == result_elem->elem.vod_info.locator.type)
            {
                pDlna_locator = (GSA_DLNA_OBJECT_LOCATOR*)result_elem->elem.vod_info.locator.locator.aggr_id.pData;
                if(pDlna_locator != NULL)
                {
                    (void)GSA_INT_StringFree(&pDlna_locator->object_id,
                                                GSA_UTIL_STRING_TYPE_API_RESULT_STR);
                    (void)GSA_INT_StringFree(&pDlna_locator->server_udn,
                                                GSA_UTIL_STRING_TYPE_API_RESULT_STR);
                    GSA_PORT_free(pDlna_locator);
                }
            }
            else if(GSA_LOCATOR_TYPE_SYSTEM_LOCATOR == result_elem->elem.vod_info.locator.type)
            {
                if((SYSTEMLOCATOR_ILLEGAL_HANDLE != result_elem->elem.vod_info.locator.locator.locator_handle) &&
                    (SYSTEMLOCATOR_NULL_HANDLE != result_elem->elem.vod_info.locator.locator.locator_handle))
                {
                    sys_status = SYSTEMLOCATOR_Delete(result_elem->elem.vod_info.locator.locator.locator_handle);
                    if(SYSTEMLOCATOR_STATUS_OK != sys_status)
                    {
                        GSA_DBG_ERROR(("SYSTEMLOCATOR_Delete failed"));
                    }
                }
                else
                {
                    GSA_DBG_ERROR(("SYSTEMLOCATOR handle for GSA_RESULT_ELEM_TYPE_VOD_ASSET is ILLEGAL or NULL handle"));
                }
            }
            else
            {
                GSA_DBG_INFO(("result_elem->elem.vod_info.locator.type : %d",result_elem->elem.vod_info.locator.type));
            }


            if( GSA_INVALID_HANDLE !=
                result_elem->elem.vod_info.extended_info)
            {
                (void)GSA_PARAMMGR_ParameterBagDestroy(result_elem->elem.vod_info.extended_info);
            }
            break;
        }

        case GSA_RESULT_ELEM_TYPE_PDL_ASSET:
        {

            GSA_DBG_INFO(("Deleting GSA_RESULT_ELEM_TYPE_PDL_ASSET"));

            (void)GSA_INT_StringFree(&(result_elem->elem.pdl_info.result_name), GSA_UTIL_STRING_TYPE_API_RESULT_STR);

            (void)GSA_INT_StringFree(&(result_elem->elem.pdl_info.sort_name), GSA_UTIL_STRING_TYPE_API_RESULT_STR);

            if(result_elem->elem.pdl_info.thumbnail_url != SYSTEMSTRING_NULL_HANDLE)
            {
                sys_status = SYSTEMSTRING_Destroy((SYSTEMSTRING_Handle *)result_elem->elem.pdl_info.thumbnail_url);
                if(SYSTEMSTRING_STATUS_OK != sys_status)
                {
                    GSA_DBG_ERROR(("SYSTEMSTRING_Destroyfailed for pdl_info thumbnail_url"));
                }
            }

            if((GSA_LOCATOR_TYPE_SERIALIZED_SYSTEM_LOCATOR == result_elem->elem.pdl_info.locator.type)||
                (GSA_LOCATOR_TYPE_DVB_REF == result_elem->elem.pdl_info.locator.type) ||
                (GSA_LOCATOR_TYPE_SERVICE_REF == result_elem->elem.pdl_info.locator.type))
            {
                GSA_PORT_free(result_elem->elem.pdl_info.locator.locator.aggr_id.pData);

            }
            else if(GSA_LOCATOR_TYPE_DLNA_OBJECT == result_elem->elem.pdl_info.locator.type)
            {
                pDlna_locator = (GSA_DLNA_OBJECT_LOCATOR*)result_elem->elem.pdl_info.locator.locator.aggr_id.pData;
                if(pDlna_locator != NULL)
                {
                    (void)GSA_INT_StringFree(&pDlna_locator->object_id,
                                                GSA_UTIL_STRING_TYPE_API_RESULT_STR);
                    (void)GSA_INT_StringFree(&pDlna_locator->server_udn,
                                                GSA_UTIL_STRING_TYPE_API_RESULT_STR);
                    GSA_PORT_free(pDlna_locator);
                }
            }
            else if(GSA_LOCATOR_TYPE_SYSTEM_LOCATOR == result_elem->elem.pdl_info.locator.type)
            {
                if((SYSTEMLOCATOR_ILLEGAL_HANDLE != result_elem->elem.pdl_info.locator.locator.locator_handle) &&
                    (SYSTEMLOCATOR_NULL_HANDLE != result_elem->elem.pdl_info.locator.locator.locator_handle))
                {
                    sys_status = SYSTEMLOCATOR_Delete(result_elem->elem.pdl_info.locator.locator.locator_handle);
                    if(SYSTEMLOCATOR_STATUS_OK != sys_status)
                    {
                        GSA_DBG_ERROR(("SYSTEMLOCATOR_Delete failed"));
                    }
                }
                else
                {
                    GSA_DBG_ERROR(("SYSTEMLOCATOR handle for GSA_RESULT_ELEM_TYPE_PDL_ASSET is ILLEGAL or NULL handle"));
                }
            }
            else
            {
                GSA_DBG_INFO(("result_elem->elem.pdl_info.locator.type: %d ",result_elem->elem.pdl_info.locator.type));
            }

            if( GSA_INVALID_HANDLE !=
                result_elem->elem.pdl_info.extended_info)
            {
                (void)GSA_PARAMMGR_ParameterBagDestroy(result_elem->elem.pdl_info.extended_info);
            }
            break;
        }

        case GSA_RESULT_ELEM_TYPE_RESTART_TV_ASSET:
        {

            GSA_DBG_INFO(("Deleting GSA_RESULT_ELEM_TYPE_RESTART_TV_ASSET"));

            (void)GSA_INT_StringFree(&(result_elem->elem.restart_info.result_name),
                                                GSA_UTIL_STRING_TYPE_API_RESULT_STR);

            (void)GSA_INT_StringFree(&(result_elem->elem.restart_info.sort_name),
                                                GSA_UTIL_STRING_TYPE_API_RESULT_STR);

            if(result_elem->elem.restart_info.thumbnail_url != SYSTEMSTRING_NULL_HANDLE)
            {
                sys_status = SYSTEMSTRING_Destroy((SYSTEMSTRING_Handle)result_elem->elem.restart_info.thumbnail_url);
                if(SYSTEMSTRING_STATUS_OK != sys_status)
                {
                    GSA_DBG_ERROR(("SYSTEMSTRING_Destroyfailed for restart_info thumbnail_url"));
                }
            }

            if((GSA_LOCATOR_TYPE_SERIALIZED_SYSTEM_LOCATOR == result_elem->elem.restart_info.locator.type)||
                (GSA_LOCATOR_TYPE_DVB_REF == result_elem->elem.restart_info.locator.type) ||
                (GSA_LOCATOR_TYPE_SERVICE_REF == result_elem->elem.restart_info.locator.type))
            {
                GSA_PORT_free(result_elem->elem.restart_info.locator.locator.aggr_id.pData);
            }
            else if(GSA_LOCATOR_TYPE_DLNA_OBJECT == result_elem->elem.restart_info.locator.type)
            {
                pDlna_locator = (GSA_DLNA_OBJECT_LOCATOR*)result_elem->elem.restart_info.locator.locator.aggr_id.pData;
                if(pDlna_locator != NULL)
                {
                    (void)GSA_INT_StringFree(&pDlna_locator->object_id,
                                                GSA_UTIL_STRING_TYPE_API_RESULT_STR);
                    (void)GSA_INT_StringFree(&pDlna_locator->server_udn,
                                                GSA_UTIL_STRING_TYPE_API_RESULT_STR);
                    GSA_PORT_free(pDlna_locator);
                }
            }
            else if(GSA_LOCATOR_TYPE_SYSTEM_LOCATOR == result_elem->elem.restart_info.locator.type)
            {
                if((SYSTEMLOCATOR_ILLEGAL_HANDLE!=result_elem->elem.restart_info.locator.locator.locator_handle) &&
                    (SYSTEMLOCATOR_NULL_HANDLE!=result_elem->elem.restart_info.locator.locator.locator_handle))
                {
                    sys_status = SYSTEMLOCATOR_Delete(result_elem->elem.restart_info.locator.locator.locator_handle);
                    if(SYSTEMLOCATOR_STATUS_OK != sys_status)
                    {
                        GSA_DBG_ERROR(("SYSTEMLOCATOR_Delete failed"));
                    }
                }
                else
                {
                    GSA_DBG_ERROR(("SYSTEMLOCATOR handle for GSA_RESULT_ELEM_TYPE_RESTART_TV_ASSET is ILLEGAL or NULL handle"));
                }
            }
            else
            {
                GSA_DBG_INFO(("result_elem->elem.restart_info.locator.type: %d ",result_elem->elem.restart_info.locator.type));
            }

            if( GSA_INVALID_HANDLE != result_elem->elem.restart_info.extended_info)
            {
                (void)GSA_PARAMMGR_ParameterBagDestroy(result_elem->elem.restart_info.extended_info);
            }
            break;
        }

        case GSA_RESULT_ELEM_TYPE_CATCHUP_TV_ASSET:
        {
            GSA_DBG_INFO(("Deleting GSA_RESULT_ELEM_TYPE_CATCHUP_TV_ASSET"));

            (void)GSA_INT_StringFree(&(result_elem->elem.catchup_info.result_name),
                                                GSA_UTIL_STRING_TYPE_API_RESULT_STR);

            (void)GSA_INT_StringFree(&(result_elem->elem.catchup_info.sort_name),
                                                GSA_UTIL_STRING_TYPE_API_RESULT_STR);

            if(result_elem->elem.catchup_info.thumbnail_url != SYSTEMSTRING_NULL_HANDLE)
            {
                sys_status = SYSTEMSTRING_Destroy((SYSTEMSTRING_Handle)result_elem->elem.catchup_info.thumbnail_url);
                if(SYSTEMSTRING_STATUS_OK != sys_status)
                {
                    GSA_DBG_ERROR(("SYSTEMSTRING_Destroyfailed for catchup_info thumbnail_url"));
                }
            }

            if((GSA_LOCATOR_TYPE_SERIALIZED_SYSTEM_LOCATOR == result_elem->elem.catchup_info.locator.type)||
                (GSA_LOCATOR_TYPE_DVB_REF == result_elem->elem.catchup_info.locator.type) ||
                (GSA_LOCATOR_TYPE_SERVICE_REF == result_elem->elem.catchup_info.locator.type))
            {
                GSA_PORT_free(result_elem->elem.catchup_info.locator.locator.aggr_id.pData);
            }
            else if(GSA_LOCATOR_TYPE_DLNA_OBJECT == result_elem->elem.catchup_info.locator.type)
            {
                pDlna_locator = (GSA_DLNA_OBJECT_LOCATOR*)result_elem->elem.catchup_info.locator.locator.aggr_id.pData;
                if(pDlna_locator != NULL)
                {
                    (void)GSA_INT_StringFree(&pDlna_locator->object_id,
                                                GSA_UTIL_STRING_TYPE_API_RESULT_STR);
                    (void)GSA_INT_StringFree(&pDlna_locator->server_udn,
                                                GSA_UTIL_STRING_TYPE_API_RESULT_STR);
                    GSA_PORT_free(pDlna_locator);
                }
            }
            else if(GSA_LOCATOR_TYPE_SYSTEM_LOCATOR == result_elem->elem.catchup_info.locator.type)
            {
                if((SYSTEMLOCATOR_ILLEGAL_HANDLE != result_elem->elem.catchup_info.locator.locator.locator_handle) &&
                    (SYSTEMLOCATOR_NULL_HANDLE != result_elem->elem.catchup_info.locator.locator.locator_handle))
                {
                    sys_status = SYSTEMLOCATOR_Delete(result_elem->elem.catchup_info.locator.locator.locator_handle);
                    if(SYSTEMLOCATOR_STATUS_OK != sys_status)
                    {
                        GSA_DBG_ERROR(("SYSTEMLOCATOR_Delete failed"));
                    }
                }
                else
                {
                    GSA_DBG_ERROR(("SYSTEMLOCATOR handle for GSA_RESULT_ELEM_TYPE_CATCHUP_TV_ASSET is ILLEGAL or NULL handle"));
                }
            }
            else
            {
                GSA_DBG_INFO(("result_elem->elem.catchup_info.locator.type: %d ",result_elem->elem.catchup_info.locator.type));
            }


            if( GSA_INVALID_HANDLE !=
                result_elem->elem.catchup_info.extended_info)
            {
                (void)GSA_PARAMMGR_ParameterBagDestroy(result_elem->elem.catchup_info.extended_info);
            }

            break;
        }

        case GSA_RESULT_ELEM_TYPE_DLNA_ASSET:
        {
            GSA_DBG_INFO(("Deleting GSA_RESULT_ELEM_TYPE_DLNA_ASSET"));

            switch(result_elem->elem.dlna_info.asset_type)
            {
                GSA_DBG_INFO(("Result_elem Dlna asset type to be deleted :%d",result_elem->elem.dlna_info.asset_type));

                /* lint -fallthrough */
                case GSA_RESULT_DLNA_ASSET_TYPE_AUDIO:
                case GSA_RESULT_DLNA_ASSET_TYPE_AUDIO_EXT:
                case GSA_RESULT_DLNA_ASSET_TYPE_MUSIC_TRACK:
                case GSA_RESULT_DLNA_ASSET_TYPE_AUDIO_BROADCAST:
                case GSA_RESULT_DLNA_ASSET_TYPE_AUDIO_BOOK:
                {
                    if(result_elem->elem.dlna_info.asset_type == GSA_RESULT_DLNA_ASSET_TYPE_AUDIO)
                    {
                        paudio_asset = &result_elem->elem.dlna_info.dlna.audio_asset;
                        pParam_bag = NULL;
                    }
                    else if(result_elem->elem.dlna_info.asset_type == GSA_RESULT_DLNA_ASSET_TYPE_AUDIO_EXT)
                    {

                        paudio_asset = &result_elem->elem.dlna_info.dlna.audio_asset_ext.audio_asset_prop;
                        pParam_bag = &result_elem->elem.dlna_info.dlna.audio_asset_ext.extended_info;
                    }
                    else if(result_elem->elem.dlna_info.asset_type == GSA_RESULT_DLNA_ASSET_TYPE_MUSIC_TRACK)
                    {
                        paudio_asset = &result_elem->elem.dlna_info.dlna.aud_music_track.audio_asset_prop.audio_asset_prop;
                        pParam_bag = &result_elem->elem.dlna_info.dlna.aud_music_track.audio_asset_prop.extended_info;
                    }
                    else if(result_elem->elem.dlna_info.asset_type == GSA_RESULT_DLNA_ASSET_TYPE_AUDIO_BROADCAST)
                    {

                        paudio_asset = &result_elem->elem.dlna_info.dlna.aud_broadcast.audio_asset_prop.audio_asset_prop;
                        pParam_bag = &result_elem->elem.dlna_info.dlna.aud_broadcast.audio_asset_prop.extended_info;

                        (void)GSA_INT_StringFree(&result_elem->elem.dlna_info.dlna.aud_broadcast.radio_band,
                                                    GSA_UTIL_STRING_TYPE_API_RESULT_STR);
                        (void)GSA_INT_StringFree(&result_elem->elem.dlna_info.dlna.aud_broadcast.radio_station_id,
                                                    GSA_UTIL_STRING_TYPE_API_RESULT_STR);
                    }
                    else if(result_elem->elem.dlna_info.asset_type == GSA_RESULT_DLNA_ASSET_TYPE_AUDIO_BOOK)
                    {
                        paudio_asset = &result_elem->elem.dlna_info.dlna.aud_book.audio_asset_prop.audio_asset_prop;
                        pParam_bag = &result_elem->elem.dlna_info.dlna.aud_book.audio_asset_prop.extended_info;
                    }
                    else
                    {
                        GSA_DBG_INFO(("result_elem->elem.dlna_info.asset_type: %d ",result_elem->elem.dlna_info.asset_type));
                    }

                    GSA_DBG_INFO(("Deleting GSA_RESULT_DLNA_ASSET_TYPE_AUDIO/ AUDIO EXT"));

                    if(paudio_asset != NULL)
                    {
                        (void)GSA_INT_StringFree(&paudio_asset->title,
                                                GSA_UTIL_STRING_TYPE_API_RESULT_STR);

                        (void)GSA_INT_StringFree(&paudio_asset->sort_name,
                                                GSA_UTIL_STRING_TYPE_API_RESULT_STR);

                        (void)GSA_INT_StringFree(&paudio_asset->composer,
                                                GSA_UTIL_STRING_TYPE_API_RESULT_STR);

                        GSA_INT_DestroyGSALocator(&paudio_asset->album_art);
                        GSA_INT_DestroyGSALocator(&paudio_asset->lyrics);
                        GSA_INT_DestroyGSALocator(&paudio_asset->locator);

                        GSA_DBG_INFO(("GSA_RESULT_DLNA_ASSET_TYPE_AUDIO nb_albums:%d",paudio_asset->nb_albums));

                        if((paudio_asset->nb_albums > 0) &&
                            (NULL != paudio_asset->pAlbums))
                        {
                            GSA_DBG_INFO(("GSA_RESULT_DLNA_ASSET_TYPE_AUDIO pAlbum not NULL"));
                            for(loop_count = 0U;
                                loop_count < paudio_asset->nb_albums ;
                                loop_count++)
                            {
                                (void)GSA_INT_StringFree(&paudio_asset->pAlbums[loop_count],
                                                                    GSA_UTIL_STRING_TYPE_API_RESULT_STR);
                            }
                            GSA_PORT_free((void *)paudio_asset->pAlbums);
                        }

                        GSA_DBG_INFO(("GSA_RESULT_DLNA_ASSET_TYPE_AUDIO nb_genres:%d",paudio_asset->nb_genres));

                        if((paudio_asset->nb_genres> 0) &&
                            (NULL != paudio_asset->pGenres))
                        {
                            for(loop_count = 0U;
                                loop_count < paudio_asset->nb_genres ;
                                loop_count++)
                            {
                                (void)GSA_INT_StringFree(&paudio_asset->pGenres[loop_count],
                                                                    GSA_UTIL_STRING_TYPE_API_RESULT_STR);
                            }
                            GSA_PORT_free((void *)paudio_asset->pGenres);
                        }

                        GSA_DBG_INFO(("GSA_RESULT_DLNA_ASSET_TYPE_AUDIO nb_artists:%d",paudio_asset->nb_artists));

                        if((paudio_asset->nb_artists> 0) &&
                            (NULL != paudio_asset->pArtists))
                        {
                            for(loop_count = 0U;
                                loop_count < paudio_asset->nb_artists ;
                                loop_count++)
                            {
                                (void)GSA_INT_StringFree(&paudio_asset->pArtists[loop_count],
                                                            GSA_UTIL_STRING_TYPE_API_RESULT_STR);
                            }
                            GSA_PORT_free((void *)paudio_asset->pArtists);
                        }
                    }

                    if(pParam_bag != NULL)
                    {
                        (void)GSA_PARAMMGR_ParameterBagDestroy(*pParam_bag);
                    }
                    break;
                }

                case GSA_RESULT_DLNA_ASSET_TYPE_IMAGE:
                case GSA_RESULT_DLNA_ASSET_TYPE_IMAGE_EXT:
                case GSA_RESULT_DLNA_ASSET_TYPE_PHOTO:
                {
                    if(result_elem->elem.dlna_info.asset_type == GSA_RESULT_DLNA_ASSET_TYPE_IMAGE_EXT)
                    {
                        pImage_asset = &result_elem->elem.dlna_info.dlna.image_asset_ext.image_asset_prop;
                        pParam_bag = &result_elem->elem.dlna_info.dlna.image_asset_ext.extended_info;
                    }
                    else if(result_elem->elem.dlna_info.asset_type == GSA_RESULT_DLNA_ASSET_TYPE_PHOTO)
                    {
                        pImage_asset = &result_elem->elem.dlna_info.dlna.photo.image_asset_prop.image_asset_prop;
                        pParam_bag = &result_elem->elem.dlna_info.dlna.photo.image_asset_prop.extended_info;
                    }
                    else
                    {
                        pImage_asset = &result_elem->elem.dlna_info.dlna.image_asset;
                        pParam_bag = NULL;
                    }


                    GSA_DBG_INFO(("Deleting GSA_RESULT_DLNA_ASSET_TYPE_IMAGE"));

                    (void)GSA_INT_StringFree(&pImage_asset->result_name,
                                                GSA_UTIL_STRING_TYPE_API_RESULT_STR);
                    (void)GSA_INT_StringFree(&pImage_asset->sort_name,
                                                GSA_UTIL_STRING_TYPE_API_RESULT_STR);

                    GSA_INT_DestroyGSALocator(&pImage_asset->locator);

                    if(pParam_bag != NULL)
                    {
                        (void)GSA_PARAMMGR_ParameterBagDestroy(*pParam_bag);
                    }

                    break;
                }

                case GSA_RESULT_DLNA_ASSET_TYPE_VIDEO:
                case GSA_RESULT_DLNA_ASSET_TYPE_VIDEO_EXT:
                case GSA_RESULT_DLNA_ASSET_TYPE_MOVIE:
                case GSA_RESULT_DLNA_ASSET_TYPE_VIDEO_BROADCAST:
                case GSA_RESULT_DLNA_ASSET_TYPE_MUSIC_VIDEO_CLIP:
                {
                    if(result_elem->elem.dlna_info.asset_type == GSA_RESULT_DLNA_ASSET_TYPE_VIDEO_EXT)
                    {
                        pVideo_asset = &result_elem->elem.dlna_info.dlna.video_asset_ext.video_asset_prop;
                        pParam_bag = &result_elem->elem.dlna_info.dlna.video_asset_ext.extended_info;
                    }
                    else if(result_elem->elem.dlna_info.asset_type == GSA_RESULT_DLNA_ASSET_TYPE_VIDEO)
                    {
                        pVideo_asset = &result_elem->elem.dlna_info.dlna.video_asset;
                        pParam_bag = NULL;
                    }
                    else if(result_elem->elem.dlna_info.asset_type == GSA_RESULT_DLNA_ASSET_TYPE_MOVIE)
                    {
                        pVideo_asset = &result_elem->elem.dlna_info.dlna.vid_movie.video_asset_prop.video_asset_prop;
                        pParam_bag = &result_elem->elem.dlna_info.dlna.vid_movie.video_asset_prop.extended_info;

                        (void)GSA_INT_StringFree(&result_elem->elem.dlna_info.dlna.vid_movie.channel_name,
                                                    GSA_UTIL_STRING_TYPE_API_RESULT_STR);
                    }
                    else if(result_elem->elem.dlna_info.asset_type == GSA_RESULT_DLNA_ASSET_TYPE_VIDEO_BROADCAST)
                    {
                        pVideo_asset = &result_elem->elem.dlna_info.dlna.vid_video_broadcast.video_asset_prop.video_asset_prop;
                        pParam_bag = &result_elem->elem.dlna_info.dlna.vid_video_broadcast.video_asset_prop.extended_info;
                    }
                    else if(result_elem->elem.dlna_info.asset_type == GSA_RESULT_DLNA_ASSET_TYPE_MUSIC_VIDEO_CLIP)
                    {
                        pVideo_asset = &result_elem->elem.dlna_info.dlna.vid_music_video_clip.video_asset_prop.video_asset_prop;
                        pParam_bag = &result_elem->elem.dlna_info.dlna.vid_music_video_clip.video_asset_prop.extended_info;
                    }
                    else
                    {
                        GSA_DBG_INFO(("result_elem->elem.dlna_info.asset_type: %d ",result_elem->elem.dlna_info.asset_type));
                    }

                    if(pVideo_asset != NULL)
                    {
                        (void)GSA_INT_StringFree(&pVideo_asset->result_name,
                                                    GSA_UTIL_STRING_TYPE_API_RESULT_STR);
                        (void)GSA_INT_StringFree(&pVideo_asset->sort_name,
                                                    GSA_UTIL_STRING_TYPE_API_RESULT_STR);
                        (void)GSA_INT_StringFree(&pVideo_asset->series_name,
                                                    GSA_UTIL_STRING_TYPE_API_RESULT_STR);
                        (void)GSA_INT_StringFree(&pVideo_asset->synopsis,
                                                    GSA_UTIL_STRING_TYPE_API_RESULT_STR);
                        (void)GSA_INT_StringFree(&pVideo_asset->parental_rating_string,
                                                    GSA_UTIL_STRING_TYPE_API_RESULT_STR);
                        (void)GSA_INT_StringFree(&pVideo_asset->user_rating,
                                                    GSA_UTIL_STRING_TYPE_API_RESULT_STR);

                        GSA_INT_DestroyGSALocator(&pVideo_asset->thumbnail);

                        GSA_DBG_INFO(("GSA_RESULT_DLNA_ASSET_TYPE_VIDEO nb_actors:%d",pVideo_asset->nb_actors));
                        if((pVideo_asset->nb_actors > 0) &&
                            (NULL != pVideo_asset->pActors))
                        {
                            for(loop_count = 0U;
                                loop_count < pVideo_asset->nb_actors ;
                                loop_count++)
                            {
                                (void)GSA_INT_StringFree(&pVideo_asset->pActors[loop_count],
                                                            GSA_UTIL_STRING_TYPE_API_RESULT_STR);
                            }
                            GSA_PORT_free((void *)pVideo_asset->pActors);
                        }


                        GSA_DBG_INFO(("GSA_RESULT_DLNA_ASSET_TYPE_VIDEO nb_genres:%d", pVideo_asset->nb_genres));
                        if((pVideo_asset->nb_genres > 0) &&
                        (NULL != pVideo_asset->pGenres))
                        {
                            for(loop_count = 0U;
                                loop_count < pVideo_asset->nb_genres ;
                                loop_count++)
                            {
                                (void)GSA_INT_StringFree(&pVideo_asset->pGenres[loop_count],
                                                            GSA_UTIL_STRING_TYPE_API_RESULT_STR);
                            }
                            GSA_PORT_free((void *)pVideo_asset->pGenres);
                        }

                        GSA_DBG_INFO(("GSA_RESULT_DLNA_ASSET_TYPE_VIDEO nb_directors:%d", pVideo_asset->nb_directors));

                        if((pVideo_asset->nb_directors > 0) &&
                        (NULL != pVideo_asset->pDirectors))
                        {
                            for(loop_count = 0U;
                                loop_count < pVideo_asset->nb_directors ;
                                loop_count++)
                            {
                                (void)GSA_INT_StringFree(&pVideo_asset->pDirectors[loop_count],
                                                            GSA_UTIL_STRING_TYPE_API_RESULT_STR);
                            }
                            GSA_PORT_free((void *)pVideo_asset->pDirectors);
                        }

                        GSA_INT_DestroyGSALocator(&pVideo_asset->locator);
                    }
                    if(pParam_bag != NULL)
                    {
                        (void)GSA_PARAMMGR_ParameterBagDestroy(*pParam_bag);
                    }

                    /*WHY USER RATING AND PARENTAL RATING STRINGS ARE NOT DESTROYED*/
                    break;

                }

                case GSA_RESULT_DLNA_ASSET_TYPE_PLAYLIST_ITEM:
                {
                    pPlaylist_item = &result_elem->elem.dlna_info.dlna.itm_playlist_item;


                    (void)GSA_INT_StringFree(&pPlaylist_item->result_name,
                                                GSA_UTIL_STRING_TYPE_API_RESULT_STR);
                    (void)GSA_INT_StringFree(&pPlaylist_item->sort_name,
                                                GSA_UTIL_STRING_TYPE_API_RESULT_STR);
                    (void)GSA_INT_StringFree(&pPlaylist_item->synopsis,
                                                GSA_UTIL_STRING_TYPE_API_RESULT_STR);

                    if((pPlaylist_item->nb_genres > 0) &&
                    (NULL != pPlaylist_item->pGenres))
                    {
                        for(loop_count = 0U;
                            loop_count < pPlaylist_item->nb_genres ;
                            loop_count++)
                        {
                            (void)GSA_INT_StringFree(&pPlaylist_item->pGenres[loop_count],
                                                        GSA_UTIL_STRING_TYPE_API_RESULT_STR);
                        }
                        GSA_PORT_free((void *)pPlaylist_item->pGenres);
                    }


                    if((pPlaylist_item->nb_artists > 0) &&
                    (NULL != pPlaylist_item->pArtists))
                    {
                        for(loop_count = 0U;
                            loop_count < pPlaylist_item->nb_artists ;
                            loop_count++)
                        {
                            (void)GSA_INT_StringFree(&pPlaylist_item->pArtists[loop_count],
                                                        GSA_UTIL_STRING_TYPE_API_RESULT_STR);
                        }
                        GSA_PORT_free((void *)pPlaylist_item->pArtists);
                    }

                    GSA_INT_DestroyGSALocator(&pPlaylist_item->locator);

                    if( GSA_INVALID_HANDLE != pPlaylist_item->extended_info)
                    {
                        GSA_PARAMMGR_ParameterBagDestroy(pPlaylist_item->extended_info);
                    }

                    break;
                }

                case GSA_RESULT_DLNA_ASSET_TYPE_TEXT_ITEM:
                {
                    pText_item = &result_elem->elem.dlna_info.dlna.itm_text_item;


                    (void)GSA_INT_StringFree(&pText_item->result_name,
                                                GSA_UTIL_STRING_TYPE_API_RESULT_STR);
                    (void)GSA_INT_StringFree(&pText_item->sort_name,
                                                GSA_UTIL_STRING_TYPE_API_RESULT_STR);
                    (void)GSA_INT_StringFree(&pText_item->synopsis,
                                                GSA_UTIL_STRING_TYPE_API_RESULT_STR);
                    (void)GSA_INT_StringFree(&pText_item->parental_rating_string,
                                                GSA_UTIL_STRING_TYPE_API_RESULT_STR);

                    if((pText_item->nb_authors > 0) &&
                    (NULL != pText_item->pAuthor))
                    {
                        for(loop_count = 0U;
                            loop_count < pText_item->nb_authors ;
                            loop_count++)
                        {
                            (void)GSA_INT_StringFree(&pText_item->pAuthor[loop_count],
                                                        GSA_UTIL_STRING_TYPE_API_RESULT_STR);
                        }
                        GSA_PORT_free((void *)pText_item->pAuthor);
                    }

                    GSA_INT_DestroyGSALocator(&pText_item->locator);

                    if( GSA_INVALID_HANDLE != pText_item->extended_info)
                    {
                        GSA_PARAMMGR_ParameterBagDestroy(pText_item->extended_info);
                    }
                    break;
                }

                case GSA_RESULT_DLNA_ASSET_TYPE_CONTAINER:
                case GSA_RESULT_DLNA_ASSET_TYPE_PERSON:
                case GSA_RESULT_DLNA_ASSET_TYPE_MUSIC_ARTIST:
                case GSA_RESULT_DLNA_ASSET_TYPE_PLAYLIST_CONTAINER:
                case GSA_RESULT_DLNA_ASSET_TYPE_STORAGE_FOLDER:
                case GSA_RESULT_DLNA_ASSET_TYPE_STORAGE_SYSTEM:
                case GSA_RESULT_DLNA_ASSET_TYPE_STORAGE_VOLUME:
                {
                    if(result_elem->elem.dlna_info.asset_type == GSA_RESULT_DLNA_ASSET_TYPE_CONTAINER)
                    {
                        pContainer = &result_elem->elem.dlna_info.dlna.container;
                    }
                    else if(result_elem->elem.dlna_info.asset_type == GSA_RESULT_DLNA_ASSET_TYPE_PERSON)
                    {
                        pContainer = &result_elem->elem.dlna_info.dlna.person.container_prop;
                    }
                    else if(result_elem->elem.dlna_info.asset_type == GSA_RESULT_DLNA_ASSET_TYPE_MUSIC_ARTIST)
                    {
                        pContainer = &result_elem->elem.dlna_info.dlna.person_music_artist.container_prop;
                        (void)GSA_INT_StringFree(&result_elem->elem.dlna_info.dlna.person_music_artist.artist_discography_URI,
                                                    GSA_UTIL_STRING_TYPE_API_RESULT_STR);
                    }
                    else if(result_elem->elem.dlna_info.asset_type == GSA_RESULT_DLNA_ASSET_TYPE_PLAYLIST_CONTAINER)
                    {
                        GSA_RESULT_ELEMENT_DLNA_PLAYLIST_CONTAINER* pPlaylist_container;
                        pContainer = &result_elem->elem.dlna_info.dlna.cont_playlist_container.container_prop;
                        pPlaylist_container = &result_elem->elem.dlna_info.dlna.cont_playlist_container;

                        (void)GSA_INT_StringFree(&pPlaylist_container->synopsis,
                                                    GSA_UTIL_STRING_TYPE_API_RESULT_STR);

                        if((pPlaylist_container->nb_artists > 0) &&
                        (NULL != pPlaylist_container->pArtists))
                        {
                            for(loop_count = 0U;
                                loop_count < pPlaylist_container->nb_artists ;
                                loop_count++)
                            {
                                (void)GSA_INT_StringFree(&pPlaylist_container->pArtists[loop_count],
                                                            GSA_UTIL_STRING_TYPE_API_RESULT_STR);
                            }
                            GSA_PORT_free((void *)pPlaylist_container->pArtists);
                        }
                    }
                    else if(result_elem->elem.dlna_info.asset_type == GSA_RESULT_DLNA_ASSET_TYPE_STORAGE_FOLDER)
                    {
                        pContainer = &result_elem->elem.dlna_info.dlna.cont_storage_folder.container_prop;
                    }
                    else if(result_elem->elem.dlna_info.asset_type == GSA_RESULT_DLNA_ASSET_TYPE_STORAGE_SYSTEM)
                    {
                        pContainer = &result_elem->elem.dlna_info.dlna.cont_storage_system.container_prop;
                        (void)GSA_INT_StringFree(&result_elem->elem.dlna_info.dlna.cont_storage_system.stroageMedium,
                                                    GSA_UTIL_STRING_TYPE_API_RESULT_STR);
                    }
                    else if(result_elem->elem.dlna_info.asset_type == GSA_RESULT_DLNA_ASSET_TYPE_STORAGE_VOLUME)
                    {
                        pContainer = &result_elem->elem.dlna_info.dlna.cont_storage_vol.container_prop;
                        (void)GSA_INT_StringFree(&result_elem->elem.dlna_info.dlna.cont_storage_vol.stroageMedium,
                                                    GSA_UTIL_STRING_TYPE_API_RESULT_STR);
                    }
                    else
                    {
                        GSA_DBG_INFO(("result_elem->elem.dlna_info.asset_type: %d ",result_elem->elem.dlna_info.asset_type));
                    }

                    if(pContainer != NULL)
                    {
                        (void)GSA_INT_StringFree(&pContainer->result_name,
                                                    GSA_UTIL_STRING_TYPE_API_RESULT_STR);
                        (void)GSA_INT_StringFree(&pContainer->sort_name,
                                                    GSA_UTIL_STRING_TYPE_API_RESULT_STR);

                        GSA_INT_DestroyGSALocator(&pContainer->locator);

                        if( GSA_INVALID_HANDLE != pContainer->extended_info)
                        {
                            GSA_PARAMMGR_ParameterBagDestroy(pContainer->extended_info);
                        }
                    }
                    break;
                }

                case GSA_RESULT_DLNA_ASSET_TYPE_ALBUM:
                case GSA_RESULT_DLNA_ASSET_TYPE_PHOTO_ALBUM:
                case GSA_RESULT_DLNA_ASSET_TYPE_MUSIC_ALBUM:
                {
                    if(result_elem->elem.dlna_info.asset_type == GSA_RESULT_DLNA_ASSET_TYPE_ALBUM)
                    {
                        pAlbum = &result_elem->elem.dlna_info.dlna.cont_album;
                        pContainer = &result_elem->elem.dlna_info.dlna.cont_album.container_prop;
                    }
                    else if(result_elem->elem.dlna_info.asset_type == GSA_RESULT_DLNA_ASSET_TYPE_PHOTO_ALBUM)
                    {
                        pAlbum = &result_elem->elem.dlna_info.dlna.alb_photo_album.album_prop;
                        pContainer = &result_elem->elem.dlna_info.dlna.alb_photo_album.album_prop.container_prop;
                    }
                    else if(result_elem->elem.dlna_info.asset_type == GSA_RESULT_DLNA_ASSET_TYPE_MUSIC_ALBUM)
                    {
                        pAlbum = &result_elem->elem.dlna_info.dlna.alb_music_album.album_prop;
                        pMusic_album = &result_elem->elem.dlna_info.dlna.alb_music_album;
                        pContainer = &result_elem->elem.dlna_info.dlna.alb_music_album.album_prop.container_prop;

                        if((pMusic_album->nb_artists > 0) &&
                        (NULL != pMusic_album->pArtists))
                        {
                            for(loop_count = 0U;
                                loop_count < pMusic_album->nb_artists ;
                                loop_count++)
                            {
                                (void)GSA_INT_StringFree(&pMusic_album->pArtists[loop_count],
                                                            GSA_UTIL_STRING_TYPE_API_RESULT_STR);
                            }
                            GSA_PORT_free((void *)pMusic_album->pArtists);
                        }
                    }
                    else
                    {
                        GSA_DBG_INFO(("result_elem->elem.dlna_info.asset_type: %d ",result_elem->elem.dlna_info.asset_type));
                    }


                    if(pAlbum != NULL)
                    {
                        (void)GSA_INT_StringFree(&pAlbum->synopsis,
                                                    GSA_UTIL_STRING_TYPE_API_RESULT_STR);
                    }

                    if(pContainer != NULL)
                    {
                        (void)GSA_INT_StringFree(&pContainer->result_name,
                                                    GSA_UTIL_STRING_TYPE_API_RESULT_STR);
                        (void)GSA_INT_StringFree(&pContainer->sort_name,
                                                    GSA_UTIL_STRING_TYPE_API_RESULT_STR);

                        GSA_INT_DestroyGSALocator(&pContainer->locator);

                        if( GSA_INVALID_HANDLE != pContainer->extended_info)
                        {
                            GSA_PARAMMGR_ParameterBagDestroy(pContainer->extended_info);
                        }
                    }
                    break;
                }


                case GSA_RESULT_DLNA_ASSET_TYPE_GENRE:
                case GSA_RESULT_DLNA_ASSET_TYPE_MUSIC_GENRE:
                case GSA_RESULT_DLNA_ASSET_TYPE_MOVIE_GENRE:
                {
                    if(result_elem->elem.dlna_info.asset_type == GSA_RESULT_DLNA_ASSET_TYPE_GENRE)
                    {
                        pGenre     = &result_elem->elem.dlna_info.dlna.cont_genre;
                        pContainer = &result_elem->elem.dlna_info.dlna.cont_genre.container_prop;
                    }
                    else if(result_elem->elem.dlna_info.asset_type == GSA_RESULT_DLNA_ASSET_TYPE_MUSIC_GENRE)
                    {
                        pGenre     = &result_elem->elem.dlna_info.dlna.cont_music_genre.genre_prop;
                        pContainer = &result_elem->elem.dlna_info.dlna.cont_music_genre.genre_prop.container_prop;
                    }
                    else if(result_elem->elem.dlna_info.asset_type == GSA_RESULT_DLNA_ASSET_TYPE_MOVIE_GENRE)
                    {
                        pGenre     = &result_elem->elem.dlna_info.dlna.cont_movie_genre.genre_prop;
                        pContainer = &result_elem->elem.dlna_info.dlna.cont_movie_genre.genre_prop.container_prop;
                    }
                    else
                    {
                        GSA_DBG_INFO(("result_elem->elem.dlna_info.asset_type: %d ",result_elem->elem.dlna_info.asset_type));
                    }

                    if(pGenre != NULL)
                    {
                        (void)GSA_INT_StringFree(&pGenre->description,
                                                    GSA_UTIL_STRING_TYPE_API_RESULT_STR);
                    }
                    if(pContainer != NULL)
                    {
                        (void)GSA_INT_StringFree(&pContainer->result_name,
                                                    GSA_UTIL_STRING_TYPE_API_RESULT_STR);
                        (void)GSA_INT_StringFree(&pContainer->sort_name,
                                                    GSA_UTIL_STRING_TYPE_API_RESULT_STR);

                        GSA_INT_DestroyGSALocator(&pContainer->locator);

                        if( GSA_INVALID_HANDLE != pContainer->extended_info)
                        {
                            GSA_PARAMMGR_ParameterBagDestroy(pContainer->extended_info);
                        }
                    }
                    break;
                }

                case GSA_RESULT_DLNA_ASSET_TYPE_AUDIO_ALBUM:
                {
                    GSA_DBG_INFO(("Deleting GSA_RESULT_DLNA_ASSET_TYPE_AUDIO_ALBUM"));

                    (void)GSA_INT_StringFree(&(result_elem->elem.dlna_info.dlna.audio_album_asset.album_name),
                                                        GSA_UTIL_STRING_TYPE_API_RESULT_STR);

                    if((GSA_LOCATOR_TYPE_SERIALIZED_SYSTEM_LOCATOR == result_elem->elem.dlna_info.dlna.audio_album_asset.album_art.type) ||
                        (GSA_LOCATOR_TYPE_DVB_REF == result_elem->elem.dlna_info.dlna.audio_album_asset.album_art.type) ||
                        (GSA_LOCATOR_TYPE_SERVICE_REF == result_elem->elem.dlna_info.dlna.audio_album_asset.album_art.type))
                    {
                        GSA_PORT_free(result_elem->elem.dlna_info.dlna.audio_album_asset.album_art.locator.aggr_id.pData);
                    }
                    else if(GSA_LOCATOR_TYPE_SYSTEM_LOCATOR == result_elem->elem.dlna_info.dlna.audio_album_asset.album_art.type)
                    {
                        if((SYSTEMLOCATOR_ILLEGAL_HANDLE != result_elem->elem.dlna_info.dlna.audio_album_asset.album_art.locator.locator_handle) &&
                            (SYSTEMLOCATOR_NULL_HANDLE != result_elem->elem.dlna_info.dlna.audio_album_asset.album_art.locator.locator_handle))
                        {
                            sys_status = SYSTEMLOCATOR_Delete(result_elem->elem.dlna_info.dlna.audio_album_asset.album_art.locator.locator_handle);
                            if(SYSTEMLOCATOR_STATUS_OK != sys_status)
                            {
                                GSA_DBG_ERROR(("SYSTEMLOCATOR_Delete failed for GSA_RESULT_DLNA_ASSET_TYPE_AUDIO_ALBUM"));
                            }
                        }
                        else
                        {
                            GSA_DBG_ERROR(("SYSTEMLOCATOR handle for GSA_RESULT_DLNA_ASSET_TYPE_AUDIO_ALBUM is ILLEGAL or NULL handle"));
                        }
                    }
                    else
                    {
                        GSA_DBG_INFO(("result_elem->elem.dlna_info.dlna.audio_album_asset.album_art.type: %d ",result_elem->elem.dlna_info.dlna.audio_album_asset.album_art.type));
                    }

                    GSA_DBG_INFO(("GSA_RESULT_DLNA_ASSET_TYPE_AUDIO_ALBUM nb_artists:%d",result_elem->elem.dlna_info.dlna.audio_album_asset.nb_artists));

                    if((result_elem->elem.dlna_info.dlna.audio_album_asset.nb_artists > 0) &&
                       (NULL != result_elem->elem.dlna_info.dlna.audio_album_asset.pArtists))
                    {
                        for(loop_count = 0U;loop_count< (result_elem->elem.dlna_info.dlna.audio_album_asset.nb_artists);loop_count++)
                        {
                            (void)GSA_INT_StringFree(&(result_elem->elem.dlna_info.dlna.audio_album_asset.pArtists[loop_count]),
                                                                GSA_UTIL_STRING_TYPE_API_RESULT_STR);
                        }
                        GSA_PORT_free((void *)result_elem->elem.dlna_info.dlna.audio_album_asset.pArtists);
                    }
                    break;
                }
                case GSA_RESULT_DLNA_ASSET_TYPE_AUDIO_ARTIST:
                {
                    GSA_DBG_INFO(("Deleting GSA_RESULT_DLNA_ASSET_TYPE_AUDIO_ARTIST"));

                    (void)GSA_INT_StringFree(&(result_elem->elem.dlna_info.dlna.audio_artist_asset.artist_name),
                                                        GSA_UTIL_STRING_TYPE_API_RESULT_STR);
                    break;
                }
                case GSA_RESULT_DLNA_ASSET_TYPE_AUDIO_GENRE:
                {
                    GSA_DBG_INFO(("Deleting GSA_RESULT_DLNA_ASSET_TYPE_AUDIO_GENRE"));

                    (void)GSA_INT_StringFree(&(result_elem->elem.dlna_info.dlna.audio_genre_asset.genre),
                                                        GSA_UTIL_STRING_TYPE_API_RESULT_STR);
                    break;
                }
                default:
                {
                    GSA_DBG_ERROR(("Unknown DLNA result type result_elem->elem.dlna_info.asset_type:%d",result_elem->elem.dlna_info.asset_type));
                    break;
                }

            }
            /* lint +fallthrough */
            break;
        }
        case GSA_RESULT_ELEM_TYPE_VOD_LIBRARY_ASSET:
        {
            GSA_DBG_INFO(("Deleting GSA_RESULT_ELEM_TYPE_VOD_LIBRARY_ASSET"));

            (void)GSA_INT_StringFree(&(result_elem->elem.vod_library_info.result_name),
                                                GSA_UTIL_STRING_TYPE_API_RESULT_STR);

            (void)GSA_INT_StringFree(&(result_elem->elem.vod_library_info.sort_name),
                                                GSA_UTIL_STRING_TYPE_API_RESULT_STR);

            (void)GSA_INT_StringFree(&(result_elem->elem.vod_library_info.uri_name),
                                                GSA_UTIL_STRING_TYPE_API_RESULT_STR);

            if(SYSTEMSTRING_NULL_HANDLE != result_elem->elem.vod_library_info.thumbnail_url)
            {
                sys_status = SYSTEMSTRING_Destroy((SYSTEMSTRING_Handle)result_elem->elem.vod_library_info.thumbnail_url);
                if(SYSTEMSTRING_STATUS_OK != sys_status)
                {
                    GSA_DBG_ERROR(("SYSTEMSTRING_Destroyfailed for vod_library_info thumbnail_url"));
                }
            }

            if((GSA_LOCATOR_TYPE_SERIALIZED_SYSTEM_LOCATOR == result_elem->elem.vod_library_info.locator.type)||
                (GSA_LOCATOR_TYPE_DVB_REF == result_elem->elem.vod_library_info.locator.type) ||
                (GSA_LOCATOR_TYPE_SERVICE_REF == result_elem->elem.vod_library_info.locator.type))
            {
                GSA_PORT_free(result_elem->elem.vod_library_info.locator.locator.aggr_id.pData);
            }
            else if(GSA_LOCATOR_TYPE_DLNA_OBJECT == result_elem->elem.vod_library_info.locator.type)
            {
                pDlna_locator = (GSA_DLNA_OBJECT_LOCATOR*)result_elem->elem.vod_library_info.locator.locator.aggr_id.pData;
                if(pDlna_locator != NULL)
                {
                    (void)GSA_INT_StringFree(&pDlna_locator->object_id,
                                                        GSA_UTIL_STRING_TYPE_API_RESULT_STR);
                    (void)GSA_INT_StringFree(&pDlna_locator->server_udn,
                                                        GSA_UTIL_STRING_TYPE_API_RESULT_STR);
                    GSA_PORT_free(pDlna_locator);
                }
            }
            else if(GSA_LOCATOR_TYPE_SYSTEM_LOCATOR == result_elem->elem.vod_library_info.locator.type)
            {
                if((SYSTEMLOCATOR_ILLEGAL_HANDLE != result_elem->elem.vod_library_info.locator.locator.locator_handle) &&
                    (SYSTEMLOCATOR_NULL_HANDLE != result_elem->elem.vod_library_info.locator.locator.locator_handle))
                {
                    sys_status = SYSTEMLOCATOR_Delete(result_elem->elem.vod_library_info.locator.locator.locator_handle);
                    if(SYSTEMLOCATOR_STATUS_OK != sys_status)
                    {
                        GSA_DBG_ERROR(("SYSTEMLOCATOR_Delete failed"));
                    }
                }
                else
                {
                    GSA_DBG_ERROR(("SYSTEMLOCATOR handle for GSA_RESULT_ELEM_TYPE_VOD_LIBRARY_ASSET is ILLEGAL or NULL handle"));
                }
            }
            else
            {
                GSA_DBG_INFO(("result_elem->elem.vod_library_info.locator.type: %d ",result_elem->elem.vod_library_info.locator.type));
            }

            if( GSA_INVALID_HANDLE != result_elem->elem.vod_library_info.extended_info)
            {
                (void)GSA_PARAMMGR_ParameterBagDestroy(result_elem->elem.vod_library_info.extended_info);
            }

            break;

        }

        case GSA_RESULT_ELEM_TYPE_GROUP_CONTENT:
        {
            GSA_DBG_INFO(("Deleting GSA_RESULT_ELEM_TYPE_GROUP_CONTENT"));

            (void)GSA_INT_StringFree(&(result_elem->elem.group_info.result_name),
                                                GSA_UTIL_STRING_TYPE_API_RESULT_STR);

            (void)GSA_INT_StringFree(&(result_elem->elem.group_info.sort_name),
                                                GSA_UTIL_STRING_TYPE_API_RESULT_STR);

            if(result_elem->elem.group_info.thumbnail_url != SYSTEMSTRING_NULL_HANDLE)
            {
                sys_status = SYSTEMSTRING_Destroy((SYSTEMSTRING_Handle)result_elem->elem.group_info.thumbnail_url);
                if(SYSTEMSTRING_STATUS_OK != sys_status)
                {
                    GSA_DBG_ERROR(("SYSTEMSTRING_Destroyfailed for group_info thumbnail_url"));
                }
            }

            if(result_elem->elem.group_info.cmdc_content_locator != SYSTEMSTRING_NULL_HANDLE)
            {
                sys_status = SYSTEMSTRING_Destroy((SYSTEMSTRING_Handle)result_elem->elem.group_info.cmdc_content_locator);
                if(SYSTEMSTRING_STATUS_OK != sys_status)
                {
                    GSA_DBG_ERROR(("SYSTEMSTRING_Destroyfailed for group_info cmdc_content_locator"));
                }
            }

            if((GSA_LOCATOR_TYPE_SERIALIZED_SYSTEM_LOCATOR == result_elem->elem.group_info.locator.type)||
                (GSA_LOCATOR_TYPE_DVB_REF == result_elem->elem.group_info.locator.type) ||
                (GSA_LOCATOR_TYPE_SERVICE_REF == result_elem->elem.group_info.locator.type))
            {
                GSA_PORT_free(result_elem->elem.group_info.locator.locator.aggr_id.pData);
            }
            else if(GSA_LOCATOR_TYPE_DLNA_OBJECT == result_elem->elem.group_info.locator.type)
            {
                pDlna_locator = (GSA_DLNA_OBJECT_LOCATOR*)result_elem->elem.group_info.locator.locator.aggr_id.pData;
                if(pDlna_locator != NULL)
                {
                    (void)GSA_INT_StringFree(&pDlna_locator->object_id,
                                                        GSA_UTIL_STRING_TYPE_API_RESULT_STR);
                    (void)GSA_INT_StringFree(&pDlna_locator->server_udn,
                                                        GSA_UTIL_STRING_TYPE_API_RESULT_STR);
                    GSA_PORT_free(pDlna_locator);
                }
            }
            else if(GSA_LOCATOR_TYPE_SYSTEM_LOCATOR == result_elem->elem.group_info.locator.type)
            {
                if((SYSTEMLOCATOR_ILLEGAL_HANDLE != result_elem->elem.group_info.locator.locator.locator_handle) &&
                    (SYSTEMLOCATOR_NULL_HANDLE != result_elem->elem.group_info.locator.locator.locator_handle))
                {
                    sys_status = SYSTEMLOCATOR_Delete(result_elem->elem.group_info.locator.locator.locator_handle);
                    if(SYSTEMLOCATOR_STATUS_OK != sys_status)
                    {
                        GSA_DBG_ERROR(("SYSTEMLOCATOR_Delete failed"));
                    }
                }
                else
                {
                    GSA_DBG_ERROR(("SYSTEMLOCATOR handle for GSA_RESULT_ELEM_TYPE_GROUP_CONTENT is ILLEGAL or NULL handle"));
                }
            }
            else
            {
                GSA_DBG_INFO(("result_elem->elem.group_info.locator.type: %d ",result_elem->elem.group_info.locator.type));
            }

            if((GSA_LOCATOR_TYPE_SERIALIZED_SYSTEM_LOCATOR == result_elem->elem.group_info.parent_locator.type)||
                (GSA_LOCATOR_TYPE_DVB_REF == result_elem->elem.group_info.parent_locator.type) ||
                (GSA_LOCATOR_TYPE_SERVICE_REF == result_elem->elem.group_info.parent_locator.type))
            {
                GSA_PORT_free(result_elem->elem.group_info.parent_locator.locator.aggr_id.pData);
            }
            else if(GSA_LOCATOR_TYPE_SYSTEM_LOCATOR == result_elem->elem.group_info.parent_locator.type)
            {
                if((SYSTEMLOCATOR_ILLEGAL_HANDLE != result_elem->elem.group_info.parent_locator.locator.locator_handle) &&
                    (SYSTEMLOCATOR_NULL_HANDLE != result_elem->elem.group_info.parent_locator.locator.locator_handle))
                {
                    sys_status = SYSTEMLOCATOR_Delete(result_elem->elem.group_info.parent_locator.locator.locator_handle);
                    if(SYSTEMLOCATOR_STATUS_OK != sys_status)
                    {
                        GSA_DBG_ERROR(("SYSTEMLOCATOR_Delete failed"));
                    }
                }
                else
                {
                    GSA_DBG_ERROR(("SYSTEMLOCATOR handle for GSA_RESULT_ELEM_TYPE_GROUP_CONTENT is ILLEGAL or NULL handle"));
                }
            }
            else if(GSA_LOCATOR_TYPE_DLNA_OBJECT == result_elem->elem.group_info.parent_locator.type)
            {
                pDlna_locator = (GSA_DLNA_OBJECT_LOCATOR*)result_elem->elem.group_info.parent_locator.locator.aggr_id.pData;
                if(pDlna_locator != NULL)
                {
                    (void)GSA_INT_StringFree(&pDlna_locator->object_id,
                                                        GSA_UTIL_STRING_TYPE_API_RESULT_STR);
                    (void)GSA_INT_StringFree(&pDlna_locator->server_udn,
                                                        GSA_UTIL_STRING_TYPE_API_RESULT_STR);
                    GSA_PORT_free(pDlna_locator);
                }
            }
            else
            {
                GSA_DBG_INFO(("result_elem->elem.group_info.parent_locator.type: %d ",result_elem->elem.group_info.parent_locator.type));
            }

            if( GSA_INVALID_HANDLE !=
                result_elem->elem.group_info.extended_info)
            {
                (void)GSA_PARAMMGR_ParameterBagDestroy(result_elem->elem.group_info.extended_info);
            }
            break;
        }

        case GSA_RESULT_ELEM_TYPE_PURCHASE_HISTORY:
        {
            (void)GSA_INT_StringFree(&(result_elem->elem.purchase_record.content_name),
                             GSA_UTIL_STRING_TYPE_API_RESULT_STR);

            (void)GSA_INT_StringFree(&(result_elem->elem.purchase_record.price),
                             GSA_UTIL_STRING_TYPE_API_RESULT_STR);

            if (GSA_INVALID_HANDLE != result_elem->elem.purchase_record.extended_info)
            {
                (void)GSA_PARAMMGR_ParameterBagDestroy(result_elem->elem.purchase_record.extended_info);
            }
            break;
        }

        default:
        {
            GSA_DBG_ERROR(("Unknown type detecteed...!!"));
            break;
        }
    }

    GSA_PORT_free((void*)result_elem);
    GSA_DBG_EXIT((0));
    return;
}

/****************************************************************************
*
*  Function Name : GSA_INT_DestroyResultElement
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*  \param[in]
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/

void GSA_INT_DestroyResultElement( void *result_elem ,
                                   GSA_RESULT_TYPE result_type )
{
    /* Use the result_type to destroy param bags if created by plugin */
    /* Use the result_type if there will be any memory allocation with in
       result element */


    GSA_DBG_ENTER(("GSA_INT_DestroyResultElement"));

    if ( NULL != result_elem )
    {
        switch(result_type)
        {
            case GSA_RESULT_TYPE_SEARCH_RESULT_ELEM:
            {
                GSA_INT_DestroySearchResultElem(result_elem);
                break;
            }
            case GSA_RESULT_TYPE_AUTOCOMPLETE_RESULT_ELEM:
            {
                GSA_INT_DestroyAutoCompleteResultElem(result_elem);
                break;
            }
            case GSA_RESULT_TYPE_QUERY_PARAM_RESULT_ELEM:
            {
                GSA_INT_DestroyQueryParamResultElem(result_elem);
                break;
            }
            default:
            {
                GSA_DBG_ERROR(("Unhandled Result type has been passed to free. Type = %d", result_type));
                GSA_DBG_INFO(("Freeing the passed memory element anyways. Addr = 0x%X", result_elem));
                GSA_PORT_free(result_elem);
                break;
            }
        }
    }
    else
    {
        GSA_DBG_ERROR(("result_elem is NULL"));
    }
    GSA_DBG_EXIT((0));
    return;
}

void GSA_INT_Set_Alarm(const GSA_SYS_ALRAM_TIMEOUT_CONFIG * l_alarm_data,GSA_ALARM_HANDLE *alarm_handle )
{
    SYSTEM_STATUS ret_val;
    static SYSTEMALARM_ALARM_INFO req_alarm_info;
    GSA_ALARM_HANDLE l_alarm_handle;

    GSA_DBG_ENTER(("GSA_SET_ALARM"));

    req_alarm_info.is_absolute = false;
    req_alarm_info.alarm_data.rel_info.is_repeating    = false;
    req_alarm_info.alarm_data.rel_info.timeout         = l_alarm_data->timeout;
    req_alarm_info.alarm_data.rel_info.user_data       = l_alarm_data->pUsr_cnxt;
    req_alarm_info.alarm_data.rel_info.callback        = l_alarm_data->alarm_callback;

    ret_val = SYSTEMALARM_Set(&req_alarm_info, &l_alarm_handle);
    if(SYSTEMALARM_STATUS_OK != ret_val)
    {
        GSA_DBG_ERROR(("SYSTEMALARM_Set failed"));
    }

    /*Giving  Back Handle*/
    *alarm_handle = l_alarm_handle;

    GSA_DBG_EXIT((0));

}

void GSA_INT_Cancel_Alarm(GSA_ALARM_HANDLE alarm_handle)
{
    SYSTEM_STATUS ret_val;

    GSA_DBG_ENTER(("GSA_INT_Cancel_Alarm"));

    ret_val = SYSTEMALARM_Cancel(alarm_handle);
    if(SYSTEMALARM_STATUS_OK != ret_val)
    {
        GSA_DBG_ERROR(("SYSTEMALARM_Cancel failed"));
    }

    GSA_DBG_EXIT((0));
}


GSA_BASIC_STATUS  GSA_INT_SorT_Merge_Arr_GSASystem_String(
                                           uint32_t num_gsa_result_elem,
                                           uint32_t num_of_gsa_string,
                                           const GSA_SYSTEM_STRING *arr_of_gsa_string,
                                           GSA_SEARCH_LANGUAGE search_language,
                                           GSA_SYSTEM_STRING *output_string)

{
    GSA_BASIC_STATUS        status  = GSA_STATUS_NOT_OK ,ret = GSA_STATUS_OK;
    int32_t                  l_Gsa_Loop_Var = 0;
    SYSTEMSTRING_Character  *OCharacter = NULL;
    SYSTEMSTRING_Character  *OdupCharacter = NULL;
    uint32_t                OnumofChar = 0U;
    uint32_t                 InumofChar = 0U;
    uint32_t                after_rem_dup = 0U;
    SYSTEMLANG_ISO639       language;
    SYSTEMSTRING_Encoding   encoding;
    SYSTEM_STATUS           sys_status;
    uint32_t                totalNumChars = 0U;

    GSA_DBG_ENTER(("GSA_INT_SorT_Merge_Arr_GSASystem_String"));

    /*Create the language handle*/
    do
    {
        if( (!num_gsa_result_elem) ||
            (!num_of_gsa_string)   ||
            (!arr_of_gsa_string)   ||
            (!output_string)  )
        {
            GSA_DBG_ERROR(("GSA_INT_SorT_Merge_Arr_GSASystem_String failed"));
            ret = GSA_STATUS_INVALID_PARAM;
            break;

        }
        else
        {

            if(1 == num_of_gsa_string)
            {
                GSA_DBG_WARN(("No need to sort as there is only one next char handle"));
                *output_string = arr_of_gsa_string[0];
                break;
            }
#if 0
            OCharacter = (SYSTEMSTRING_Character*)
                                GSA_PORT_malloc(sizeof(SYSTEMSTRING_Character));
            if(!OCharacter)
            {
                GSA_DBG_ERROR(("GSA_PORT_malloc failed"));
                ret = GSA_STATUS_OUT_OF_MEMORY;
                break;
            }
#endif

            sys_status = SYSTEMSTRING_GetLanguage(
                                                    arr_of_gsa_string[0],
                                                                    &language);
            if(SYSTEMSTRING_STATUS_OK != sys_status)
            {
                GSA_DBG_ERROR(("SYSTEMSTRING_GetLanguage failed"));
                ret = GSA_STATUS_FAILED;
                break;
            }
            /*Get the encoding.. As all strings has to be in same encoding..
                we have to get the
                encoding of Only one string.*/

            if ( num_of_gsa_string )
            {
                if(SYSTEMSTRING_GetEncoding(arr_of_gsa_string[0],&encoding)!=
                                                        SYSTEMSTRING_STATUS_OK)
                {
                    GSA_DBG_ERROR(("SYSTEMSTRING_GetEncoding failed"));
                    ret = GSA_STATUS_FAILED;
                    break;
                }
            }

            for( l_Gsa_Loop_Var = 0;
                            l_Gsa_Loop_Var < ((int32_t)num_of_gsa_string - 1);
                                                            l_Gsa_Loop_Var++ )
            {
                /* Sort It  */
                if( !l_Gsa_Loop_Var )
                {
                    status= GSA_INT_sort_2_system_strings(
                                            arr_of_gsa_string[l_Gsa_Loop_Var],
                                            arr_of_gsa_string[l_Gsa_Loop_Var + 1],
                                            &OCharacter,
                                            &OnumofChar,
                                            language,
                                            encoding);
                    if(GSA_STATUS_OK != status)
                    {
                        GSA_DBG_ERROR(("GSA_INT_sort_2_system_strings failed"));
                        ret = GSA_STATUS_FAILED;
                        break;
                    }
                }
                else
                {
                    InumofChar += OnumofChar;
                    status = GSA_INT_sort_system_strings_With_CharacterArray(
                                        &OCharacter,
                                        arr_of_gsa_string[l_Gsa_Loop_Var + 1 ],
                                        InumofChar,
                                        &OnumofChar,
                                        language,
                                        encoding );
                    if(GSA_STATUS_OK != status)
                    {
                        GSA_DBG_ERROR(("GSA_INT_sort_2_system_strings failed"));
                        ret = GSA_STATUS_FAILED;
                        break;
                    }
                }

            }
            if(GSA_STATUS_OK != ret)
            {
                break;
            }
            if ( OnumofChar < num_gsa_result_elem )
            {
                totalNumChars = OnumofChar;
            }
            else
            {
                totalNumChars = num_gsa_result_elem;
            }
            /* Remove duplicates */
            OdupCharacter = (SYSTEMSTRING_Character*)GSA_PORT_malloc
                            ((uint32_t)(sizeof(SYSTEMSTRING_Character) * totalNumChars));
            if(NULL == OdupCharacter)
            {
                GSA_DBG_ERROR(("GSA_PORT_malloc failed"));
                ret = GSA_STATUS_OUT_OF_MEMORY;
                break;
            }

            GSA_DBG_INFO(("before calling GSA_INT_remove_duplicates"));
            GSA_DBG_INFO(("char size of input  = %d",OCharacter[0].size));
            GSA_DBG_INFO(("num_gsa_result_elem = %d",num_gsa_result_elem));
            GSA_DBG_INFO(("OnumofChar = %d",OnumofChar));
            GSA_DBG_INFO(("totalNumChars = %d",totalNumChars));

            status= GSA_INT_remove_duplicates(OCharacter, OdupCharacter ,(uint32_t)totalNumChars,&after_rem_dup);
            if(GSA_STATUS_OK != status)
            {
                GSA_DBG_ERROR(("GSA_INT_remove_duplicates failed"));
                ret = GSA_STATUS_FAILED;
                break;
            }
            GSA_DBG_INFO(("After calling GSA_INT_remove_duplicates"));
            GSA_DBG_INFO(("char size after calling = %d",OdupCharacter[0].size));
            GSA_DBG_INFO(("after_rem_dup = %d",after_rem_dup));

            status = GSA_INT_create_string(
                                            OdupCharacter,
                                            output_string,
                                            after_rem_dup,
                                            encoding,language);
            if(GSA_STATUS_OK != status)
            {
                GSA_DBG_ERROR(("GSA_INT_create_string failed"));
                ret = GSA_STATUS_FAILED;
                break;
            }

            /* Create system string  and send it client */
        }
    }while(0);

    if(OdupCharacter)
    {
        GSA_PORT_free( OdupCharacter);
    }

    if(OCharacter)
    {
        GSA_PORT_free(OCharacter);
    }

    GSA_DBG_EXIT(ret);
    return ret;
}
/********************************************************************************/
static GSA_BASIC_STATUS GSA_INT_create_string(
                                            const SYSTEMSTRING_Character * CharArr,
                                            GSA_SYSTEM_STRING *output_string,
                                                            uint32_t num_elem,
                                              SYSTEMSTRING_Encoding encoding,
                                                       SYSTEMLANG_ISO639 lang  )
{
    GSA_BASIC_STATUS   ret       = GSA_STATUS_OK;
    uint32_t          loop_var  = 0U;
    uint8_t           *buffer   = NULL;
    uint8_t            Charsize  = 0U;

    GSA_DBG_ENTER(("GSA_INT_create_string"));


    GSA_DBG_INFO(("num_elem = %d",num_elem));

    if(!CharArr || !num_elem)
    {
        GSA_DBG_ERROR(("Invalid parameter"));
        ret = GSA_STATUS_INVALID_PARAM;
    }
    else if((buffer = (uint8_t*)GSA_PORT_malloc(num_elem * CharArr[0].size)) == NULL)
    {
        GSA_DBG_ERROR(("GSA_PORT_malloc failed"));
        ret = GSA_STATUS_OUT_OF_MEMORY;
    }
    else
    {
        GSA_DBG_INFO(("char size= %d",CharArr[0].size));
        GSA_DBG_INFO(("size of mem going to allcoate = %d",((num_elem * CharArr[0].size))));
        Charsize = CharArr[0].size;
        memset(buffer,0,((num_elem * CharArr[0].size)));

        for(loop_var = 0u; loop_var < num_elem; loop_var++)
        {
                memcpy(
                    &buffer[loop_var * Charsize],
                    CharArr[loop_var].bytes,
                    (uint32_t)Charsize);
        }
        if(SYSTEMSTRING_Create(
                                buffer,
                                (uint8_t)(num_elem * CharArr[0].size),
                                encoding,
                                lang,
                                true,
                                output_string
                                ) != SYSTEMSTRING_STATUS_OK)
        {
            GSA_DBG_ERROR(("SYSTEMSTRING_Create failed.."));
            ret = GSA_STATUS_FAILED;
        }
        else
        {
           GSA_DBG_INFO(("The next char handle created = 0x%x",*output_string));
           ret = GSA_STATUS_OK;
        }
    }

    if(buffer != NULL)
    {
        GSA_PORT_free(buffer);
    }

    GSA_DBG_EXIT(ret);
    return ret;

}


/*******************************************************************************/
static GSA_BASIC_STATUS GSA_INT_sort_system_strings_With_CharacterArray(
                                SYSTEMSTRING_Character **IOCharacterArr,
                                SYSTEMSTRING_Handle string_handle ,
                                uint32_t InumofChar  ,
                                uint32_t *out_num_Char_elem,
                                SYSTEMLANG_ISO639 lang,
                                SYSTEMSTRING_Encoding encoding)
{
    GSA_BASIC_STATUS            status          = GSA_STATUS_NOT_OK,
                                ret             = GSA_STATUS_OK;
    SYSTEMSTRING_Character      *l_Chararr      = NULL;
    uint32_t                     l_charLength    = 0U;
    uint32_t                     l_total_len     = 0U;
    SYSTEM_STATUS               sys_status;

    GSA_DBG_ENTER(("GSA_INT_sort_system_strings_With_CharacterArray"));
    do
    {
        if(!InumofChar && !(*IOCharacterArr) )
        {
            GSA_DBG_ERROR(("invalid params........."));
            break;

        }
        else
        {
            l_Chararr = GSA_PORT_malloc(sizeof(SYSTEMSTRING_Character)  * InumofChar);
            if(!l_Chararr)
            {
                GSA_DBG_ERROR(("GSA_PORT_malloc failed"));
                ret = GSA_STATUS_OUT_OF_MEMORY;
                break;
            }
            memcpy((void *)l_Chararr,(const void *) *IOCharacterArr, (sizeof(SYSTEMSTRING_Character) * InumofChar));
            sys_status = SYSTEMSTRING_GetCharacterLength( string_handle, &l_charLength);
            if(SYSTEMSTRING_STATUS_OK != sys_status)
            {
                GSA_DBG_ERROR(("SYSTEMSTRING_GetCharacterLength failed"));
                ret = GSA_STATUS_NOT_OK;
                break;
            }
            /* Need to use realloc */ /* Improve it */

            GSA_PORT_free(*IOCharacterArr);
            if(l_charLength)
            {
                *IOCharacterArr = GSA_PORT_malloc(
                   sizeof(SYSTEMSTRING_Character)  * (InumofChar + l_charLength));
                if(!(*IOCharacterArr))
                {
                    GSA_DBG_ERROR(("GSA_PORT_malloc failed"));
                    ret = GSA_STATUS_OUT_OF_MEMORY;
                    break;
                }
                memcpy(
                    *IOCharacterArr,
                    l_Chararr,
                    (uint32_t)(sizeof(SYSTEMSTRING_Character) * InumofChar));

                    status = GSA_INT_get_system_string_Character_from_Handle(
                                                string_handle,
                                                (*(IOCharacterArr + 0) + InumofChar) ,
                                                l_charLength );
                if(GSA_STATUS_OK != status)
                {
                    GSA_DBG_ERROR(("GSA_INT_get_system_string_Character_from_Handle failed"));
                    ret = GSA_STATUS_NOT_OK;
                    break;
                }
                l_total_len =  InumofChar + l_charLength;


                status = GSA_INT_system_string_Char_sort(
                                            *IOCharacterArr,
                                            (int32_t)l_total_len,encoding,lang);
                if(GSA_STATUS_OK != status)
                {
                    GSA_DBG_ERROR(("GSA_INT_system_string_Char_sort failed"));
                    ret = GSA_STATUS_NOT_OK;
                    break;
                }
                *out_num_Char_elem = l_total_len;

            }
            else
            {
                GSA_DBG_ERROR(("l_charLength is zero.."));
            }

            ret = GSA_STATUS_OK;
        }
    }while(0);
    if(l_Chararr)
    {
            GSA_PORT_free((void *)l_Chararr);
    }
    GSA_DBG_EXIT(ret);
    return ret;


}

/*********************************************************************************/
static GSA_BASIC_STATUS   GSA_INT_sort_2_system_strings(
                                        SYSTEMSTRING_Handle string_handle_one,
                                        SYSTEMSTRING_Handle string_handle_two ,
                                        SYSTEMSTRING_Character **OutCharArr,
                                        uint32_t *out_num_Char_elem ,
                                        SYSTEMLANG_ISO639 lang,
                                        SYSTEMSTRING_Encoding encoding)

{
    uint32_t                    l_charLengthOne = 0U, l_charLenghthTwo = 0U;
    uint32_t                     l_total_len = 0U;
    GSA_BASIC_STATUS            status = GSA_STATUS_OK;

    GSA_DBG_ENTER(("GSA_INT_sort_2_system_strings"));
    if( (string_handle_one == SYSTEMSTRING_NULL_HANDLE)
                            && (string_handle_two == SYSTEMSTRING_NULL_HANDLE) )
    {
        status = GSA_STATUS_INVALID_PARAM;

    }
    else
    {
        if( (string_handle_one == SYSTEMSTRING_NULL_HANDLE ) ||( string_handle_two == SYSTEMSTRING_NULL_HANDLE ))
        {
            /* Either only one hadle is set so copy all the handle information in Character Arr */
        }
        else
        {


            (void)SYSTEMSTRING_GetCharacterLength( string_handle_one, &l_charLengthOne);
            (void)SYSTEMSTRING_GetCharacterLength( string_handle_two, &l_charLenghthTwo);

            if((!l_charLengthOne) && (!l_charLenghthTwo))
            {
                status= GSA_STATUS_NOT_OK;
            }
            else
            {
                *OutCharArr = GSA_PORT_malloc(sizeof(SYSTEMSTRING_Character) * ((l_charLengthOne) + (l_charLenghthTwo)));
                if( !(*OutCharArr) )
                {
                    status= GSA_STATUS_NOT_OK;
                }
                else if(GSA_INT_get_system_string_Character_from_Handle(
                                                               string_handle_one,
                                                               *(OutCharArr + 0),
                                                                l_charLengthOne )
                    !=  GSA_STATUS_OK)
                {
                    status= GSA_STATUS_NOT_OK;
                }
                else if(GSA_INT_get_system_string_Character_from_Handle(
                                        string_handle_two,
                                        (*(OutCharArr + 0) + l_charLengthOne),
                                        l_charLenghthTwo ) !=  GSA_STATUS_OK )
                {
                    status= GSA_STATUS_NOT_OK;
                }
                else
                {
                    /* Check if already sorted */


                    l_total_len = (l_charLengthOne + l_charLenghthTwo);
                    (void)GSA_INT_system_string_Char_sort(  *OutCharArr,(int32_t) l_total_len,encoding,lang);
                    *out_num_Char_elem = l_total_len;

#if 0
                    for(l_loop_var_one = 0U; l_loop_var_one < l_total_len ; l_loop_var_one++ )
                    {
                        for(l_loop_var_two = l_loop_var_one; l_loop_var_two < l_total_len; l_loop_var_two++)
                        {
                            (void)SYSTEMSTRING_CharacterCompare( *(*(out + 0) + loop_var_one), *(*(out + 0) + loop_var_two), encoding,language,&result);
                            if( result > 0  )
                            {
                                l_tempChar = *(*(out + 0) + loop_var_one);
                                *(*(out + 0) + loop_var_one)  = *(*(out + 0) + loop_var_two);
                                *(*(out + 0) + loop_var_two) =  l_tempChar;



                            }
                        }



                    }
#endif
                }

            }



        }

    }

   GSA_DBG_EXIT(status);
   return  status;

}



static GSA_BASIC_STATUS GSA_INT_system_string_Char_sort(
                                            SYSTEMSTRING_Character *CharArr,
                                            int32_t total_elem,
                                            SYSTEMSTRING_Encoding encoding,
                                            SYSTEMLANG_ISO639 lang)
{

    GSA_BASIC_STATUS   status          = GSA_STATUS_OK;
    SYSTEM_STATUS      sys_status;
    uint32_t loop_var_one             = 0U;
    uint32_t loop_var_two             = 0U;
    SYSTEMSTRING_Character    l_tempChar ;
    int32_t   result   = -1;

    GSA_DBG_ENTER(("GSA_INT_system_string_Char_sort"));

    for(loop_var_one = 0U; loop_var_one < (uint32_t)total_elem ; loop_var_one++ )
    {
        for(loop_var_two = (loop_var_one + 1U); loop_var_two < (uint32_t)total_elem; loop_var_two++)
        {
            sys_status = SYSTEMSTRING_CharacterCompare( *(CharArr + loop_var_one), *(CharArr + loop_var_two), encoding,lang,&result);

            if(SYSTEMSTRING_STATUS_OK != sys_status )
            {
                GSA_DBG_ERROR(("SYSTEMSTRING_STATUS_NOT_OK.."));
                status = GSA_STATUS_NOT_OK;
                break;
            }
            else
            {
                GSA_DBG_INFO(("SYSTEMSTRING_STATUS_OK"));
            }
            if( result > 0  )
            {
                l_tempChar = *(CharArr + loop_var_one);
                *(CharArr + loop_var_one) = *(CharArr + loop_var_two);
                *(CharArr + loop_var_two) = l_tempChar;
            }
        }

#if 0
    {
                int yat , yat1;
                printf("yathish:THe total elements = %d loop_var_one -> %x and loop_var_two -> %x \n",total_elem,loop_var_one,loop_var_two);
                for(yat = 0; yat < total_elem; yat++)
                {
                    for(yat1 = 0; yat1 < CharArr[0].size; yat1++)
                        printf("The value is -> %x\n",CharArr[yat].bytes[yat1]);
                }
            }
#endif
    }


    GSA_DBG_EXIT(status);

    return     status;

}

static GSA_BASIC_STATUS  GSA_INT_get_system_string_Character_from_Handle(
                                    SYSTEMSTRING_Handle string_handle,
                                    SYSTEMSTRING_Character *CharArr,
                                    uint32_t numOfChar)
{

    GSA_BASIC_STATUS    status  = GSA_STATUS_OK;
    uint32_t             loop_var = 0u;
    SYSTEM_STATUS       sys_status;



    GSA_DBG_ENTER(("GSA_INT_get_system_string_Character_from_Handle"));


    if(numOfChar > 0U)
    {
        for(loop_var = 0U; loop_var < numOfChar; loop_var++)
        {
            sys_status = SYSTEMSTRING_GetCharacterAt(
                                            string_handle,
                                            loop_var,
                                            (CharArr + loop_var ));
            if(SYSTEMSTRING_STATUS_OK != sys_status)
            {
                status = GSA_STATUS_NOT_OK;
                GSA_DBG_ERROR(("SYSTEMSTRING_GetCharacterAt failed"));
                break;
            }
            else
            {
                GSA_DBG_INFO(("The char size for %d index = %d",
                    loop_var,CharArr[loop_var].size));
            }

        }


    }
    else
    {
        GSA_DBG_INFO(("numOfChar is zero"));
    }
    GSA_DBG_EXIT(status);

    return status;


}




static GSA_BASIC_STATUS GSA_INT_remove_duplicates(
                                        const SYSTEMSTRING_Character *OCharArr,
                                        SYSTEMSTRING_Character *FinalCharArr ,
                                        uint32_t result_elem,
                                        uint32_t *result_after_rem_duplicate)
{

    GSA_BASIC_STATUS  status  = GSA_STATUS_OK;
    int32_t         loop_var = 0;
    int32_t         loop_var1 = 0;
    int32_t         flag = 0;
    int32_t         final_index = 0;

    GSA_DBG_ENTER(("GSA_INT_remove_duplicates"));

    for(loop_var = 0; loop_var < (int32_t)result_elem; loop_var++)
    {
        for(loop_var1 = 0; loop_var1 < final_index ; loop_var1++)
        {
            if(!memcmp(OCharArr[loop_var].bytes, FinalCharArr[loop_var1].bytes,(uint32_t)OCharArr[loop_var].size))
            {
                flag = DUPLICATE_PRESENT;
            }
        }
        if((flag == DUPLICATE_NOT_PRESENT) || (loop_var == 0))
        {
            /*memcpy(&FinalCharArr[final_index] , &OCharArr[loop_var], sizeof();*/
            FinalCharArr[final_index] = OCharArr[loop_var];
            final_index++;
        }
        flag = DUPLICATE_NOT_PRESENT;
    }

    *result_after_rem_duplicate = final_index;
    GSA_DBG_EXIT(status);
    return status;


}


/*--------------------------------------------------------------------------*/
int32_t GSA_INT_ComapreNodes (
                SYSTEMUTIL_DLIST_ListNode_t node1,
                SYSTEMUTIL_DLIST_ListNode_t node2)
{
    GSA_RESULT_PARAM_VALUE *pResult1  = NULL;
    GSA_RESULT_PARAM_VALUE *pResult2  = NULL;
    int32_t compare_result = -1;
    uint32_t total_nb_results = 0U;


    GSA_DBG_ENTER(("GSA_INT_ComapreNodes"));

    if( node1 && node2)
    {
        pResult1 = (GSA_RESULT_PARAM_VALUE*)SYSTEMUTIL_DLIST_NodeGet((SYSTEMUTIL_DLIST_ListNode_t)node1);
        pResult2 = (GSA_RESULT_PARAM_VALUE*)SYSTEMUTIL_DLIST_NodeGet((SYSTEMUTIL_DLIST_ListNode_t)node2);
        if(pResult1->param != pResult2->param)
        {
            GSA_DBG_ERROR(("param types are not same ..."));
            compare_result = -1;
        }
        else
        {
            if( (pResult1->param > GSA_PARAM_TYPE_STRING_INVLAID_LOW) &&
                (pResult1->param < GSA_PARAM_TYPE_STRING_INVLAID_HIGH) )
            {
            
                 compare_result = GSA_INT_ResultStringCompare(
                                                &(pResult1->data.string_data),
                                                &(pResult2->data.string_data),
                                                GSA_SEARCH_ISO639_ENGLISH);
            }
            else if( (pResult1->param > GSA_PARAM_TYPE_INTEGER_INVALID_LOW) &&
                     (pResult1->param < GSA_PARAM_TYPE_INTEGER_INVALID_HIGH) )
            {
                GSA_DBG_INFO(("the intiger data in first node = %d",
                                        pResult1->data.int_value));
                GSA_DBG_INFO(("The intiger data in second node = %d",
                                         pResult2->data.int_value));
                if(pResult1->data.int_value ==
                                            pResult2->data.int_value)
                {
                    compare_result = 0;
                }
                else
                {
                    compare_result = 1;
                }
            }
            else if( (pResult1->param > GSA_PARAM_TYPE_SIGNED_INTEGER_INVALID_LOW) &&
                     (pResult1->param < GSA_PARAM_TYPE_SIGNED_INTEGER_INVALID_HIGH) )
            {
                GSA_DBG_INFO(("the integer data in first node = %d",
                                        pResult1->data.sign_int_value));
                GSA_DBG_INFO(("The integer data in second node = %d",
                                         pResult2->data.sign_int_value));
                if(pResult1->data.sign_int_value ==
                                            pResult2->data.sign_int_value)
                {
                    compare_result = 0;
                }
                else
                {
                    compare_result = 1;
                }
            }
            else if( (pResult1->param > GSA_PARAM_TYPE_AGGREGATE_INVALID_LOW) &&
                     (pResult1->param < GSA_PARAM_TYPE_AGGREGATE_INVALID_HIGH) )
            {
                if( (pResult1->sort_key != INT_MAX) && (pResult2->sort_key != INT_MAX)&&
                    (pResult1->sort_key ==
                                pResult2->sort_key) )
                {
                    compare_result = 0;
                }
                else
                {
                    compare_result = 1;
                }
            }
            else
            {
                GSA_DBG_INFO(("pResult1->param: %d ",pResult1->param));
            }
        }
    }
    else
    {
        GSA_DBG_ERROR(("Invalid params..."));
    }

    if(( compare_result == 0U) && (pResult1 != NULL) && (pResult2 !=NULL))
    {
        /* If the result elements are equal,calculate the total number of results */
        total_nb_results = pResult1->nb_results + pResult2->nb_results;
        /* Now need to update in both the nb_results field,as one of the duplicate data is going to be deleted */
        pResult1->nb_results = total_nb_results;
        pResult2->nb_results = total_nb_results;
    }

    GSA_DBG_EXIT(compare_result);
    return compare_result;
}

/****************************************************************************
*
*  Function Name : GSA_INT_DestroyDListResultsAndDList
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
******************************************************************************/
GSA_BASIC_STATUS GSA_INT_DestroyDListResultsAndDList(SYSTEMUTIL_DLIST_List_t result_list, GSA_RESULT_TYPE result_type)
{
    GSA_BASIC_STATUS status = GSA_STATUS_NOT_OK;
    SYSTEMUTIL_DLIST_Count_t result_count = 0;
    uint32_t l_index = 0U;
    SYSTEM_STATUS sys_status;
    SYSTEMUTIL_DLIST_ListNode_t lnode = GSA_INVALID_HANDLE;
    GSA_RESULT_ELEM *search_result = NULL;
    GSA_AUTOCOMPLETE_RESULT_ELEMENT *autocomplete_result = NULL;
    GSA_RESULT_PARAM_VALUE *query_result = NULL;

    GSA_DBG_ENTER(("GSA_INT_DestroyDListResultsAndDList"));

    if(result_list != GSA_INVALID_HANDLE)
    {
        sys_status = SYSTEMUTIL_DLIST_Count(result_list, &result_count);
        if(SYSTEMUTIL_STATUS_OK != sys_status)
        {
            GSA_DBG_ERROR(("SYSTEMUTIL_DLIST_Count failed status = 0x %x", sys_status));
        }
        else
        {
            for(l_index = 0U; l_index < result_count ; l_index++)
            {
                sys_status = SYSTEMUTIL_DLIST_RemoveFirst(result_list, &lnode );
                if(SYSTEMUTIL_STATUS_OK != sys_status)
                {
                    GSA_DBG_ERROR(("SYSTEMUTIL_DLIST_RemoveFirst failed status = 0x %x", sys_status));
                }
                else
                {
                    switch(result_type)
                    {
                        case GSA_RESULT_TYPE_SEARCH_RESULT_ELEM:
                        {
                            search_result = (GSA_RESULT_ELEM *)SYSTEMUTIL_DLIST_NodeGet(lnode);

                            if(search_result != NULL)
                            {
                                GSA_INT_DestroyResultElement(search_result, result_type);
                                search_result = NULL;
                            }
                        }
                        break;

                        case GSA_RESULT_TYPE_AUTOCOMPLETE_RESULT_ELEM:
                        {
                            autocomplete_result = (GSA_AUTOCOMPLETE_RESULT_ELEMENT *)SYSTEMUTIL_DLIST_NodeGet(lnode);

                            if(autocomplete_result != NULL)
                            {
                                GSA_INT_DestroyResultElement(autocomplete_result, result_type);
                                autocomplete_result = NULL;
                            }
                        }
                        break;

                        case GSA_RESULT_TYPE_QUERY_PARAM_RESULT_ELEM:
                        {
                            query_result = (GSA_RESULT_PARAM_VALUE *)SYSTEMUTIL_DLIST_NodeGet(lnode);

                            if(query_result != NULL)
                            {
                                GSA_INT_DestroyResultElement(query_result, result_type);
                                query_result = NULL;
                            }
                        }
                        break;

                        default:
                            break;
                    }

                    sys_status = SYSTEMUTIL_DLIST_NodeDestroy(lnode);

                    if(SYSTEMUTIL_STATUS_OK != sys_status)
                    {
                        GSA_DBG_ERROR(("SYSTEMUTIL_DLIST_NodeDestroy failed status = 0x %x", sys_status));
                    }
                    else
                    {
                        lnode = GSA_INVALID_HANDLE;
                    }
                }
            }
        }


        sys_status = SYSTEMUTIL_DLIST_Destroy(result_list);

        if(SYSTEMUTIL_STATUS_OK != sys_status)
        {
            GSA_DBG_ERROR(("SYSTEMUTIL_DLIST_Destroy failed status = 0x %x", sys_status));
        }
        else
        {
            status = GSA_STATUS_OK;
        }
    }

    GSA_DBG_EXIT(status);

    return(status);
}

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
GSA_BASIC_STATUS GSA_INT_VerifyString(const GSA_STRING_DATA *str_data)
{
    GSA_BASIC_STATUS status = GSA_STATUS_NOT_OK;

    GSA_DBG_ENTER(("GSA_INT_VerifyString"));

    if(NULL == str_data)
    {
        GSA_DBG_ERROR(("str_data passed is NULL"));
    }
    else if((GSA_STRING_TYPE_UNDEF == str_data->string_type) ||
       (GSA_STRING_TYPE_LAST_VALUE <= str_data->string_type))
    {
        GSA_DBG_ERROR(("GSA_INT_VerifyString failed as string type is GSA_STRING_TYPE_UNDEF"));
    }
    else if((GSA_STRING_TYPE_PLAIN_STRING== str_data->string_type) &&
       ((NULL == str_data->string.plain_string.pString) ||
        (0U == str_data->string.plain_string.string_len)))
    {
        GSA_DBG_ERROR(("GSA_INT_VerifyString failed as plain string passed is NULL"));
    }
    else if((GSA_STRING_TYPE_SYSTEM_STRING == str_data->string_type) &&
       (SYSTEMSTRING_NULL_HANDLE == str_data->string.system_string))
    {
        GSA_DBG_ERROR(("GSA_INT_VerifyString failed as system string handle is NULL"));
    }
    else
    {
        status = GSA_STATUS_OK;
    }

    return(status);
}
/*******************************************************************************
*
*  Function Name : GSA_INT_FreeingDlistMemory
*
*******************************************************************************/
/*!
*  \brief     : This function is freeing the dlist mmeory
*
*  \param[in] : d_list_handle Dlist handle
*  \return    : #GSA_STATUS_OK               : Success
*               Not equal to #GSA_STATUS_OK  : Failure
*
*******************************************************************************/
GSA_BASIC_STATUS GSA_INT_FreeingDlistMemory(SYSTEMUTIL_DLIST_List_t d_list_handle)
{
    GSA_BASIC_STATUS            status           = GSA_STATUS_OK;

    GSA_DBG_ENTER(("GSA_INT_FreeingDlistMemory"));

    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_DLIST_Destroy((SYSTEMUTIL_DLIST_List_t)d_list_handle ))
    {
        GSA_DBG_ERROR(("SYSTEMUTIL_DLIST_Destroy failed"));
        status = GSA_STATUS_FAILED;
    }

    GSA_DBG_EXIT(status);

    return status;
}

/*******************************************************************************
*
*  Function Name : GSA_INT_GetNumberOfNodesFromDList
*
*******************************************************************************/
/*!
*  \brief     : This function will give number of nodes from Dlist
*
*  \param[in] : d_list_handle Dlist handle
*  \param[out] : nb_nodes_plugin_list  : Number of the nodes in plugin
*  \return    : #GSA_STATUS_OK               : Success
*               Not equal to #GSA_STATUS_OK  : Failure
*
*******************************************************************************/
GSA_BASIC_STATUS GSA_INT_GetNumberOfNodesFromDList(SYSTEMUTIL_DLIST_List_t d_list_handle,
                                                   uint32_t *nb_nodes_plugin_list)
{

    GSA_BASIC_STATUS  status             = GSA_STATUS_OK;

    GSA_DBG_ENTER(("GSA_INT_GetNumberOfNodesFromDList"));

    GSA_DBG_INFO(("plugin_d_list handle: 0x%x ",d_list_handle));

    *nb_nodes_plugin_list = 0U;

    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_DLIST_Count((SYSTEMUTIL_DLIST_List_t)d_list_handle,nb_nodes_plugin_list ))
    {
        GSA_DBG_ERROR(("SYSTEMUTIL_DLIST_Count failed for plugin"));
        status = GSA_STATUS_FAILED;
    }
    else
    {
         GSA_DBG_INFO(("The number of nodes in the plugin list = %d ",*nb_nodes_plugin_list));
    }

    GSA_DBG_EXIT(status);

    return status;
}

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
                                                 GSA_SEARCH_SOURCE *p_pb_source)
{
    GSA_BASIC_STATUS gsa_status = GSA_STATUS_INVALID_PARAM;
    GSA_SEARCH_SOURCE param_source = GSA_SEARCH_SOURCE_INVALID;

    GSA_DBG_ENTER(("GSA_INT_MapResultTypeToPbSource"));

    if(NULL != p_pb_source)
    {
        gsa_status = GSA_STATUS_OK;

        GSA_DBG_INFO(("Result Type = %d", result_type));

        switch(result_type)
        {
            case GSA_RESULT_ELEM_TYPE_SI_EVENT:
            {
                param_source = GSA_SEARCH_SOURCE_SI;
                break;
            }

            case GSA_RESULT_ELEM_TYPE_DVR_EVENT:
            {
                param_source = GSA_SEARCH_SOURCE_DVR;
                break;
            }

            case GSA_RESULT_ELEM_TYPE_VOD_ASSET:
            {
                param_source = GSA_SEARCH_SOURCE_VOD;
                break;
            }

            case GSA_RESULT_ELEM_TYPE_VOD_LIBRARY_ASSET:
            {
                param_source = GSA_SEARCH_SOURCE_VOD_LIBRARY;
                break;
            }

            case GSA_RESULT_ELEM_TYPE_PDL_ASSET:
            {
                param_source = GSA_SEARCH_SOURCE_PDL;
                break;
            }

            case GSA_RESULT_ELEM_TYPE_CATCHUP_TV_ASSET:
            {
                param_source = GSA_SEARCH_SOURCE_CATCHUP_TV;
                break;
            }

            case GSA_RESULT_ELEM_TYPE_RESTART_TV_ASSET:
            {
                param_source = GSA_SEARCH_SOURCE_RESTART_TV;
                break;
            }

            case GSA_RESULT_ELEM_TYPE_DLNA_ASSET:
            {
                param_source = GSA_SEARCH_SOURCE_DLNA;
                break;
            }

            case GSA_RESULT_ELEM_TYPE_GROUP_CONTENT:
            {
                param_source = GSA_SEARCH_SOURCE_GROUP;
                break;
            }

            default:
            {
                GSA_DBG_ERROR(("Unhandled Result type has been passed to free. Type = %d", result_type));
                gsa_status = GSA_STATUS_NOT_OK;
                break;
            }
        }

        *p_pb_source = param_source;
    }
    else
    {
        GSA_DBG_ERROR(("Invalid PB source reference"));
    }

    GSA_DBG_EXIT(gsa_status);

    return(gsa_status);
}
/****************************************************************************
*
*  Function Name : GSA_CreateSysUtilHandle
*
******************************************************************************/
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
GSA_BASIC_STATUS GSA_CreateSysUtilHandle(void *object , SYSTEMUTIL_HDL_Handle_t *handle)
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    uint32_t gsa_client_id =0U;

    GSA_DBG_ENTER(("GSA_CreateSysUtilHandle"));

    if((NULL == handle) || (NULL == object))
    {
        status = GSA_STATUS_INVALID_PARAM;
    }
    else
    {
        gsa_client_id = GSA_GetGsaClientId();

        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_Create(gsa_client_id, object, handle))
        {
            GSA_DBG_ERROR(("SYSTEMUTIL_HDL_Create() failed"));
            status = GSA_STATUS_NOT_OK;
        }
    }

    GSA_DBG_EXIT(status);
    return(status);
}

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
GSA_BASIC_STATUS GSA_DestroySysUtilHdlObjectAndHdl(SYSTEMUTIL_HDL_Handle_t *p_handle)
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    SYSTEM_STATUS sysutil_status = SYSTEMUTIL_STATUS_FAILED;
    void *p_sysutil_hdl_obj = NULL;

    GSA_DBG_ENTER(("GSA_DestroySysUtilHdlObjectAndHdl"));

    if((NULL != p_handle) &&
       (GSA_INVALID_HANDLE != *p_handle))
    {
        if((SYSTEMUTIL_STATUS_OK == (sysutil_status = SYSTEMUTIL_HDL_GetObject(*p_handle,
                                                           (void **) &p_sysutil_hdl_obj))) &&
           (NULL != p_sysutil_hdl_obj))
        {
            GSA_PORT_free(p_sysutil_hdl_obj);
            p_sysutil_hdl_obj = NULL;
        }
        else
        {
            GSA_DBG_ERROR(("hdl 0X%X get_object Failed status 0x%x", *p_handle, sysutil_status));
        }

        /*Destroy the systemutil handle*/
        if(SYSTEMUTIL_STATUS_OK != (sysutil_status = SYSTEMUTIL_HDL_Destroy(*p_handle)))
        {
            GSA_DBG_ERROR(("destroy hdl 0x%x failed status 0x%x", *p_handle, sysutil_status));
        }
        *p_handle = GSA_INVALID_HANDLE;
    }

    GSA_DBG_EXIT(status);
    return(status);
}

#if 0
GSA_BASIC_STATUS GSA_INT_PrintResultNode(SYSTEMUTIL_DLIST_ListNode_t temp_node)
{
    GSA_RESULT_ELEM         *temp_gsa_result = NULL;
    GSA_BASIC_STATUS        ret_status = GSA_STATUS_OK;
    SYSTEM_STATUS           sys_status = SYSTEMSTRING_STATUS_OK;
    SYSTEMSTRING_Encoding   l_encoding = SYSTEMSTRING_ENCODING_UTF8;
    uint32_t                byte_len = 0U, actual_len = 0U;
    uint8_t                 *buffer = NULL;
    uint32_t                l_index = 0U;
    SYSTEMSTRING_Handle     system_string_handle = SYSTEMSTRING_NULL_HANDLE;

    GSA_DBG_ENTER(("GSA_INT_PrintResultNode"));

    temp_gsa_result = (GSA_RESULT_ELEM*)SYSTEMUTIL_DLIST_NodeGet(temp_node);

    switch(temp_gsa_result->type)
    {
        case GSA_RESULT_ELEM_TYPE_SI_EVENT:
        {
            GSA_DBG_INFO(("GSA_RESULT_ELEM_TYPE_SI_EVENT"));

            if(GSA_STRING_TYPE_PLAIN_STRING == temp_gsa_result->elem.si_info.result_name.string_type)
            {
                GSA_DBG_INFO(("SI data for plain string <Result name> "));
                GSA_DBG_ERROR(("Plain string not supported"));
            }
            else if(GSA_STRING_TYPE_SYSTEM_STRING== temp_gsa_result->elem.si_info.result_name.string_type)
            {
                GSA_DBG_INFO(("SI data for system string<result name>"));

                sys_status = SYSTEMSTRING_GetEncoding(temp_gsa_result->elem.si_info.result_name.string.system_string,
                                                     &l_encoding);
                if(SYSTEMSTRING_STATUS_OK != sys_status)
                {
                    GSA_DBG_ERROR(("SYSTEMSTRING_GetEncoding failed"));
                    break;
                }

                sys_status = SYSTEMSTRING_GetByteLength(temp_gsa_result->elem.si_info.result_name.string.system_string,
                                                            l_encoding,
                                                            &byte_len);
                if(SYSTEMSTRING_STATUS_OK != sys_status)
                {
                    GSA_DBG_ERROR(("SYSTEMSTRING_GetByteLength failed"));
                    break;
                }

                buffer = GSA_PORT_malloc(byte_len * sizeof(uint8_t));
                if(NULL == buffer)
                {
                    GSA_DBG_ERROR(("Buffer is NULL"));
                    break;
                }

                sys_status = SYSTEMSTRING_GetBytes(temp_gsa_result->elem.si_info.result_name.string.system_string,
                                                    l_encoding,
                                                    byte_len,
                                                    &actual_len,
                                                    buffer);
                if(SYSTEMSTRING_STATUS_OK != sys_status)
                {
                    GSA_DBG_ERROR(("SYSTEMSTRING_GetBytes failed"));
                    break;
                }

                GSA_DBG_INFO(("Value of byte_len:%d, actual_len:%d ",byte_len,actual_len));

                GSA_DBG_INFO(("The result name is:"));
                for(l_index = 0U; l_index < actual_len ; l_index++)
                {
                    GSA_DBG_INFO(("%c",buffer[l_index]));
                }
                /*Free the sys buffer*/
                GSA_PORT_free(buffer);
            }
            else
            {
                GSA_DBG_WARN(("Unknown string type"));
            }
            break;
        }
        case GSA_RESULT_ELEM_TYPE_DVR_EVENT:
        {
            GSA_DBG_INFO(("GSA_RESULT_ELEM_TYPE_DVR_EVENT"));

            if(GSA_STRING_TYPE_PLAIN_STRING == temp_gsa_result->elem.dvr_info.result_name.string_type)
            {
                GSA_DBG_INFO(("DVR data for plain string <Result name> "));
                GSA_DBG_ERROR(("Plain string not supported"));
            }
            else if(GSA_STRING_TYPE_SYSTEM_STRING== temp_gsa_result->elem.dvr_info.result_name.string_type)
            {
                GSA_DBG_INFO(("DVR data for system string<result name>"));

                sys_status = SYSTEMSTRING_GetEncoding(temp_gsa_result->elem.dvr_info.result_name.string.system_string,
                                                     &l_encoding);
                if(SYSTEMSTRING_STATUS_OK != sys_status)
                {
                    GSA_DBG_ERROR(("SYSTEMSTRING_GetEncoding failed"));
                    break;
                }

                sys_status = SYSTEMSTRING_GetByteLength(temp_gsa_result->elem.dvr_info.result_name.string.system_string,
                                                            l_encoding,
                                                            &byte_len);
                if(SYSTEMSTRING_STATUS_OK != sys_status)
                {
                    GSA_DBG_ERROR(("SYSTEMSTRING_GetByteLength failed"));
                    break;
                }

                buffer = GSA_PORT_malloc(byte_len * sizeof(uint8_t));
                if(NULL == buffer)
                {
                    GSA_DBG_ERROR(("Buffer is NULL"));
                    break;
                }

                sys_status = SYSTEMSTRING_GetBytes(temp_gsa_result->elem.dvr_info.result_name.string.system_string,
                                                    l_encoding,
                                                    byte_len,
                                                    &actual_len,
                                                    buffer);
                if(SYSTEMSTRING_STATUS_OK != sys_status)
                {
                    GSA_DBG_ERROR(("SYSTEMSTRING_GetBytes failed"));
                    break;
                }

                GSA_DBG_INFO(("Value of byte_len:%d, actual_len:%d ",byte_len,actual_len));

                GSA_DBG_INFO(("The result name is:"));
                for(l_index = 0U; l_index < actual_len ; l_index++)
                {
                    GSA_DBG_INFO(("%c",buffer[l_index]));
                }
                GSA_PORT_free(buffer);
            }
            else
            {
                GSA_DBG_WARN(("Unknown string type"));
            }
            break;
        }
        case GSA_RESULT_ELEM_TYPE_VOD_ASSET:
        {
            GSA_DBG_INFO(("GSA_RESULT_ELEM_TYPE_VOD_ASSET"));

            if(GSA_STRING_TYPE_PLAIN_STRING == temp_gsa_result->elem.vod_info.result_name.string_type)
            {
                GSA_DBG_INFO(("VOD data for plain string <Result name> "));
                GSA_DBG_ERROR(("Plain string not supported"));
            }
            else if(GSA_STRING_TYPE_SYSTEM_STRING== temp_gsa_result->elem.vod_info.result_name.string_type)
            {
                GSA_DBG_INFO(("VOD data for system string<result name>"));

                sys_status = SYSTEMSTRING_GetEncoding(temp_gsa_result->elem.vod_info.result_name.string.system_string,
                                                     &l_encoding);
                if(SYSTEMSTRING_STATUS_OK != sys_status)
                {
                    GSA_DBG_ERROR(("SYSTEMSTRING_GetEncoding failed"));
                    break;
                }

                sys_status = SYSTEMSTRING_GetByteLength(temp_gsa_result->elem.vod_info.result_name.string.system_string,
                                                            l_encoding,
                                                            &byte_len);
                if(SYSTEMSTRING_STATUS_OK != sys_status)
                {
                    GSA_DBG_ERROR(("SYSTEMSTRING_GetByteLength failed"));
                    break;
                }

                buffer = GSA_PORT_malloc(byte_len * sizeof(uint8_t));
                if(NULL == buffer)
                {
                    GSA_DBG_ERROR(("Buffer is NULL"));
                    break;
                }

                sys_status = SYSTEMSTRING_GetBytes(temp_gsa_result->elem.vod_info.result_name.string.system_string,
                                                    l_encoding,
                                                    byte_len,
                                                    &actual_len,
                                                    buffer);
                if(SYSTEMSTRING_STATUS_OK != sys_status)
                {
                    GSA_DBG_ERROR(("SYSTEMSTRING_GetBytes failed"));
                    break;
                }

                GSA_DBG_INFO(("Value of byte_len:%d, actual_len:%d ",byte_len,actual_len));

                GSA_DBG_INFO(("The result name is:"));
                for(l_index = 0U; l_index < actual_len ; l_index++)
                {
                    GSA_DBG_INFO(("%c",buffer[l_index]));
                }
                GSA_PORT_free(buffer);
            }
            else
            {
                GSA_DBG_WARN(("Unknown string type"));
            }
            break;
        }
        case GSA_RESULT_ELEM_TYPE_DLNA_ASSET:
        {
            GSA_DBG_INFO(("GSA_RESULT_ELEM_TYPE_DLNA_ASSET"));
            switch(temp_gsa_result->elem.dlna_info.asset_type)
            {
                case GSA_RESULT_DLNA_ASSET_TYPE_AUDIO:
                {
                    if(GSA_STRING_TYPE_PLAIN_STRING == temp_gsa_result->elem.dlna_info.dlna.audio_asset.title.string_type)
                    {
                        GSA_DBG_INFO(("DLNA Audio data for plain string <Result name> "));
                        GSA_DBG_ERROR(("Plain string not supported"));
                    }
                    else if(GSA_STRING_TYPE_SYSTEM_STRING== temp_gsa_result->elem.dlna_info.dlna.audio_asset.title.string_type)
                    {
                        system_string_handle = temp_gsa_result->elem.dlna_info.dlna.audio_asset.title.string.system_string;
                        GSA_DBG_INFO(("SI data for system string<result name>"));
                        sys_status = SYSTEMSTRING_GetEncoding(system_string_handle,
                                                             &l_encoding);
                        if(SYSTEMSTRING_STATUS_OK != sys_status)
                        {
                            GSA_DBG_ERROR(("SYSTEMSTRING_GetEncoding failed"));
                            break;
                        }
                        sys_status = SYSTEMSTRING_GetByteLength(system_string_handle,
                                                                    l_encoding,
                                                                    &byte_len);
                        if(SYSTEMSTRING_STATUS_OK != sys_status)
                        {
                            GSA_DBG_ERROR(("SYSTEMSTRING_GetByteLength failed"));
                            break;
                        }
                        buffer = GSA_PORT_malloc(byte_len * sizeof(uint8_t));
                        if(NULL == buffer)
                        {
                            GSA_DBG_ERROR(("Buffer is NULL"));
                            break;
                        }
                        sys_status = SYSTEMSTRING_GetBytes(system_string_handle,
                                                            l_encoding,
                                                            byte_len,
                                                            &actual_len,
                                                            buffer);
                        if(SYSTEMSTRING_STATUS_OK != sys_status)
                        {
                            GSA_DBG_ERROR(("SYSTEMSTRING_GetBytes failed"));
                            break;
                        }
                        GSA_DBG_INFO(("Value of byte_len:%d, actual_len:%d ",byte_len,actual_len));
                        GSA_DBG_INFO(("The result name is:"));
                        for(l_index = 0U; l_index < actual_len ; l_index++)
                        {
                            GSA_DBG_INFO(("%c",buffer[l_index]));
                        }
                        GSA_PORT_free(buffer);
                    }
                    else
                    {
                        GSA_DBG_WARN(("Unknown string type"));
                    }
                    break;
                }
                case GSA_RESULT_DLNA_ASSET_TYPE_IMAGE:
                {
                    if(GSA_STRING_TYPE_PLAIN_STRING == temp_gsa_result->elem.dlna_info.dlna.image_asset.result_name.string_type)
                    {
                        GSA_DBG_INFO(("DLNA Audio data for plain string <Result name> "));
                        GSA_DBG_ERROR(("Plain string not supported"));
                    }
                    else if(GSA_STRING_TYPE_SYSTEM_STRING== temp_gsa_result->elem.dlna_info.dlna.image_asset.result_name.string_type)
                    {
                        system_string_handle = temp_gsa_result->elem.dlna_info.dlna.image_asset.result_name.string.system_string;
                        GSA_DBG_INFO(("DLNA Image data for system string<result name>"));
                        sys_status = SYSTEMSTRING_GetEncoding(system_string_handle,
                                                             &l_encoding);
                        if(SYSTEMSTRING_STATUS_OK != sys_status)
                        {
                            GSA_DBG_ERROR(("SYSTEMSTRING_GetEncoding failed"));
                            break;
                        }
                        sys_status = SYSTEMSTRING_GetByteLength(system_string_handle,
                                                                    l_encoding,
                                                                    &byte_len);
                        if(SYSTEMSTRING_STATUS_OK != sys_status)
                        {
                            GSA_DBG_ERROR(("SYSTEMSTRING_GetByteLength failed"));
                            break;
                        }
                        buffer = GSA_PORT_malloc(byte_len * sizeof(uint8_t));
                        if(NULL == buffer)
                        {
                            GSA_DBG_ERROR(("Buffer is NULL"));
                            break;
                        }
                        sys_status = SYSTEMSTRING_GetBytes(system_string_handle,
                                                            l_encoding,
                                                            byte_len,
                                                            &actual_len,
                                                            buffer);
                        if(SYSTEMSTRING_STATUS_OK != sys_status)
                        {
                            GSA_DBG_ERROR(("SYSTEMSTRING_GetBytes failed"));
                            break;
                        }
                        GSA_DBG_INFO(("Value of byte_len:%d, actual_len:%d ",byte_len,actual_len));
                        GSA_DBG_INFO(("The result name is:"));
                        for(l_index = 0U; l_index < actual_len ; l_index++)
                        {
                            GSA_DBG_INFO(("%c",buffer[l_index]));
                        }
                        GSA_PORT_free(buffer);
                    }
                    else
                    {
                        GSA_DBG_WARN(("Unknown string type"));
                    }
                    break;
                }
                case GSA_RESULT_DLNA_ASSET_TYPE_VIDEO:
                {
                    if(GSA_STRING_TYPE_PLAIN_STRING == temp_gsa_result->elem.dlna_info.dlna.video_asset.result_name.string_type)
                    {
                        GSA_DBG_INFO(("DLNA Video data for plain string <Result name> "));
                        GSA_DBG_ERROR(("Plain string not supported"));
                    }
                    else if(GSA_STRING_TYPE_SYSTEM_STRING== temp_gsa_result->elem.dlna_info.dlna.video_asset.result_name.string_type)
                    {
                        system_string_handle = temp_gsa_result->elem.dlna_info.dlna.video_asset.result_name.string.system_string;
                        GSA_DBG_INFO(("DLNA Video data for system string<result name>"));
                        sys_status = SYSTEMSTRING_GetEncoding(system_string_handle,
                                                             &l_encoding);
                        if(SYSTEMSTRING_STATUS_OK != sys_status)
                        {
                            GSA_DBG_ERROR(("SYSTEMSTRING_GetEncoding failed"));
                            break;
                        }
                        sys_status = SYSTEMSTRING_GetByteLength(system_string_handle,
                                                                    l_encoding,
                                                                    &byte_len);
                        if(SYSTEMSTRING_STATUS_OK != sys_status)
                        {
                            GSA_DBG_ERROR(("SYSTEMSTRING_GetByteLength failed"));
                            break;
                        }
                        buffer = GSA_PORT_malloc(byte_len * sizeof(uint8_t));
                        if(NULL == buffer)
                        {
                            GSA_DBG_ERROR(("Buffer is NULL"));
                            break;
                        }
                        sys_status = SYSTEMSTRING_GetBytes(system_string_handle,
                                                            l_encoding,
                                                            byte_len,
                                                            &actual_len,
                                                            buffer);
                        if(SYSTEMSTRING_STATUS_OK != sys_status)
                        {
                            GSA_DBG_ERROR(("SYSTEMSTRING_GetBytes failed"));
                            break;
                        }
                        GSA_DBG_INFO(("Value of byte_len:%d, actual_len:%d ",byte_len,actual_len));
                        GSA_DBG_INFO(("The result name is:"));
                        for(l_index = 0U; l_index < actual_len ; l_index++)
                        {
                            GSA_DBG_INFO(("%c",buffer[l_index]));
                        }
                        GSA_PORT_free(buffer);
                    }
                    else
                    {
                        GSA_DBG_WARN(("Unknown string type"));
                    }
                    break;
                }
                default:
                    GSA_DBG_ERROR(("Invalid content inside DLNA result"));
                break;
            }
            break;
        }
        default:
        {
            GSA_DBG_ERROR(("Error temp_gsa_result->type:%d",temp_gsa_result->type));
            break;
        }
    }
    GSA_DBG_EXIT(ret_status);
    return ret_status;
}
#endif

#if 0
/****************************************************************************
*
*  Function Name : GSA_INT_ReadConfigValues
*
******************************************************************************/
/*!
*  \brief    Read configuration value from GSA config file
*
*  \param[out]  config_file_values : configuration values
*
*  \return      GSA_STATUS_OK            : success
*               Other than GSA_STATUS_OK : failure
*
******************************************************************************/
GSA_BASIC_STATUS GSA_INT_ReadConfigValues(GSA_CONFIG_FILE_VALUES *config_file_values)
{
    SYSTEMCONFIG_HANDLE config_handle;
    GSA_BASIC_STATUS status = GSA_STATUS_OK;

    GSA_DBG_ENTER(("GSA_INT_ReadConfigValues"));

    /* input validation */
    if(NULL == config_file_values)
    {
        GSA_DBG_ERROR(("null input"));
        status = GSA_STATUS_NOT_OK;
    }
    else 
    {
        if(SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_OpenFile((char*)COMPONENT_CONFIG_FILE_NAME,
                                                   &config_handle))
        {
            GSA_DBG_ERROR(("Failed to open config file"));
            status = GSA_STATUS_NOT_OK;
        }
        /* Read retrieval behaviour */
        else if(SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                   GSA_GLOBAL_CONFIGURATION,
                                                   GSA_CONFIG_KEYWORD_PLUGIN_RETRIEVAL_TYPE,
                                                   &(config_file_values->plugin_retrieval_behaviour)))
        {
            GSA_DBG_INFO(("Failed to get plugin retrieval behaviour, default value is SYNC"));
            /*
             * status = GSA_STATUS_NOT_OK;
             * break;
             *
             * If this value is not configured, consider default values as SYNC
             */
            config_file_values->plugin_retrieval_behaviour = GSA_SEARCH_PLUGIN_RETRIEVAL_BEHAVIOUR_SYNC;
            status = GSA_STATUS_OK;
        }
        else
        {
            if((GSA_SEARCH_PLUGIN_RETRIEVAL_BEHAVIOUR_SYNC != config_file_values->plugin_retrieval_behaviour) &&
               (GSA_SEARCH_PLUGIN_RETRIEVAL_BEHAVIOUR_ASYNC != config_file_values->plugin_retrieval_behaviour))
            {
                /*
                 * If this value is not configured with proper value, Make it as failure.
                 * Fusion project will not have default value
                 */
                GSA_DBG_ERROR(("plugin retrieval behaviour is not configured with proper value, It is failure"));
                status = GSA_STATUS_NOT_OK;
            }
        }

        if(SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_CloseFile(config_handle))
        {
            GSA_DBG_ERROR(("Failed to close config file"));
            status = GSA_STATUS_NOT_OK;
        }
    }

    GSA_DBG_EXIT(status);
    return (status);
}
#endif
