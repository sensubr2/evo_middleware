/*
orginated from cmcf_systemstring.c
@orginal work by sairam g.


@author :- srinivasa raghavan.
*/
#include "stdafx.h"
/* ANSI Includes */
/*lint -e129 -e745 -e578 -e10 -e101 -e132 */
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
/*lint +e129 +e745 +e578 +e10 +e101 +e132 */

/* Inter Module Includes */
#include "systemstring.h"
#include "systemconfig.h"
#include "memman_api.h"
#include "memman.h"
#include "systemlang.h"
#include "systemutil_thread.h"
#include "diag_log.h"

/* Intra Module Includes */
extern "C" {
#include "systemstring_private.h"
};
/******************************************************************************
 *****************************Defines*******************************************
 ******************************************************************************/
 /* The below defines have to be used for debuggging */
#ifdef SYSTEMSTRING_ALLOC_DEBUG
#undef SYSTEMSTRING_CreateLong
#undef SYSTEMSTRING_Create
#undef SYSTEMSTRING_Clone
#undef SYSTEMSTRING_DeSerialize
#undef SYSTEMSTRING_Destroy
#endif

/* System String config file name */
#define SYSTEMSTRING_CONFIG_FILE_NAME               "systemstring.cfg"

/* System String memory pool configuration */
#define SYSTEMSTRING_MEMORY_POOL_SECTION_NAME      "MEMORY_CONFIGURATION"
#define SYSTEMSTRING_MEMORY_POOL_SIZE              "POOL_SIZE"

/* System String memory encoding configuration */
#define SYSTEMSTRING_DEFAULT_ENCODING_SECTION_NAME "ENCODING_CONFIGURATION"
#define SYSTEMSTRING_DEFAULT_TABLE_NAME            "DEFAULT_TABLE"
#define SYSTEMSTRING_SUPPORT_UNICODE_SHEKEL_MAPPING "SYSTEMSTRING_SUPPORT_UNICODE_SHEKEL_MAPPING"

/* System String default encoding name length */
#define SYSTEMSTRING_MAX_DEFAULT_ENCODING_NAME_LEN 20U

/* Condition check whether system string initialized or not */
#define IS_SYSTEMSTRING_INITIALIZED                (f_systemstring_init_counter > 0U)

/******************************************************************************
 *****************************Static Variables*************************************
 ******************************************************************************/

static uint32_t f_systemstring_init_counter = 0U;

/* if there is no encoding specified iun config: this should be default */
static SYSTEMSTRING_Encoding f_encoding_configured = SYSTEMSTRING_ENCODING_ISO_6937_DVB;

/*
 * Encoding mapper for ISO languages
 */
static SYSTEMSTRING_MAP_CONFIG_ENCODING f_encoding_map[16] =
{
    {SYSTEMSTRING_ENCODING_ISO_6937_DVB,    "ISO_6937_DVB"},
    {SYSTEMSTRING_ENCODING_ISO_8859_1,      "ISO_8859_1"},
    {SYSTEMSTRING_ENCODING_ISO_8859_2,      "ISO_8859_2"},
    {SYSTEMSTRING_ENCODING_ISO_8859_3,      "ISO_8859_3"},
    {SYSTEMSTRING_ENCODING_ISO_8859_4,      "ISO_8859_4"},
    {SYSTEMSTRING_ENCODING_ISO_8859_5,      "ISO_8859_5"},
    {SYSTEMSTRING_ENCODING_ISO_8859_6,      "ISO_8859_6"},
    {SYSTEMSTRING_ENCODING_ISO_8859_7,      "ISO_8859_7"},
    {SYSTEMSTRING_ENCODING_ISO_8859_8,      "ISO_8859_8"},
    {SYSTEMSTRING_ENCODING_ISO_8859_9,      "ISO_8859_9"},
    {SYSTEMSTRING_ENCODING_ISO_8859_10,     "ISO_8859_10"},
    {SYSTEMSTRING_ENCODING_ISO_8859_11,     "ISO_8859_11"},
    {SYSTEMSTRING_ENCODING_ISO_8859_12,     "ISO_8859_12"},
    {SYSTEMSTRING_ENCODING_ISO_8859_13,     "ISO_8859_13"},
    {SYSTEMSTRING_ENCODING_ISO_8859_14,     "ISO_8859_14"},
    {SYSTEMSTRING_ENCODING_ISO_8859_15,     "ISO_8859_15"}
};

/******************************************************************************
 *****************************Global Variables*************************************
 ******************************************************************************/
/* Global system string memory pool handle */


/* This is unchanged: using as it is from fusion as it has many cross references */
extern "C" bool g_support_shekel_mapping;
bool g_support_shekel_mapping =false;
/* Diag compoennt ID */
extern "C" {
DIAG_LOG_uiSegmentId_t g_systemstring_comp_id; /* This can be use in other files as well */
MEMMAN_API_MemoryPoolHandle *g_systemstring_pool_handle = NULL;
};
/******************************************************************************
 ***********************Local Static Function Declartions*****************************
 ******************************************************************************/

static SYSTEM_STATUS SYSTEMSTRING_PoolInit(void);
static SYSTEM_STATUS SYSTEMSTRING_PoolDestroy(void);
static SYSTEM_STATUS SYSTEMSTRING_ValidateHandle(SYSTEMSTRING_HANDLE_INFO *system_string_handle);

/******************************************************************************
 *  Function Name : SYSTEMSTRING_Init
 *****************************************************************************/
 /*!
 *  \brief         This function registers diag and creates system string pool
 *                  for the very first time. the counter is incremented from the
 *                  next time initialization.
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                 posssible values are
 *                     SYSTEMSTRING_STATUS_OK - successful.
 *                     SYSTEMSTRING_STATUS_CONFIG_FILE_ERROR - reading config
 *                                              parameter failed.
 *                     SYSTEMSTRING_STATUS_FAILED - failure in initializing Diag/
 *                                              memory pool
 *
 *****************************************************************************/
SYSTEM_STATUS SYSTEMSTRING_Init(void)
{
    SYSTEM_STATUS status = SYSTEMSTRING_STATUS_FAILED;

    DIAG_DECLARE_FUNCTION(("SYSTEMSTRING_Init"));
    DIAG_LOG_FN_ENTRY(g_systemstring_comp_id);

    if (f_systemstring_init_counter == 0U)
    {
        /* DIAG Initialization */
        if(DIAG_LOG_STATUS_SUCCESS != DIAG_LOG_Init() )
        {
            /* no other way to print this error: may be a problem in HDI */
#ifdef CDI
            printf("DIAG_LOG_Init():Failed \n");
#endif
        }
        else if(DIAG_LOG_STATUS_SUCCESS != DIAG_LOG_RegisterTraceSegment(
                                                    SYSTEMSTRING_NAME,
                                                    (uint32_t)(strlen(SYSTEMSTRING_NAME)),
                                                    ( DIAG_CMN_tRPCTable_t *) NULL,
                                                    &g_systemstring_comp_id ))
        {
            /* no other way to print this error: may be a problem in HDI */
#ifdef CDI
            printf("DIAG_LOG_RegistereTraceSegment():Failed \n");
#endif
        }
        else if(MEMMAN_API_STATUS_OK != MEMMAN_API_Init())
        {
            DIAG_LOG_FATAL(g_systemstring_comp_id, ("MEMMAN_API_Init():Failed"));
        }
        else
        {
            /* This functions is expected to return SYSTEMSTRING_STATUS_OK */
            status = SYSTEMSTRING_PoolInit();
        }
    }
    else
    {
        status = SYSTEMSTRING_STATUS_OK;
    }

    if(SYSTEM_STATUS_IS_OK(status))
    {
        f_systemstring_init_counter++;
    }
    else
    {
        DIAG_LOG_FATAL(g_systemstring_comp_id, ("System String Init Failed"));
    }

    DIAG_LOG_FN_EXIT(g_systemstring_comp_id, status);
    return status;
}

/******************************************************************************
 *  Function Name : SYSTEMSTRING_Term
 *****************************************************************************/
 /*!
 *  \brief         This function terminates system string pool & Diag for the
 *                  last termination otherwise the counter is reduced
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                 posssible values are
 *                     SYSTEMSTRING_STATUS_OK - successful.
 *                     SYSTEMSTRING_STATUS_FAILED - failure in destroying Diag/
 *                                              memory pool
 *
 *****************************************************************************/
SYSTEM_STATUS SYSTEMSTRING_Term(void)
{
    SYSTEM_STATUS status = SYSTEMSTRING_STATUS_OK;

    DIAG_DECLARE_FUNCTION(("SYSTEMSTRING_Term"));
    DIAG_LOG_FN_ENTRY(g_systemstring_comp_id);

    if(f_systemstring_init_counter > 0U)
    {
        f_systemstring_init_counter--;
        if(f_systemstring_init_counter == 0U)
        {
            /* SYSTEMSTRING termination */
            if(SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_PoolDestroy())
            {
                DIAG_LOG_ERROR(g_systemstring_comp_id, ("SYSTEMSTRING_PoolDestroy Failed"));
                status = SYSTEMSTRING_STATUS_FAILED;
            }
            else if(DIAG_LOG_STATUS_SUCCESS != DIAG_LOG_UnregisterTraceSegment(g_systemstring_comp_id))
            {
                DIAG_LOG_ERROR(g_systemstring_comp_id, ("DIAG_LOG_UnregisterTraceSegment Failed"));
                status = SYSTEMSTRING_STATUS_FAILED;
            }
            /* MEMMAN_API_Term(); */ /* it is not implemented properly in evo */
        }
    }

    DIAG_LOG_FN_EXIT(g_systemstring_comp_id, status);
    return status;
}

/******************************************************************************
 *  Function Name : SYSTEMSTRING_CreateLong
 *****************************************************************************/
 /*!
 *  \brief         This function
 *                 Create a string object from a byte representation of the
 *                  string in a given encoding.
 *
 *                  If the incoming string comes with a SYSTEMSTRING_ENCODING_DVB
 *                  encoding, then this method will automatically convert it to
 *                  the appropriate encoding. Caller shall then call
 *                  SYSTEMSTRING_GetEncoding method to retrieve the actual
 *                  encoding. SYSTEMSTRING_ENCODING_UNCHANGED encoding type is
 *                  not supported.
 *
 *  \param[in]     encoded_string - The encoded string that should be stored in
 *                                 system string
 *  \param[in]     byte_length - The length of the encoded string passed
 *  \param[in]     encoding - The encoding of the string passed
 *  \param[in]     language - The language of the string passed
 *  \param[in]     clonable - Flag indicates Whether the string is clonable or not.
 *                      Note: this is dummy, by default all strings are clonable
 *  \param[out]    handle -Unique handle that will be returned after storing the encoded string
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                 posssible values are
 *                  SYSTEMSTRING_STATUS_OK   - if successful.
 *                  SYSTEMSTRING_STATUS_NULL_POINTER - if handle is null pointer.
 *                  SYSTEMSTRING_STATUS_INVALID_PARAMETER - if encoding,bytelength,
 *                      encodedstring is invalid.
 *                  SYSTEMSTRING_STATUS_NO_MEMORY if memory - allocation for string fails.
 *                  SYSTEMSTRING_STATUS_ENCODING_UNKNOWN - if encoding is unknown.
 *                  SYSTEMSTRING_STATUS_ENCODING_NOT_SUPPORTED    - if encoding is
*                       not supported.
 *
 *  \pre           System string should be intialized
 *
 *  \post          System string will be created and an unique handle will be returned
 *****************************************************************************/
SYSTEM_STATUS SYSTEMSTRING_CreateLong(const uint8_t *encoded_string,
                                      uint16_t byte_length,
                                      SYSTEMSTRING_Encoding encoding,
                                      SYSTEMLANG_ISO639 language,
                                      bool clonable,
                                      SYSTEMSTRING_Handle *handle)
{
    SYSTEMSTRING_HANDLE_INFO *system_string_handle;
    SYSTEMSTRING_Encoding  local_encoding;
    uint32_t               system_string_size = 0U;
    SYSTEM_STATUS          status = SYSTEMSTRING_STATUS_OK;

    DIAG_DECLARE_FUNCTION("SYSTEMSTRING_CreateLong");
    DIAG_LOG_FN_ENTRY(g_systemstring_comp_id);

    /* to avoid lint */
    clonable = clonable;
    /* the return status are retained from SystemString Module */
    if(!IS_SYSTEMSTRING_INITIALIZED)
    {
        /*
         * TBD: Proper return status needs to be realized by Fusion System util
         * and merge then
         */
        DIAG_LOG_ERROR(g_systemstring_comp_id, ("Systemstring is not initialised"));
    }
    else if(handle == NULL)
    {
        DIAG_LOG_ERROR(g_systemstring_comp_id, ("handle is NULL"));
        status = SYSTEMSTRING_STATUS_NULL_POINTER;
    }
    else if((encoding <= SYSTEMSTRING_ENCODING_UNDEF) ||
            (encoding >= SYSTEMSTRING_ENCODING_LastValue) ||
            (encoding == SYSTEMSTRING_ENCODING_UNCHANGED) ||
            (encoded_string == NULL))
    {
        DIAG_LOG_ERROR(g_systemstring_comp_id, ("Invalid param encoding %u encoded_string 0x%X", encoding, encoded_string));
        status = SYSTEMSTRING_STATUS_INVALID_PARAMETER;
    }
    else
    {
        local_encoding = encoding;

        if(encoding == SYSTEMSTRING_ENCODING_DVB)
        {
            if(SYSTEMSTRING_GetEncodingFromString(encoded_string,&local_encoding) != true)
            {
                status = SYSTEMSTRING_STATUS_ENCODING_UNKNOWN;
                DIAG_LOG_ERROR(g_systemstring_comp_id, ("Encoding is unknown %u", encoding));
            }
        }

        if(SYSTEM_STATUS_IS_OK(status))
        {
            if(local_encoding == SYSTEMSTRING_ENCODING_ISO_6937_DVB)
            {
                /*
                 * Reason for need of this:
                 *  If any project does not want to broadcast a control code
                 *  prefix, then they can define the default encoding to be
                 *  used in .cfg file.
                 *  Then, whenever a system string created with dvb, the
                 *  encoding will be stored as define din cfg file for use
                 *  of Get Bytes.
                 */
                local_encoding = f_encoding_configured;
            }

            if(SYSTEMSTRING_CheckEncodingSupport(local_encoding) != true)
            {
                DIAG_LOG_ERROR(g_systemstring_comp_id,
                            ("encoding %u not supported: Enable the Encoding Feature Support",
                                local_encoding));
                status = SYSTEMSTRING_STATUS_ENCODING_NOT_SUPPORTED;
            }
            else
            {
                system_string_handle =
                    (SYSTEMSTRING_HANDLE_INFO*) MEMMAN_API_AllocStaticP(g_systemstring_pool_handle, (sizeof(SYSTEMSTRING_HANDLE_INFO)));

                if (system_string_handle != NULL)
                {
                    system_string_size = ((sizeof(SYSTEMSTRING_INFO) - 1U) + byte_length);
                    system_string_handle->system_string_info =
                        (SYSTEMSTRING_INFO*) MEMMAN_API_AllocStaticP(g_systemstring_pool_handle, system_string_size);
                    if (system_string_handle->system_string_info != NULL)
                    {
                        system_string_handle->system_string_info->encoding = local_encoding;
                        system_string_handle->system_string_info->string_length = byte_length;
                        /* The count starts with '1' here when create first */
                        system_string_handle->system_string_info->clone_count = 1U;
                        system_string_handle->system_string_info->language = language;

                        /* possible null terminator won't be copied */
                        memcpy(system_string_handle->system_string_info->string, encoded_string, (size_t)byte_length);

                        *handle = (SYSTEMSTRING_Handle)system_string_handle;
                        DIAG_LOG_INFO(g_systemstring_comp_id, ("handle 0x%X", system_string_handle));
                    }
                    else
                    {
                        DIAG_LOG_ERROR(g_systemstring_comp_id, ("MEMMAN_API_AllocStaticP Failed for string info"));
                        status = SYSTEMSTRING_STATUS_NO_MEMORY;
                    }
                }
                else
                {
                    DIAG_LOG_ERROR(g_systemstring_comp_id, ("MEMMAN_API_AllocStaticP Failed for Handle"));
                    status = SYSTEMSTRING_STATUS_NO_MEMORY;
                }
            }
        }
    }

    DIAG_LOG_FN_EXIT(g_systemstring_comp_id, status);
    return status;
}

/******************************************************************************
 *  Function Name : SYSTEMSTRING_Create
 *****************************************************************************/
 /*!
 *  \brief         This function
 *                 Create a string object from a byte representation of the
 *                  string in a given encoding.
 *
 *                  If the incoming string comes with a SYSTEMSTRING_ENCODING_DVB
 *                  encoding, then this method will automatically convert it to
 *                  the appropriate encoding. Caller shall then call
 *                  SYSTEMSTRING_GetEncoding method to retrieve the actual
 *                  encoding. SYSTEMSTRING_ENCODING_UNCHANGED encoding type is
 *                  not supported.
 *
 *  \param[in]     encoded_string - The encoded string that should be stored in
 *                                 system string
 *  \param[in]     byte_length - The length of the encoded string passed
 *  \param[in]     encoding - The encoding of the string passed
 *  \param[in]     language - The language of the string passed
 *  \param[in]     clonable - Flag indicates Whether the string is clonable or not.
 *                      Note: this is dummy, by default all strings are clonable
 *  \param[out]    handle -Unique handle that will be returned after storing the encoded string
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                 posssible values are
 *                  SYSTEMSTRING_STATUS_OK   - if successful.
 *                  SYSTEMSTRING_STATUS_NULL_POINTER - if handle is null pointer.
 *                  SYSTEMSTRING_STATUS_INVALID_PARAMETER - if encoding,bytelength,
 *                      encodedstring is invalid.
 *                  SYSTEMSTRING_STATUS_NO_MEMORY if memory - allocation for string fails.
 *                  SYSTEMSTRING_STATUS_ENCODING_UNKNOWN - if encoding is unknown.
 *                  SYSTEMSTRING_STATUS_ENCODING_NOT_SUPPORTED    - if encoding is
 *                       not supported.
 *
 *  \pre           System string should be intialized
 *
 *  \post          System string will be created and an unique handle will be returned
 *****************************************************************************/
SYSTEM_STATUS SYSTEMSTRING_Create(const uint8_t *encoded_string,
                                  uint8_t byte_length,
                                  SYSTEMSTRING_Encoding encoding,
                                  SYSTEMLANG_ISO639 language,
                                  bool clonable,
                                  SYSTEMSTRING_Handle *handle)
{
    SYSTEM_STATUS status = SYSTEMSTRING_STATUS_OK;

    DIAG_DECLARE_FUNCTION("SYSTEMSTRING_Create");
    DIAG_LOG_FN_ENTRY(g_systemstring_comp_id);

    status = SYSTEMSTRING_CreateLong(encoded_string,
                                     (uint16_t)byte_length,
                                     encoding,
                                     language,
                                     clonable,
                                     handle);

    DIAG_LOG_FN_EXIT(g_systemstring_comp_id, status);

    return status;
}

/******************************************************************************
 *  Function Name : SYSTEMSTRING_Destroy
 *****************************************************************************/
 /*!
 *  \brief         This function Destroys the system string handle
 *
 *  \param[in]     handle - The System String handle
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                 posssible values are
 *                      SYSTEMSTRING_STATUS_OK if successful.
 *                      SYSTEMSTRING_STATUS_NULL_POINTER if handle is null.
 *                      SYSTEMSTRING_STATUS_FAILED if Destroy fails.
 *
 *****************************************************************************/
SYSTEM_STATUS SYSTEMSTRING_Destroy(SYSTEMSTRING_Handle handle)
{
    SYSTEM_STATUS          status = SYSTEMSTRING_STATUS_OK;
    SYSTEMSTRING_HANDLE_INFO *system_string_handle = (SYSTEMSTRING_HANDLE_INFO *)handle;

    DIAG_DECLARE_FUNCTION("SYSTEMSTRING_Destroy");
    DIAG_LOG_FN_ENTRY(g_systemstring_comp_id);

    if(SYSTEMSTRING_STATUS_OK != (status = SYSTEMSTRING_ValidateHandle(system_string_handle)))
    {
        DIAG_LOG_ERROR(g_systemstring_comp_id, ("Validation Failed"));
    }
    else
    {
        /* If count is not 0, then only go for destory */
        if((NULL != system_string_handle->system_string_info) &&
           (0U != system_string_handle->system_string_info->clone_count))
        {
            (system_string_handle->system_string_info->clone_count)--;
            if(0U == system_string_handle->system_string_info->clone_count)
            {
                /* Free the system string info also if the count is zero */
                if(!(SYSTEM_STATUS_IS_OK(MEMMAN_API_FreeStaticP(g_systemstring_pool_handle,
                                                                (void*)system_string_handle->system_string_info))))
                {
                    DIAG_LOG_ERROR(g_systemstring_comp_id, ("String Info Free failed 0x%X",
                                                        system_string_handle->system_string_info));
                    status = SYSTEMSTRING_STATUS_FAILED;
                }
            }

            if(SYSTEM_STATUS_IS_OK(MEMMAN_API_FreeStaticP(g_systemstring_pool_handle, handle)))
            {
                DIAG_LOG_INFO(g_systemstring_comp_id,
                ("Freed Handle 0x%X - Still string remains with Count %u",
                        handle,
                        system_string_handle->system_string_info->clone_count));
            }
            else
            {
                DIAG_LOG_ERROR(g_systemstring_comp_id, ("Handle Free failed 0x%X", handle));
                status = SYSTEMSTRING_STATUS_FAILED;
            }
        }
        else
        {
            DIAG_LOG_ERROR(g_systemstring_comp_id, ("Double Free for Handle 0x%X info 0x%X",
                                                        system_string_handle,
                                                        system_string_handle->system_string_info));
        }
    }

    DIAG_LOG_FN_EXIT(g_systemstring_comp_id, status);

    return status;
}

/******************************************************************************
 *  Function Name : SYSTEMSTRING_GetEncoding
 *****************************************************************************/
 /*!
 *  \brief         This function retrieves the encoding of te System String handle
 *
 *  \param[in]     handle - The System String handle
 *  \param[out]    encoding - Encoding of the System String
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                 posssible values are
 *                      SYSTEMSTRING_STATUS_OK if successful.
 *                      SYSTEMSTRING_STATUS_NULL_POINTER if handle is null.
 *
 *****************************************************************************/
SYSTEM_STATUS SYSTEMSTRING_GetEncoding(SYSTEMSTRING_Handle handle, SYSTEMSTRING_Encoding *encoding)
{
    SYSTEM_STATUS status = SYSTEMSTRING_STATUS_OK;
    SYSTEMSTRING_HANDLE_INFO *system_string_handle = (SYSTEMSTRING_HANDLE_INFO *)handle;

    DIAG_DECLARE_FUNCTION("SYSTEMSTRING_GetEncoding");
    DIAG_LOG_FN_ENTRY(g_systemstring_comp_id);

    if(SYSTEMSTRING_STATUS_OK != (status = SYSTEMSTRING_ValidateHandle(system_string_handle)))
    {
        DIAG_LOG_ERROR(g_systemstring_comp_id, ("Validation Failed"));
    }
    else
    {
        *encoding = system_string_handle->system_string_info->encoding;
    }

    DIAG_LOG_FN_EXIT(g_systemstring_comp_id, status);

    return status;
}

/******************************************************************************
*  Function Name : SYSTEMSTRING_GetLanguage
*****************************************************************************/
/*!
*  \brief         This function retrieves the language of the System String
*
*  \param[in]     handle - The System String handle
*  \param[out]    encoding - Encoding of the System String
*
*  \return        Returns the status of the request as SYSTEM_STATUS.
*                 posssible values are
*                      SYSTEMSTRING_STATUS_OK if successful.
*                      SYSTEMSTRING_STATUS_NULL_POINTER if handle is null.
*
*****************************************************************************/
SYSTEM_STATUS SYSTEMSTRING_GetLanguage(SYSTEMSTRING_Handle handle,
                                                  SYSTEMLANG_ISO639 *language)
{
    SYSTEM_STATUS status = SYSTEMSTRING_STATUS_OK;
    SYSTEMSTRING_HANDLE_INFO *system_string_handle = (SYSTEMSTRING_HANDLE_INFO *)handle;

    DIAG_DECLARE_FUNCTION("SYSTEMSTRING_GetLanguage");
    DIAG_LOG_FN_ENTRY(g_systemstring_comp_id);

    if(SYSTEMSTRING_STATUS_OK != (status = SYSTEMSTRING_ValidateHandle(system_string_handle)))
    {
        DIAG_LOG_ERROR(g_systemstring_comp_id, ("Validation Failed"));
    }
    else
    {
        *language = system_string_handle->system_string_info->language;
    }

    DIAG_LOG_FN_EXIT(g_systemstring_comp_id, status);

    return status;
}

/******************************************************************************
 *  Function Name : SYSTEMSTRING_IsClonable
 *****************************************************************************/
 /*!
 *  \brief         This is to enquire whether a system string is clonable or not.
 *                  By Default all system strings are clonable.
 *                  This Interface is realized as all CMC components already
 *                  using it.
 *
 *  \param[in]     handle - The Handle of the system string
 *  \param[out]    clonable - whether a system string is clonable or not
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                 posssible values are
 *                  SYSTEMSTRING_STATUS_OK if successful.
 *                  SYSTEMSTRING_STATUS_NULL_POINTER if first_handle or second_handle
 *                      or result is null.
 *
 *****************************************************************************/
SYSTEM_STATUS SYSTEMSTRING_IsClonable(SYSTEMSTRING_Handle handle,
                                      bool *clonable)
{
    SYSTEM_STATUS status = SYSTEMSTRING_STATUS_OK;
    SYSTEMSTRING_HANDLE_INFO *system_string_handle = (SYSTEMSTRING_HANDLE_INFO *)handle;

    DIAG_DECLARE_FUNCTION("SYSTEMSTRING_IsClonable");
    DIAG_LOG_FN_ENTRY(g_systemstring_comp_id);

    if(SYSTEMSTRING_STATUS_OK != (status = SYSTEMSTRING_ValidateHandle(system_string_handle)))
    {
        DIAG_LOG_ERROR(g_systemstring_comp_id, ("Validation Failed"));
    }
    else
    {
        *clonable = true;
    }

    DIAG_LOG_FN_EXIT(g_systemstring_comp_id, status);
    return status;
}

/******************************************************************************
 *  Function Name : SYSTEMSTRING_GetCharacterLength
 *****************************************************************************/
 /*!
 *  \brief         This is to Get the number of characters in the string.
 *
 *  \param[in]     handle - The Handle of the system string
 *  \param[out]    character_length - The number of characters in the string
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                 posssible values are
 *                  SYSTEMSTRING_STATUS_OK if successful.
 *                  SYSTEMSTRING_STATUS_NULL_POINTER if first_handle or second_handle
 *                      or result is null.
 *
 *****************************************************************************/
SYSTEM_STATUS SYSTEMSTRING_GetCharacterLength(SYSTEMSTRING_Handle handle,
                                              uint32_t *character_length)
{
    SYSTEM_STATUS status = SYSTEMSTRING_STATUS_OK;
    SYSTEMSTRING_HANDLE_INFO *system_string_handle = (SYSTEMSTRING_HANDLE_INFO *)handle;

    DIAG_DECLARE_FUNCTION("SYSTEMSTRING_GetCharacterLength");
    DIAG_LOG_FN_ENTRY(g_systemstring_comp_id);

    if(SYSTEMSTRING_STATUS_OK != (status = SYSTEMSTRING_ValidateHandle(system_string_handle)))
    {
        DIAG_LOG_ERROR(g_systemstring_comp_id, ("Validation Failed"));
    }
    else
    {
        *character_length = 0U;

        SYSTEMSTRING_GetCharCount(&(system_string_handle->system_string_info->string[0]),
                                  system_string_handle->system_string_info->string_length,
                                  system_string_handle->system_string_info->encoding,
                                  character_length);
    }

    DIAG_LOG_FN_EXIT(g_systemstring_comp_id, status);
    return status;
}

/******************************************************************************
 *  Function Name : SYSTEMSTRING_GetCharacterAt
 *****************************************************************************/
 /*!
 *  \brief         This is to Get the character at the given index in the
 *                  systemstring.
 *
 *  \param[in]     handle - The Handle of the system string
 *  \param[in]     position - index at which the character is requested for
 *  \param[out]    character - character at the index
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                 posssible values are
 *                  SYSTEMSTRING_STATUS_OK if successful.
 *                  SYSTEMSTRING_STATUS_NULL_POINTER if first_handle or
 *                      second_handle or result is null.
 *                  SYSTEMSTRING_STATUS_FAILED - failure if character position
 *                      is not in length of string
 *
 *****************************************************************************/
SYSTEM_STATUS SYSTEMSTRING_GetCharacterAt(SYSTEMSTRING_Handle handle,
                                          uint32_t position,
                                          SYSTEMSTRING_Character *character)
{
    SYSTEM_STATUS status = SYSTEMSTRING_STATUS_OK;
    SYSTEMSTRING_HANDLE_INFO *system_string_handle = (SYSTEMSTRING_HANDLE_INFO *)handle;
    uint32_t string_length = 0U;
    uint32_t character_length = 0U;

    DIAG_DECLARE_FUNCTION("SYSTEMSTRING_GetCharacterAt");
    DIAG_LOG_FN_ENTRY(g_systemstring_comp_id);

    if(SYSTEMSTRING_STATUS_OK != (status = SYSTEMSTRING_ValidateHandle(system_string_handle)))
    {
        DIAG_LOG_ERROR(g_systemstring_comp_id, ("Validation Failed"));
    }
    else if(NULL == character)
    {
        DIAG_LOG_ERROR(g_systemstring_comp_id, ("character pointer is NULL"));
        status = SYSTEMSTRING_STATUS_NULL_POINTER;
    }
    else
    {
        string_length = system_string_handle->system_string_info->string_length;

        SYSTEMSTRING_GetCharCount(&(system_string_handle->system_string_info->string[0]),
                                  system_string_handle->system_string_info->string_length,
                                  system_string_handle->system_string_info->encoding,
                                  &character_length);

        if(position >= string_length)
        {
            status = SYSTEMSTRING_STATUS_FAILED;
        }
        else
        {
            character->size = (uint8_t) (string_length / character_length);

            memcpy(character->bytes,
                   &(system_string_handle->system_string_info->string[position * (character->size)]),
                  (size_t)(character->size));
        }
    }

    DIAG_LOG_FN_EXIT(g_systemstring_comp_id, status);
    return status;
}

/******************************************************************************
 *  Function Name : SYSTEMSTRING_CharacterCompare
 *****************************************************************************/
 /*!
 *  \brief         Creates an identical copy of a string. The clone is not affected if the
 *                  string it has been cloned from is subsequently destroyed, and must be
 *                  itself destroyed when no longer required.
 *                  An example of use is to preserve a string obtained from an object,
 *                  after the object itself is destroyed.
 *
 *  \param[in]     first_character - The first character
 *  \param[in]     second_character The second character
 *  \param[in]     encoding The encoding of the string
 *  \param[in]     language The language of the string
 *  \param[out]    result It will tell whether first character  is greater, less or equal.

 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                 posssible values are
 *                  SYSTEMSTRING_STATUS_OK if successful.
 *                  SYSTEMSTRING_STATUS_NULL_POINTER if handle is null pointer.
 *                  SYSTEMSTRING_STATUS_NO_MEMORY if memory allocation for
 *                      string fails.
 *
 *****************************************************************************/
SYSTEM_STATUS SYSTEMSTRING_CharacterCompare(SYSTEMSTRING_Character first_character,
                                            SYSTEMSTRING_Character second_character,
                                            SYSTEMSTRING_Encoding encoding,
                                            SYSTEMLANG_ISO639  language,
                                            int *result)

{
    SYSTEM_STATUS status = SYSTEMSTRING_STATUS_OK;

    DIAG_DECLARE_FUNCTION("SYSTEMSTRING_CharacterCompare");
    DIAG_LOG_FN_ENTRY(g_systemstring_comp_id);

    /* To avoid lint */
    language = language;
    encoding = encoding;

    if(result == NULL)
    {
        DIAG_LOG_ERROR(g_systemstring_comp_id, ("character pointer is NULL"));
        status = SYSTEMSTRING_STATUS_NULL_POINTER;
    }

    else if((first_character.size > SYSTEMSTRING_MAX_CHAR_LENGTH) || (second_character.size > SYSTEMSTRING_MAX_CHAR_LENGTH))
    {
        DIAG_LOG_ERROR(g_systemstring_comp_id, ("first_size %u second_size %u",
                                                    first_character.size,
                                                    second_character.size));
        status = SYSTEMSTRING_STATUS_INVALID_PARAMETER;
    }

    else if(first_character.size == second_character.size)
    {
        *result = memcmp(first_character.bytes, second_character.bytes, (size_t)(first_character.size));
    }

    else
    {
        DIAG_LOG_ERROR(g_systemstring_comp_id, ("first_size %u second_size %u character size is not equal",
                                                    first_character.size,
                                                    second_character.size));
        status = SYSTEMSTRING_STATUS_FAILED;
    }

    DIAG_LOG_FN_EXIT(g_systemstring_comp_id, status);
    return status;
}

/******************************************************************************
 *  Function Name : SYSTEMSTRING_Clone
 *****************************************************************************/
 /*!
 *  \brief         Creates an identical copy of a string. The clone is not affected if the
 *                  string it has been cloned from is subsequently destroyed, and must be
 *                  itself destroyed when no longer required.
 *                  An example of use is to preserve a string obtained from an object,
 *                  after the object itself is destroyed.
 *
 *  \param[in]     handle - The Handle of the system string
 *  \param[out]    cloned_string_handle - The handle of the created string clone
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                 posssible values are
 *                  SYSTEMSTRING_STATUS_OK if successful.
 *                  SYSTEMSTRING_STATUS_NULL_POINTER if handle is null pointer.
 *                  SYSTEMSTRING_STATUS_NO_MEMORY if memory allocation for
 *                      string fails.
 *
 *****************************************************************************/
SYSTEM_STATUS SYSTEMSTRING_Clone(SYSTEMSTRING_Handle handle,
                                 SYSTEMSTRING_Handle *cloned_string_handle)

{
    SYSTEM_STATUS status = SYSTEMSTRING_STATUS_OK;
    SYSTEMSTRING_HANDLE_INFO *system_string_handle = (SYSTEMSTRING_HANDLE_INFO *)handle;
    SYSTEMSTRING_HANDLE_INFO *clone_system_string_handle = NULL;

    DIAG_DECLARE_FUNCTION("SYSTEMSTRING_Clone");
    DIAG_LOG_FN_ENTRY(g_systemstring_comp_id);

    if(!IS_SYSTEMSTRING_INITIALIZED)
    {
        status = SYSTEMSTRING_STATUS_FAILED;
        DIAG_LOG_ERROR(g_systemstring_comp_id, ("Systemstring is not initialised"));
    }
    else if((system_string_handle == NULL) || (cloned_string_handle == NULL))
    {
        DIAG_LOG_ERROR(g_systemstring_comp_id,
            ("handle is NULL handle 0x%X cloned_string_handle 0x%X", handle, cloned_string_handle));
        status = SYSTEMSTRING_STATUS_NULL_POINTER;
    }
    else
    {
        clone_system_string_handle =
            (SYSTEMSTRING_HANDLE_INFO*) MEMMAN_API_AllocStaticP(g_systemstring_pool_handle, (sizeof(SYSTEMSTRING_HANDLE_INFO)));

        if (clone_system_string_handle != NULL)
        {
            system_string_handle = (SYSTEMSTRING_HANDLE_INFO *)handle;
            (system_string_handle->system_string_info->clone_count)++;
            DIAG_LOG_INFO(g_systemstring_comp_id, ("Count Incremented for H 0x%X Clone is 0x%X Cnt %u",
                            system_string_handle,
                            clone_system_string_handle,
                            system_string_handle->system_string_info->clone_count));
            clone_system_string_handle->system_string_info = system_string_handle->system_string_info;
        }
        else
        {
            DIAG_LOG_ERROR(g_systemstring_comp_id, ("MEMMAN_API_AllocStaticP Failed for handle"));
            status = SYSTEMSTRING_STATUS_NO_MEMORY;
        }
        /* handle is NULL if memory is not available */
        *cloned_string_handle = (SYSTEMSTRING_Handle)clone_system_string_handle;
    }

    DIAG_LOG_FN_EXIT(g_systemstring_comp_id, status);
    return status;
}

/******************************************************************************
 *  Function Name : SYSTEMSTRING_GetByteLength
 *****************************************************************************/
 /*!
 *  \brief         This function retrieves the length of the string.
 *                    The conversion schemes supported here are:
 *                 SYSTEMSTRING_ENCODING_UTF8           Convert the string to UTF8.
 *                 SYSTEMSTRING_ENCODING_UTF16          Convert the string to UTF16.
 *                 SYSTEMSTRING_ENCODING_UNCHANGED      Keep original string encoding.
 *                 SYSTEMSTRING_ENCODING_ISO_6937_DVB  Convert the string to ISO 6937 DVB
 *                 SYSTEMSTRING_ENCODING_BINARY         Convert the string to Binary
 *                 SYSTEMSTRING_ENCODING_ASCII          Convert the string to ASCII
 *                 SYSTEMSTRING_ENCODING_BASE64         Convert the string to Base64
 *                 SYSTEMSTRING_ENCODING_ISO_8859_1     Convert the string to ISO 8859 1
 *                 SYSTEMSTRING_ENCODING_ISO_8859_4     Convert the string to ISO 8859 4
 *                 SYSTEMSTRING_ENCODING_ISO_8859_5     Convert the string to ISO 8859 5
 *                 SYSTEMSTRING_ENCODING_ISO_8859_6     Convert the string to ISO 8859 6
 *                 SYSTEMSTRING_ENCODING_ISO_8859_8     Convert the string to ISO 8859 8
 *                 SYSTEMSTRING_ENCODING_ISO_8859_9     Convert the string to ISO 8859 9
 *                 Any Other encoding value will return SYSTEMSTRING_INVALID_PARAMETER.
 *
 *  \param[in]     handle - The Handle of the system string
 *  \param[in]     encoding - The encoding of the system string
 *  \param[out]    byte_length - length of the system string
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                 posssible values are
 *                  SYSTEMSTRING_STATUS_OK if successful.
 *                  SYSTEMSTRING_STATUS_NULL_POINTER if handle is null pointer.
*                   SYSTEMSTRING_STATUS_INVALID_PARAMETER if encoding,bytelength,
 *                      encodedstring is invalid.
 *                  SYSTEMSTRING_STATUS_ENCODING_NOT_SUPPORTED    - if encoding is
 *                       not supported.
 *                  SYSTEMSTRING_STATUS_FAILED retrieval get byte count failed
 *
 *****************************************************************************/
SYSTEM_STATUS SYSTEMSTRING_GetByteLength(SYSTEMSTRING_Handle handle,
                                          SYSTEMSTRING_Encoding encoding,
                                          uint32_t *byte_length)
{
    SYSTEM_STATUS status = SYSTEMSTRING_STATUS_OK;
    SYSTEMSTRING_HANDLE_INFO *system_string_handle = (SYSTEMSTRING_HANDLE_INFO *)handle;

    DIAG_DECLARE_FUNCTION("SYSTEMSTRING_GetByteLength");
    DIAG_LOG_FN_ENTRY(g_systemstring_comp_id);

    if(SYSTEMSTRING_STATUS_OK != (status = SYSTEMSTRING_ValidateHandle(system_string_handle)))
    {
        DIAG_LOG_ERROR(g_systemstring_comp_id, ("Validation Failed"));
    }
    else if((encoding != SYSTEMSTRING_ENCODING_UNCHANGED)
         && (encoding != SYSTEMSTRING_ENCODING_UTF16)
         && (encoding != SYSTEMSTRING_ENCODING_UTF8)
         && (encoding != SYSTEMSTRING_ENCODING_BINARY)
         && (encoding != SYSTEMSTRING_ENCODING_ASCII)
         && (encoding != SYSTEMSTRING_ENCODING_BASE64)
         && (encoding != SYSTEMSTRING_ENCODING_ISO_8859_1)
         && (encoding != SYSTEMSTRING_ENCODING_ISO_8859_4)
         && (encoding != SYSTEMSTRING_ENCODING_ISO_8859_5)
         && (encoding != SYSTEMSTRING_ENCODING_ISO_8859_6)
         && (encoding != SYSTEMSTRING_ENCODING_ISO_8859_8)
         && (encoding != SYSTEMSTRING_ENCODING_ISO_8859_9)
         && (encoding != SYSTEMSTRING_ENCODING_ISO_6937_DVB))
    {
        DIAG_LOG_ERROR(g_systemstring_comp_id, ("Encoding %u is not supported", encoding));
        status = SYSTEMSTRING_STATUS_INVALID_PARAMETER;
    }
    else
    {
        if(encoding == system_string_handle->system_string_info->encoding)
        {
            encoding = SYSTEMSTRING_ENCODING_UNCHANGED;
        }

        if(encoding != SYSTEMSTRING_ENCODING_UNCHANGED)
        {
            /* check whether encoding is supported or not */
            if(SYSTEMSTRING_CheckEncodingSupport(encoding) != true)
            {
                DIAG_LOG_ERROR(g_systemstring_comp_id, ("Encoding %u is not supported", encoding));
                status = SYSTEMSTRING_STATUS_ENCODING_NOT_SUPPORTED;
            }
        }

        /* call get Bytes only if encoding is suported */
        if((SYSTEM_STATUS_IS_OK(status)) &&
           ((SYSTEMSTRING_GetBytesCount(&system_string_handle->system_string_info->string[0],
                                       system_string_handle->system_string_info->encoding,
                                       encoding,
                                       system_string_handle->system_string_info->string_length,
                                       byte_length)) != true))
        {
            DIAG_LOG_ERROR(g_systemstring_comp_id, ("Get Bytes Failed"));
            status = SYSTEMSTRING_STATUS_FAILED;
        }
    }

    DIAG_LOG_FN_EXIT(g_systemstring_comp_id, status);
    return status;

}

/******************************************************************************
 *  Function Name : SYSTEMSTRING_GetBytes
 *****************************************************************************/
 /*!
 *  \brief         This function retrieves the length of the string.
 *                    The conversion schemes supported here are:
 *                 SYSTEMSTRING_ENCODING_UTF8           Convert the string to UTF8.
 *                 SYSTEMSTRING_ENCODING_UTF16          Convert the string to UTF16.
 *                 SYSTEMSTRING_ENCODING_UNCHANGED      Keep original string encoding.
 *                 SYSTEMSTRING_ENCODING_ISO_6937_DVB  Convert the string to ISO 6937 DVB
 *                 SYSTEMSTRING_ENCODING_BINARY         Convert the string to Binary
 *                 SYSTEMSTRING_ENCODING_ASCII          Convert the string to ASCII
 *                 SYSTEMSTRING_ENCODING_BASE64         Convert the string to Base64
 *                 SYSTEMSTRING_ENCODING_ISO_8859_1     Convert the string to ISO 8859 1
 *                 SYSTEMSTRING_ENCODING_ISO_8859_4     Convert the string to ISO 8859 4
 *                 SYSTEMSTRING_ENCODING_ISO_8859_5     Convert the string to ISO 8859 5
 *                 SYSTEMSTRING_ENCODING_ISO_8859_6     Convert the string to ISO 8859 6
 *                 SYSTEMSTRING_ENCODING_ISO_8859_8     Convert the string to ISO 8859 8
 *                 SYSTEMSTRING_ENCODING_ISO_8859_9     Convert the string to ISO 8859 9
 *                 Any Other encoding value will return SYSTEMSTRING_INVALID_PARAMETER.
 *
 *  \param[in]     handle - The handle of the string. {HANDLE}
 *  \param[in]     encoding - The encoding of the byte representation.
 *  \param[in]     buffer_size - The length in bytes of the buffer where the byte
 *                  representation is returned.
 *                  If the buffer is too small for the string, the returned string is
 *                  truncated to fit at a character boundary.
 *  \param[out]    string_length - The actual length in bytes of the returned byte
 *                  representation.
 *  \param[out]    buffer - The buffer where the byte representation of the string string is
 *                  returned.
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                 posssible values are
 *                  SYSTEMSTRING_STATUS_OK if successful.
 *                  SYSTEMSTRING_STATUS_NULL_POINTER if handle is null pointer.
*                   SYSTEMSTRING_STATUS_INVALID_PARAMETER if encoding,bytelength,
 *                      encodedstring is invalid.
 *                  SYSTEMSTRING_STATUS_ENCODING_NOT_SUPPORTED    - if encoding is
 *                       not supported.
 *                  SYSTEMSTRING_STATUS_FAILED retrieval get byte count failed
 *
 *****************************************************************************/
SYSTEM_STATUS SYSTEMSTRING_GetBytes(SYSTEMSTRING_Handle handle,
                                    SYSTEMSTRING_Encoding encoding,
                                    uint32_t buffer_size,
                                    uint32_t *string_length,
                                    uint8_t *buffer)
{
    SYSTEM_STATUS status = SYSTEMSTRING_STATUS_OK;
    SYSTEMSTRING_HANDLE_INFO *system_string_handle = (SYSTEMSTRING_HANDLE_INFO *)handle;
    SYSTEMSTRING_GET_BYTES get_bytes;
    uint32_t string_length_loc = buffer_size;
    uint8_t *src;

    DIAG_DECLARE_FUNCTION("SYSTEMSTRING_GetBytes");
    DIAG_LOG_FN_ENTRY(g_systemstring_comp_id);

    if(SYSTEMSTRING_STATUS_OK != (status = SYSTEMSTRING_ValidateHandle(system_string_handle)))
    {
        DIAG_LOG_ERROR(g_systemstring_comp_id, ("Validation Failed"));
    }
    else if( (encoding != SYSTEMSTRING_ENCODING_UNCHANGED) &&
             (encoding != SYSTEMSTRING_ENCODING_UTF8) &&
             (encoding != SYSTEMSTRING_ENCODING_UTF16) &&
             (encoding != SYSTEMSTRING_ENCODING_BASE64) &&
             (encoding != SYSTEMSTRING_ENCODING_ASCII) &&
             (encoding != SYSTEMSTRING_ENCODING_BINARY) &&
             (encoding != SYSTEMSTRING_ENCODING_ISO_8859_1) &&
             (encoding != SYSTEMSTRING_ENCODING_ISO_8859_4) &&
             (encoding != SYSTEMSTRING_ENCODING_ISO_8859_5) &&
             (encoding != SYSTEMSTRING_ENCODING_ISO_8859_6) &&
             (encoding != SYSTEMSTRING_ENCODING_ISO_8859_8) &&
             (encoding != SYSTEMSTRING_ENCODING_ISO_8859_9) &&
             (encoding != SYSTEMSTRING_ENCODING_ISO_6937_DVB) )
    {
        DIAG_LOG_ERROR(g_systemstring_comp_id, ("encoding %u not supported", encoding));
        status = SYSTEMSTRING_STATUS_INVALID_PARAMETER;
    }
    else
    {
        if(encoding == system_string_handle->system_string_info->encoding)
        {
            DIAG_LOG_INFO(g_systemstring_comp_id, ("encoding unchanged"));
            encoding = SYSTEMSTRING_ENCODING_UNCHANGED;
        }

        if(encoding != SYSTEMSTRING_ENCODING_UNCHANGED)
        {
            /* check whether encoding is supported or not*/
            if(SYSTEMSTRING_CheckEncodingSupport(encoding) != true)
            {
                DIAG_LOG_ERROR(g_systemstring_comp_id, ("encoding %u not supported", encoding));
                status = SYSTEMSTRING_STATUS_ENCODING_NOT_SUPPORTED;
            }
        }

        if(SYSTEM_STATUS_IS_OK(status))
        {
            src = (uint8_t*)&(system_string_handle->system_string_info->string[0]);
            if(encoding == SYSTEMSTRING_ENCODING_BASE64)
            {
                #ifdef SYSTEMSTRING_BASE64_SUPPORT
                SYSTEMSTRING_ConvertASCIIToBase64(src, buffer, system_string_handle->system_string_info->string_length, &string_length_loc);
                *string_length = string_length_loc;
                #endif
            }
            else if(encoding == SYSTEMSTRING_ENCODING_ASCII)
            {
                #ifdef SYSTEMSTRING_BASE64_SUPPORT
                SYSTEMSTRING_ConvertBase64ToASCII(src, buffer, system_string_handle->system_string_info->string_length, &string_length_loc);
                *string_length = string_length_loc;
                #endif
            }
            else if(encoding == SYSTEMSTRING_ENCODING_BINARY)
            {
                #ifdef SYSTEMSTRING_BASE64_SUPPORT
                SYSTEMSTRING_ConvertBase64ToBinary(src, buffer, system_string_handle->system_string_info->string_length, &string_length_loc);
                *string_length = string_length_loc;
                #endif
            }
            else
            {
                get_bytes.source_string = src;
                get_bytes.destination_buffer = buffer;
                get_bytes.source_string_length = system_string_handle->system_string_info->string_length;
                get_bytes.destination_buffer_length = (uint16_t)string_length_loc;
                get_bytes.source_encoding = system_string_handle->system_string_info->encoding;
                get_bytes.request_encoding = encoding;

                if(SYSTEMSTRING_GetConvBytes(&get_bytes, string_length) != true)
                {
                    DIAG_LOG_ERROR(g_systemstring_comp_id, ("Get Conv Bytes failed"));
                    status = SYSTEMSTRING_STATUS_FAILED;
                }
            }
        }
    }

    DIAG_LOG_FN_EXIT(g_systemstring_comp_id, status);
    return status;
}

/******************************************************************************
 *  Function Name : SYSTEMSTRING_Compare
 *****************************************************************************/
 /*!
 *  \brief         Tests if first SYSTEMSTRING object is greater, less or equal
 *
 *  param[in]      first_handle - The handle of the first string.
 *  param[in]      second_handle - The handle of the second string.
 *  param[in]      language - The language of the string. [unused right now]
 *  param[out]     result - It will tell whether first SYSTEMSTRING object is greater, less or equal.
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                 posssible values are
 *                  SYSTEMSTRING_STATUS_OK if successful.
 *                  SYSTEMSTRING_STATUS_NULL_POINTER if first_handle or second_handle
 *                      or result is null.
 *                  SYSTEMSTRING_STATUS_FAILED if encoding is not equal
 *
 *****************************************************************************/
SYSTEM_STATUS SYSTEMSTRING_Compare(SYSTEMSTRING_Handle first_handle,
                                   SYSTEMSTRING_Handle second_handle,
                                   SYSTEMLANG_ISO639 language,
                                   SYSTEMSTRING_CompareResult *result)
{
    SYSTEMSTRING_HANDLE_INFO *system_string_handle1 = (SYSTEMSTRING_HANDLE_INFO *)first_handle;
    SYSTEMSTRING_HANDLE_INFO *system_string_handle2 = (SYSTEMSTRING_HANDLE_INFO *)second_handle;
    SYSTEM_STATUS status = SYSTEMSTRING_STATUS_OK;
    uint32_t string_length = 0U;
    int32_t  compare_result;

    DIAG_DECLARE_FUNCTION("SYSTEMSTRING_Compare");
    DIAG_LOG_FN_ENTRY(g_systemstring_comp_id);

    /* To avoid lint */
    language = language;
    if ((system_string_handle1 == NULL) || (system_string_handle2 == NULL) || (result == NULL))
    {
         status = SYSTEMSTRING_STATUS_NULL_POINTER;
         DIAG_LOG_ERROR(g_systemstring_comp_id, ("Wrong handles handle1 0x%X handle 2 0x%X result 0x%X",
                                                system_string_handle1,
                                                system_string_handle2,
                                                result));
    }
    else if((system_string_handle1->system_string_info->encoding) !=
            (system_string_handle2->system_string_info->encoding))
    {
         status = SYSTEMSTRING_STATUS_FAILED;
         DIAG_LOG_ERROR(g_systemstring_comp_id, ("Encoding doesn't match 1 %u 2 %u",
                                                system_string_handle1->system_string_info->encoding,
                                                system_string_handle2->system_string_info->encoding));
    }
    else
    {
        if(system_string_handle1->system_string_info->string_length >
                                system_string_handle2->system_string_info->string_length)
        {
            string_length = system_string_handle2->system_string_info->string_length;
        }
        else
        {
            string_length = system_string_handle1->system_string_info->string_length;
        }

        compare_result = memcmp(system_string_handle2->system_string_info->string,
                                                    system_string_handle1->system_string_info->string,
                                                    (size_t)(string_length));
        /* TBD: this is bug, to be corrected in future when fusion checks in */
        if(compare_result == 0)
        {
            if(string_length < system_string_handle2->system_string_info->string_length)
            {
                *result = SYSTEMSTRING_COMPARE_RESULT_GREATER;
            }
            else if(string_length < system_string_handle1->system_string_info->string_length)
            {
                *result = SYSTEMSTRING_COMPARE_RESULT_LESSER;
            }
            else
            {
                *result = SYSTEMSTRING_COMPARE_RESULT_EQUAL;
            }
        }
        else if(compare_result > 0)
        {
            *result = SYSTEMSTRING_COMPARE_RESULT_GREATER;
        }
        else
        {
            *result = SYSTEMSTRING_COMPARE_RESULT_LESSER;
        }
    }

    DIAG_LOG_FN_EXIT(g_systemstring_comp_id, status);
    return status;
}

/******************************************************************************
 *  Function Name : SYSTEMSTRING_PoolInit
 *****************************************************************************/
 /*!
 *  \brief         This function Creates pool for system string module
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                 posssible values are
 *                     SYSTEMSTRING_STATUS_OK - successful.
 *                     SYSTEMSTRING_STATUS_CONFIG_FILE_ERROR - reading config
 *                                              parameter failed.
 *
 *****************************************************************************/
#if 0
static SYSTEM_STATUS SYSTEMSTRING_PoolInit(void)
{
    SYSTEMCONFIG_HANDLE config_handle;
    SYSTEM_STATUS status = SYSTEMSTRING_STATUS_OK;
    char default_table_name[SYSTEMSTRING_MAX_DEFAULT_ENCODING_NAME_LEN];
    uint32_t default_table_name_len = SYSTEMSTRING_MAX_DEFAULT_ENCODING_NAME_LEN;
    uint32_t encoding_map_index;
    uint32_t pool_size;

    DIAG_DECLARE_FUNCTION("SYSTEMSTRING_PoolInit");
    DIAG_LOG_FN_ENTRY(g_systemstring_comp_id);

    if (SYSTEMCONFIG_OpenFile(SYSTEMSTRING_CONFIG_FILE_NAME, &config_handle) == SYSTEMCONFIG_STATUS_OK)
    {
        if(SYSTEMCONFIG_GetStringValue(config_handle,
                                        SYSTEMSTRING_DEFAULT_ENCODING_SECTION_NAME,
                                        SYSTEMSTRING_DEFAULT_TABLE_NAME,
                                        &default_table_name_len,
                                        default_table_name) == SYSTEMCONFIG_STATUS_OK )
        {
            for(encoding_map_index = 0U; encoding_map_index < 16U; encoding_map_index++)
            {
                if( !(strcmp(f_encoding_map[encoding_map_index].default_table_name, default_table_name)))
                {
                    f_encoding_configured = f_encoding_map[encoding_map_index].encoding;
                    break;
                }
            }
        }

        if(SYSTEMCONFIG_GetBooleanValue(config_handle,
                                     SYSTEMSTRING_DEFAULT_ENCODING_SECTION_NAME,
                                     SYSTEMSTRING_SUPPORT_UNICODE_SHEKEL_MAPPING,
                                     &g_support_shekel_mapping) != SYSTEMCONFIG_STATUS_OK)
        {
            DIAG_LOG_FATAL(g_systemstring_comp_id,
                ("Cannot retrieve SYSTEMSTRING_SUPPORT_UNICODE_SHEKEL_MAPPING value "));
            status = SYSTEMSTRING_STATUS_CONFIG_FILE_ERROR;
        }

        if(SYSTEMCONFIG_GetIntegerValue(config_handle,
                                        SYSTEMSTRING_MEMORY_POOL_SECTION_NAME,
                                        SYSTEMSTRING_MEMORY_POOL_SIZE,
                                        &pool_size) != SYSTEMCONFIG_STATUS_OK)
        {
            status = SYSTEMSTRING_STATUS_CONFIG_FILE_ERROR;
        }

        if (SYSTEMCONFIG_CloseFile(config_handle) != SYSTEMCONFIG_STATUS_OK)
        {
            DIAG_LOG_FATAL(g_systemstring_comp_id, ("Cannot close config file"));
            status = SYSTEMSTRING_STATUS_CONFIG_FILE_ERROR;
        }

        if (SYSTEM_STATUS_IS_OK(status))
        {
            if(MEMMAN_API_STATUS_OK != MEMMAN_API_MemoryPoolCreateFixedSizeP(
                                            &g_systemstring_pool_handle,
                                            SYSTEMSTRING_POOL_PREFIX,
                                            NULL,
                                            pool_size))
            {
                DIAG_LOG_FATAL(g_systemstring_comp_id,
                                        ("SYSTEMUTIL_THR_CreateMemoryPool failed"));
                status = SYSTEMSTRING_STATUS_FAILED;
            }
        }
    }
    else
    {
        DIAG_LOG_FATAL(g_systemstring_comp_id, ("Cannot open config file"));
        status = SYSTEMSTRING_STATUS_CONFIG_FILE_ERROR;
    }

    DIAG_LOG_FN_EXIT(g_systemstring_comp_id, status);
    return status;
}
#else
static SYSTEM_STATUS SYSTEMSTRING_PoolInit(void)
{
    SYSTEMCONFIG_HANDLE config_handle;
    SYSTEM_STATUS status = SYSTEMSTRING_STATUS_OK;
    char default_table_name[SYSTEMSTRING_MAX_DEFAULT_ENCODING_NAME_LEN];
    uint32_t default_table_name_len = SYSTEMSTRING_MAX_DEFAULT_ENCODING_NAME_LEN;
    uint32_t encoding_map_index;
    uint32_t pool_size = 10000;

    DIAG_DECLARE_FUNCTION("SYSTEMSTRING_PoolInit");
    DIAG_LOG_FN_ENTRY(g_systemstring_comp_id);
#if 0
    if (SYSTEMCONFIG_OpenFile(SYSTEMSTRING_CONFIG_FILE_NAME, &config_handle) == SYSTEMCONFIG_STATUS_OK)
    {
        if(SYSTEMCONFIG_GetStringValue(config_handle,
                                        SYSTEMSTRING_DEFAULT_ENCODING_SECTION_NAME,
                                        SYSTEMSTRING_DEFAULT_TABLE_NAME,
                                        &default_table_name_len,
                                        default_table_name) == SYSTEMCONFIG_STATUS_OK )
        {
            for(encoding_map_index = 0U; encoding_map_index < 16U; encoding_map_index++)
            {
                if( !(strcmp(f_encoding_map[encoding_map_index].default_table_name, default_table_name)))
                {
                    f_encoding_configured = f_encoding_map[encoding_map_index].encoding;
                    break;
                }
            }
        }

        if(SYSTEMCONFIG_GetBooleanValue(config_handle,
                                     SYSTEMSTRING_DEFAULT_ENCODING_SECTION_NAME,
                                     SYSTEMSTRING_SUPPORT_UNICODE_SHEKEL_MAPPING,
                                     &g_support_shekel_mapping) != SYSTEMCONFIG_STATUS_OK)
        {
            DIAG_LOG_FATAL(g_systemstring_comp_id,
                ("Cannot retrieve SYSTEMSTRING_SUPPORT_UNICODE_SHEKEL_MAPPING value "));
            status = SYSTEMSTRING_STATUS_CONFIG_FILE_ERROR;
        }

        if(SYSTEMCONFIG_GetIntegerValue(config_handle,
                                        SYSTEMSTRING_MEMORY_POOL_SECTION_NAME,
                                        SYSTEMSTRING_MEMORY_POOL_SIZE,
                                        &pool_size) != SYSTEMCONFIG_STATUS_OK)
        {
            status = SYSTEMSTRING_STATUS_CONFIG_FILE_ERROR;
        }

        if (SYSTEMCONFIG_CloseFile(config_handle) != SYSTEMCONFIG_STATUS_OK)
        {
            DIAG_LOG_FATAL(g_systemstring_comp_id, ("Cannot close config file"));
            status = SYSTEMSTRING_STATUS_CONFIG_FILE_ERROR;
        }

        if (SYSTEM_STATUS_IS_OK(status))
        {
            if(MEMMAN_API_STATUS_OK != MEMMAN_API_MemoryPoolCreateFixedSizeP(
                                            &g_systemstring_pool_handle,
                                            SYSTEMSTRING_POOL_PREFIX,
                                            NULL,
                                            pool_size))
            {
                DIAG_LOG_FATAL(g_systemstring_comp_id,
                                        ("SYSTEMUTIL_THR_CreateMemoryPool failed"));
                status = SYSTEMSTRING_STATUS_FAILED;
            }
        }
    }
    else
    {
        DIAG_LOG_FATAL(g_systemstring_comp_id, ("Cannot open config file"));
        status = SYSTEMSTRING_STATUS_CONFIG_FILE_ERROR;
    }
#endif
	
	      if(MEMMAN_API_STATUS_OK != MEMMAN_API_MemoryPoolCreateFixedSizeP(
                                            &g_systemstring_pool_handle,
                                            SYSTEMSTRING_POOL_PREFIX,
                                            NULL,
                                            pool_size))
            {
                DIAG_LOG_FATAL(g_systemstring_comp_id,
                                        ("SYSTEMUTIL_THR_CreateMemoryPool failed"));
                status = SYSTEMSTRING_STATUS_FAILED;
            }

    DIAG_LOG_FN_EXIT(g_systemstring_comp_id, status);
    return status;
}
#endif
/******************************************************************************
 *  Function Name : SYSTEMSTRING_PoolDestroy
 *****************************************************************************/
 /*!
 *  \brief         This function Creates pool for system string module
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                 posssible values are
 *                     SYSTEMSTRING_STATUS_OK - successful.
 *                     SYSTEMSTRING_STATUS_FAILED - failed to destory pool
 *
 *****************************************************************************/
static SYSTEM_STATUS SYSTEMSTRING_PoolDestroy(void)
{
    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("SYSTEMSTRING_PoolDestroy");
    DIAG_LOG_FN_ENTRY(g_systemstring_comp_id);

    if (SYSTEM_STATUS_IS_OK(MEMMAN_API_MemoryPoolDestroyP(g_systemstring_pool_handle)))
    {
        status = SYSTEMSTRING_STATUS_OK;
    }
    else
    {
        status = SYSTEMSTRING_STATUS_FAILED;
    }

    DIAG_LOG_FN_EXIT(g_systemstring_comp_id, status);
    return status;
}

/******************************************************************************
 *  Function Name : SYSTEMSTRING_ValidateHandle
 *****************************************************************************/
 /*!
 *  \brief         This function checks whether system string initialized or not and then
 *                  validates parameter
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                 posssible values are
 *                  SYSTEMSTRING_STATUS_NULL_POINTER if first_handle or second_handle
 *                      or result is null.
 *                  SYSTEMSTRING_STATUS_OK if success
 *
 *****************************************************************************/
static SYSTEM_STATUS SYSTEMSTRING_ValidateHandle(SYSTEMSTRING_HANDLE_INFO *system_string_handle)
{
    SYSTEM_STATUS status = SYSTEMSTRING_STATUS_OK;

    DIAG_DECLARE_FUNCTION("SYSTEMSTRING_ValidateHandle");
    DIAG_LOG_FN_ENTRY(g_systemstring_comp_id);

    if(!IS_SYSTEMSTRING_INITIALIZED)
    {
        /*
         * TBD: Proper return status needs to be realized by Fusion System util
         * and merge then
         */
        DIAG_LOG_ERROR(g_systemstring_comp_id, ("Systemstring is not initialised"));
    }
    else if(system_string_handle == NULL)
    {
        DIAG_LOG_ERROR(g_systemstring_comp_id, ("handle is NULL"));
        status = SYSTEMSTRING_STATUS_NULL_POINTER;
    }
    else
    {
        ;
    }

    DIAG_LOG_FN_EXIT(g_systemstring_comp_id, status);
    return status;
}

#ifdef SYSTEMSTRING_ALLOC_DEBUG
SYSTEM_STATUS SYSTEMSTRING_CreateDebug(const uint8_t *encoded_string,
                                       uint8_t byte_length,
                                       SYSTEMSTRING_Encoding encoding,
                                       SYSTEMLANG_ISO639 language,
                                       bool clonable,
                                       SYSTEMSTRING_Handle *handle,
                                       const char *client,
                                       const char *file,
                                       int32_t line)
{
    SYSTEM_STATUS status = SYSTEMSTRING_STATUS_OK;

    DIAG_DECLARE_FUNCTION("SYSTEMSTRING_CreateDebug");
    DIAG_LOG_FN_ENTRY(g_systemstring_comp_id);

    status = SYSTEMSTRING_Create(encoded_string, byte_length, encoding, language, clonable, handle);

    if( SYSTEMSTRING_STATUS_OK == status )
    {
        DIAG_LOG_INFO(g_systemstring_comp_id, ("SYSTEMSTRING_Create: handle=%#010x file='%s' line=%d", *handle, file, line));
    }

    DIAG_LOG_FN_EXIT(g_systemstring_comp_id, status);
    return status;

}

SYSTEM_STATUS SYSTEMSTRING_CreateLongDebug(const uint8_t *encoded_string,
                                           uint16_t byte_length,
                                           SYSTEMSTRING_Encoding encoding,
                                           SYSTEMLANG_ISO639 language,
                                           bool clonable,
                                           SYSTEMSTRING_Handle *handle,
                                           const char *client,
                                           const char *file,
                                           int32_t line)
{
    SYSTEM_STATUS status = SYSTEMSTRING_STATUS_OK;

    DIAG_DECLARE_FUNCTION("SYSTEMSTRING_CreateLongDebug");
    DIAG_LOG_FN_ENTRY(g_systemstring_comp_id);

    status = SYSTEMSTRING_CreateLong(encoded_string, byte_length, encoding, language, clonable, handle);

    if( SYSTEMSTRING_STATUS_OK == status )
    {
        DIAG_LOG_INFO(g_systemstring_comp_id, ("SYSTEMSTRING_CreateLong: handle=%#010x file='%s' line=%d",
            *handle, file, line));
    }

    DIAG_LOG_FN_EXIT(g_systemstring_comp_id, status);
    return status;
}

SYSTEM_STATUS SYSTEMSTRING_CloneDebug(SYSTEMSTRING_Handle handle,
                                      SYSTEMSTRING_Handle *clone_handle,
                                      const char *client,
                                      const char *file,
                                      int32_t line)
{
    SYSTEM_STATUS status = SYSTEMSTRING_STATUS_OK;

    DIAG_DECLARE_FUNCTION("SYSTEMSTRING_CloneDebug");
    DIAG_LOG_FN_ENTRY(g_systemstring_comp_id);

    status = SYSTEMSTRING_Clone(handle, clone_handle);

    DIAG_LOG_FN_EXIT(g_systemstring_comp_id, status);

    if( SYSTEMSTRING_STATUS_OK == status )
    {
        DIAG_LOG_INFO(g_systemstring_comp_id, ("SYSTEMSTRING_Clone: handle 0x%x clone_handle 0x%X file %s line %u",
                                        handle,
                                        *clone_handle,
                                        file,
                                        line));
    }

    return status;
}

SYSTEM_STATUS SYSTEMSTRING_DestroyDebug(SYSTEMSTRING_Handle handle,
                                        const char *client,
                                        const char *file,
                                        int32_t line)
{
    SYSTEM_STATUS status = SYSTEMSTRING_STATUS_OK;

    DIAG_DECLARE_FUNCTION("SYSTEMSTRING_DestroyDebug");
    DIAG_LOG_FN_ENTRY(g_systemstring_comp_id);

    DIAG_LOG_INFO(g_systemstring_comp_id, ("SYSTEMSTRING_Destroy: handle 0x%X file %s line %u",
                                            handle,
                                            file,
                                            line));

    status = SYSTEMSTRING_Destroy(handle);

    DIAG_LOG_FN_EXIT(g_systemstring_comp_id, status);
    return status;
}

#endif /* SYSTEMSTRING_ALLOC_DEBUG */


