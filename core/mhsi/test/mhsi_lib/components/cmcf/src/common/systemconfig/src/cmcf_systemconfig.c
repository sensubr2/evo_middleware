/*
    Copyright (c) NDS Limited 2005

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

/**
 * @brief System Config (SYSTEMCONFIG) - System Config Interface
 *
 * This Interface allows clients within the system to read the contents of
 * configuration files conforming to the following standards
 *
 *
*/
#ifdef CDI
#include <fcntl.h>
#include <unistd.h>
#endif
#include <string.h>
#include "systemconfig_private.h"
#include "systemconfig.h"
#ifndef CDI

#ifdef ENABLE_MHSI_SUPPORT
#include "mhsi.h"
#endif

#ifdef ENABLE_MHC_SUPPORT
#include "mhc.h"
#endif

#ifdef ENABLE_MULTIPLE_USB_DONGLES_SUPPORT
#include "usb_dongle.h"
#endif /* ENABLE_MULTIPLE_USB_DONGLES_SUPPORT */

#include "systemstring_hdi_config.h"

#endif

#ifndef CDI
#define MAX_NUM_OF_CONFIG_FILES_SUPPORTED 5U
static SYSTEMCONFIG_HANDLE_HDI systemconfig_handle_hdi[MAX_NUM_OF_CONFIG_FILES_SUPPORTED];
#endif
/*===========================================================================*/
/**  @brief useful macros for parsing strings
  */
/*===========================================================================*/
#define isValidFileCharacter(C) (isValidNameCharacter((C)) || ((C) == '.') || ((C) == '/'))

/* Base location for files */
#ifndef CMCF_CONFIG_DESTINATION_PATH
#define CMCF_CONFIG_DESTINATION_PATH "/NDS/config/"
#endif

/* Error table for aiding client diagnostics */
typedef struct _tERROR_TABLE_RECORD
{
    SYSTEM_STATUS status;
    char *string;
} ERROR_TABLE_RECORD;

static ERROR_TABLE_RECORD f_SYSCFG_error_table[] =
{
    {   SYSTEMCONFIG_STATUS_OK,                         "SYSTEMCONFIG OK"                        },
    {   SYSTEMCONFIG_STATUS_NOT_OK,                     "SYSTEMCONFIG NOT_OK"                    },
    {   SYSTEMCONFIG_STATUS_FILENAME_TOO_LONG,          "SYSTEMCONFIG FILENAME_TOO_LONG"         },
    {   SYSTEMCONFIG_STATUS_FILENAME_INVALID,           "SYSTEMCONFIG FILENAME_INVALID"          },
    {   SYSTEMCONFIG_STATUS_OPEN_FAILED,                "SYSTEMCONFIG OPEN_FAILED"               },
    {   SYSTEMCONFIG_STATUS_CLOSE_FAILED,               "SYSTEMCONFIG CLOSE_FAILED"              },
    {   SYSTEMCONFIG_STATUS_READ_FAILED,                "SYSTEMCONFIG READ_FAILED"               },
    {   SYSTEMCONFIG_STATUS_LSEEK_FAILED,               "SYSTEMCONFIG LSEEK_FAILED"              },
    {   SYSTEMCONFIG_STATUS_NULL_PASSED_TO_FUNCTION,    "SYSTEMCONFIG NULL_PASSED_TO_FUNCTION"   },
    {   SYSTEMCONFIG_STATUS_SECTION_INVALID,            "SYSTEMCONFIG SECTION_INVALID"           },
    {   SYSTEMCONFIG_STATUS_KEYWORD_INVALID,            "SYSTEMCONFIG KEYWORD_INVALID"           },
    {   SYSTEMCONFIG_STATUS_KEY_TYPE_INVALID,           "SYSTEMCONFIG KEY_TYPE_INVALID"          },
    {   SYSTEMCONFIG_STATUS_SECTION_NOT_FOUND,          "SYSTEMCONFIG SECTION_NOT_FOUND"         },
    {   SYSTEMCONFIG_STATUS_KEYWORD_NOT_FOUND,          "SYSTEMCONFIG KEYWORD_NOT_FOUND"         },
    {   SYSTEMCONFIG_STATUS_KEY_VALUE_INVALID,          "SYSTEMCONFIG KEY_VALUE_INVALID"         },
    {   0U,                                             "SYSTEMCONFIG status out of range"       }
};

static const uint32_t f_SYSCFG_error_table_size = sizeof(f_SYSCFG_error_table) / sizeof(ERROR_TABLE_RECORD);


/*===========================================================================*/
/**  @brief Initialise the SYSTEMCONFIG interface.
  *
  *  @return #SYSTEMCONFIG_STATUS_OK if request is successful.
  *  @return #SYSTEMCONFIG_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMCONFIG_Init(void)
{
    return (SYSTEMCONFIG_STATUS_OK);
}


/*===========================================================================*/
/**  @brief Terminate the SYSTEMCONFIG interface.
  *
  *  @return #SYSTEMCONFIG_STATUS_OK if request is successful.
  *  @return #SYSTEMCONFIG_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMCONFIG_Term(void)
{
    return (SYSTEMCONFIG_STATUS_OK);
}

/**
 * @defgroup SYSTEMCONFIG_InterfaceMethods System Config Interface Methods
 * @ingroup SystemLibraries
 * @{
 */

/*===========================================================================*/
/**  @brief Allows clients within the system to open a config file for
  *   future access.
  *
  *  @param[in] filename   The name of the file to be opened, relative to the
  *                        default path
  *  @param[out] handle    Returned handle to the opened config file
  *
  *  @return               #SYSTEMCONFIG_STATUS_OK if request is successful,
  *                        #SYSTEMCONFIG_STATUS_FILENAME_TOO_LONG if the
  *                        supplied filename is too long
  *                        #SYSTEMCONFIG_STATUS_FILENAME_INVALID if the
  *                        supplied filename contains illegal characters
  *                        #SYSTEMCONFIG_STATUS_NULL_PASSED_TO_FUNCTION if the
  *                        pointer to the handle or the filename is NULL.
  *                        #SYSTEMCONFIG_STATUS_OPEN_FAILED if the
  *                        call to open() failed. Use errno to diagnose.
  *                        #SYSTEMCONFIG_STATUS_NOT_OK on any other error.
  *
  *  @post If successful the specified config file will be open
  *
  *  @sa SYSTEMCONFIG_CloseFile
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMCONFIG_OpenFile(const char *filename,
                                    SYSTEMCONFIG_HANDLE *handle)
{
#ifdef CDI
    char          pathname[ MAX_CONFIG_PATHNAME_LENGTH + 1U ];
#endif
    uint32_t      pathname_length;
    bool          filename_error = false; /* Assume this until proven otherwise */
    bool          filename_is_only_dots = true; /* Assume this until proven otherwise */
    int           fh = -1;
    SYSTEM_STATUS retval = SYSTEMCONFIG_STATUS_NOT_OK;
    const char*   cptr = filename;
#ifndef CDI
    char*         temp_handle = NULL;
    unsigned int  loop = 0U;
#endif

    /* Validate input parameters */
    if ((handle != NULL) && (filename != NULL))
    {
        /* Check supplied filename is short enough */
        pathname_length = (uint32_t) (strlen(CMCF_CONFIG_DESTINATION_PATH) + strlen( filename ));
        if (pathname_length > MAX_CONFIG_FILENAME_LENGTH)
        {
            retval = SYSTEMCONFIG_STATUS_FILENAME_TOO_LONG;
            filename_error = true;
        }
        /* Check for illegal characters */
        while ((filename_error == false) && ( *cptr != 0 ))
        {
            if ((unsigned char)isValidFileCharacter( *cptr ) == (unsigned char) false)
            {
                retval = SYSTEMCONFIG_STATUS_FILENAME_INVALID;
                filename_error = true;
            }
            if (*cptr != '.')
            {
                filename_is_only_dots = false;
            }
            else
            {
                if ((*(cptr + 1)) == '/')
                {
                    filename_error = true;
                }
            }
            cptr++;
        }
        if ((filename_error == false) && (filename_is_only_dots == true))
        {
            retval = SYSTEMCONFIG_STATUS_FILENAME_INVALID;
            filename_error = true;
        }
        /* If all is OK build the full path and attempt to open it */
        if (filename_error == false)
        {
#ifndef CDI
            for(loop = 0U; loop < MAX_NUM_OF_CONFIG_FILES_SUPPORTED; ++loop)
            {
                if (systemconfig_handle_hdi[loop].arr_handle == NULL)
                {
#ifdef ENABLE_MHC_SUPPORT
                    if(strcmp(filename, "mhc.cfg") == 0)
                    {
                        temp_handle = g_mhc_config;
                    }
                    else
#endif
#ifdef ENABLE_MHSI_SUPPORT
                    if(strcmp(filename, "mhsi.cfg") == 0)
                    {
                        temp_handle = g_mhsi_config;
                    }
                    else
#endif
#ifdef ENABLE_MULTIPLE_USB_DONGLES_SUPPORT
                    if((strcmp(filename, "usb_dongle.cfg") == 0))
                    {
                        temp_handle = g_usb_dongle_config;
                    }
                    else
#endif /* ENABLE_MULTIPLE_USB_DONGLES_SUPPORT */
                    if ( (strcmp(filename, "systemstring.cfg") == 0) )
                    {
                        temp_handle = g_systemstring_config;
                    }
                    else
                    {
                        break;
                    }

                    systemconfig_handle_hdi[loop].arr_handle = temp_handle;
                    systemconfig_handle_hdi[loop].arr_idx = 0U;
                    fh = (int)loop;
                    break;
                 }
            }
            if(fh != -1)
            {
                *handle = (SYSTEMCONFIG_HANDLE)(&systemconfig_handle_hdi[loop]);
                retval = SYSTEMCONFIG_STATUS_OK;
            }
#else
            /* Build full filename and try to open it */
            (void)strcpy( pathname, CMCF_CONFIG_DESTINATION_PATH );
            (void)strcat( pathname, filename );
            fh = OPEN( pathname, O_RDONLY);
            if (fh != POSIX_ERROR)
            {
                *handle = (SYSTEMCONFIG_HANDLE)fh;
                retval = SYSTEMCONFIG_STATUS_OK;
            }
#endif
            else
            {
                retval = SYSTEMCONFIG_STATUS_OPEN_FAILED;
            }
        }
    }
    else
    {
        retval = SYSTEMCONFIG_STATUS_NULL_PASSED_TO_FUNCTION;
    }
    return retval;
}

/*===========================================================================*/
/**  @brief Allows clients within the system to close a config file.
  *
  *  @param[in] handle   Handle to the config file to be closed
  *
  *  @return             #SYSTEMCONFIG_STATUS_OK if request is successful,
  *                      #SYSTEMCONFIG_STATUS_CLOSE_FAILED if the close()
  *                      call fails. Use errno to diagnose.
  *
  *  @pre  The specified file must currently be open.
  *  @post If successful the config file has been closed.
  *
  *  @sa SYSTEMCONFIG_OpenFile
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMCONFIG_CloseFile(SYSTEMCONFIG_HANDLE handle)
{
#ifdef CDI
    int status;
    SYSTEM_STATUS retval = SYSTEMCONFIG_STATUS_NOT_OK;

    status = CLOSE((int) handle);
    if (status != POSIX_ERROR)
    {
        retval =  SYSTEMCONFIG_STATUS_OK;
    }
    else
    {
        retval =  SYSTEMCONFIG_STATUS_CLOSE_FAILED;
    }
#else
    SYSTEM_STATUS            retval = SYSTEMCONFIG_STATUS_NOT_OK;
    SYSTEMCONFIG_HANDLE_HDI* handle_hdi =(SYSTEMCONFIG_HANDLE_HDI *)handle;

    if(NULL != handle_hdi)
    {
        handle_hdi->arr_handle = NULL;
        handle_hdi->arr_idx = 0U;
        retval =  SYSTEMCONFIG_STATUS_OK;
    }

#endif
    return retval;
}

/*===========================================================================*/
/**  @brief Allows clients within the system to read a key value from a config
  *   file as an integer. This file must have previously been opened
  *   with #SYSTEMCONFIG_OpenFile.
  *
  *  @param[in] handle    The handle to the config file
  *  @param[in] section   The name of the section of the config file
  *  @param[in] keyword   The name of the keyword within the given
  *                       section of the config file
  *  @param[out] value    The integer value which corresponds to the
  *                       supplied section/keyword pair
  *
  *  @return              #SYSTEMCONFIG_STATUS_OK if request is successful,
  *                       #SYSTEMCONFIG_STATUS_KEY_TYPE_INVALID if the
  *                       parameter requested is not an integer
  *                       #SYSTEMCONFIG_STATUS_NULL_PASSED_TO_FUNCTION if
  *                       value, section or keyword are NULL.
  *                       #SYSTEMCONFIG_STATUS_SECTION_INVALID if the section
  *                       given was invalid.
  *                       #SYSTEMCONFIG_STATUS_KEYWORD_INVALID if the keyword
  *                       given was invalid.
  *                       #SYSTEMCONFIG_STATUS_LSEEK_FAILED if the lseek()
  *                       call fails. Use errno to diagnose;
  *                       #SYSTEMCONFIG_STATUS_READ_FAILED if the read()
  *                       call fails. Use errno to diagnose;
  *                       #SYSTEMCONFIG_STATUS_SECTION_NOT_FOUND if the
  *                       section requested does not exist
  *                       #SYSTEMCONFIG_STATUS_KEYWORD_NOT_FOUND if the
  *                       keyword requested does not exist in the section.
  *                       #SYSTEMCONFIG_STATUS_KEY_VALUE_INVALID is the
  *                       key is found in the section but its value does not
  *                       contain valid syntax for any parameter type.
  *                       #SYSTEMCONFIG_STATUS_NOT_OK on any other error.
  *
  *  @pre  The specified file must currently be open.
  *
  *  @sa SYSTEMCONFIG_OpenFile
  *  @sa SYSTEMCONFIG_CloseFile
  *  @sa SYSTEMCONFIG_GetStringValue
  *  @sa SYSTEMCONFIG_GetBooleanValue
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMCONFIG_GetIntegerValue( SYSTEMCONFIG_HANDLE handle,
                                            const char *section,
                                            const char *keyword,
                                            uint32_t *value)
{
    uint32_t value_size = sizeof( uint32_t );
    return (SYSCFG_PRIV_GetValue(   handle,
                                    section,
                                    keyword,
                                    (void*)value,
                                    &value_size,
                                    ITEM_TYPE_INTEGER));
}

/*===========================================================================*/
/**  @brief Allows clients within the system to read a key value from a config
  *   file as a boolean. This file must have previously been opened
  *   with #SYSTEMCONFIG_OpenFile.
  *
  *  @param[in] handle    The handle to the config file
  *  @param[in] section   The name of the section of the config file
  *  @param[in] keyword   The name of the keyword within the given
  *                       section of the config file
  *  @param[out] value    The boolean value which corresponds to the
  *                       supplied section/keyword pair
  *
   *  @return             #SYSTEMCONFIG_STATUS_OK if request is successful,
  *                       #SYSTEMCONFIG_STATUS_KEY_TYPE_INVALID if the
  *                       parameter requested is not a boolean
  *                       #SYSTEMCONFIG_STATUS_NULL_PASSED_TO_FUNCTION if
  *                       value, section or keyword are NULL.
  *                       #SYSTEMCONFIG_STATUS_SECTION_INVALID if the section
  *                       given was invalid.
  *                       #SYSTEMCONFIG_STATUS_KEYWORD_INVALID if the keyword
  *                       given was invalid.
  *                       #SYSTEMCONFIG_STATUS_LSEEK_FAILED if the lseek()
  *                       call fails. Use errno to diagnose;
  *                       #SYSTEMCONFIG_STATUS_READ_FAILED if the read()
  *                       call fails. Use errno to diagnose;
  *                       #SYSTEMCONFIG_STATUS_SECTION_NOT_FOUND if the
  *                       section requested does not exist
  *                       #SYSTEMCONFIG_STATUS_KEYWORD_NOT_FOUND if the
  *                       keyword requested does not exist in the section.
  *                       #SYSTEMCONFIG_STATUS_KEY_VALUE_INVALID is the
  *                       key is found in the section but its value does not
  *                       contain valid syntax for any parameter type.
  *                       #SYSTEMCONFIG_STATUS_NOT_OK on any other error.
  *
  *  @pre  The specified file must currently be open.
  *
  *  @sa SYSTEMCONFIG_OpenFile
  *  @sa SYSTEMCONFIG_CloseFile
  *  @sa SYSTEMCONFIG_GetStringValue
  *  @sa SYSTEMCONFIG_GetIntegerValue
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMCONFIG_GetBooleanValue( SYSTEMCONFIG_HANDLE handle,
                                            const char *section,
                                            const char *keyword,
                                            bool *value)
{
    uint32_t value_size = sizeof( bool );
    SYSTEM_STATUS status;
    status = SYSCFG_PRIV_GetValue(  handle,
                                    section,
                                    keyword,
                                    (void*)value,
                                    &value_size,
                                    ITEM_TYPE_BOOLEAN);
    return (status);
}



/*===========================================================================*/
/**  @brief Allows clients within the system to read key values from a config
  *   file as a string. This file must have previously been opened
  *   with #SYSTEMCONFIG_OpenFile.
  *
  *  @param[in] handle    The handle to the config file
  *  @param[in] section   The name of the section of the config file
  *  @param[in] keyword   The name of the keyword within the given
  *                       section of the config file
  *  @param[in,out] buffer_len
  *                       On input, the length of the supplied buffer.
  *                       On return, contains the actual length of the
  *                       string returned. No null terminator is appended.
  *  @param[out] buffer   The buffer to contain the string which corresponds to
  *                       the supplied section/keyword pair.
  *
  *  @return              #SYSTEMCONFIG_STATUS_OK if request is successful,
  *                       #SYSTEMCONFIG_STATUS_KEY_TYPE_INVALID if the
  *                       parameter requested is not a string.
  *                       #SYSTEMCONFIG_STATUS_NULL_PASSED_TO_FUNCTION if
  *                       value, section or keyword are NULL.
  *                       #SYSTEMCONFIG_STATUS_SECTION_INVALID if the section
  *                       given was invalid.
  *                       #SYSTEMCONFIG_STATUS_KEYWORD_INVALID if the keyword
  *                       given was invalid.
  *                       #SYSTEMCONFIG_STATUS_LSEEK_FAILED if the lseek()
  *                       call fails. Use errno to diagnose;
  *                       #SYSTEMCONFIG_STATUS_READ_FAILED if the read()
  *                       call fails. Use errno to diagnose;
  *                       #SYSTEMCONFIG_STATUS_SECTION_NOT_FOUND if the
  *                       section requested does not exist
  *                       #SYSTEMCONFIG_STATUS_KEYWORD_NOT_FOUND if the
  *                       keyword requested does not exist in the section.
  *                       #SYSTEMCONFIG_STATUS_KEY_VALUE_INVALID is the
  *                       key is found in the section but its value does not
  *                       contain valid syntax for any parameter type.
  *                       #SYSTEMCONFIG_STATUS_NOT_OK on any other error.
  *
  *  @pre  The specified file must currently be open.
  *
  *  @sa SYSTEMCONFIG_OpenFile
  *  @sa SYSTEMCONFIG_CloseFile
  *  @sa SYSTEMCONFIG_GetIntegerValue
  *  @sa SYSTEMCONFIG_GetBooleanValue
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMCONFIG_GetStringValue(  SYSTEMCONFIG_HANDLE handle,
                                            const char *section,
                                            const char *keyword,
                                            uint32_t *buffer_len,
                                            char *buffer)
{
    return (SYSCFG_PRIV_GetValue(   handle,
                                    section,
                                    keyword,
                                    (void*)buffer,
                                    buffer_len,
                                    ITEM_TYPE_STRING));
}

/*===========================================================================*/
/**  @brief Allows clients within the system to access a pointer that
  *         contains a string representation of a particular SYSTEM_STATUS
  *         returned from the SYSTEMCONFIG calls
  *
  *  @param[in] status    The SYSTEM_STATUS returned from a SYSTEMCONFIG call
  *
  *  @return              A pointer to a character string containing the
  *                       text representation of the given SYSTEM_STATUS
  *
  *  @sa SYSTEMCONFIG_OpenFile
  *  @sa SYSTEMCONFIG_CloseFile
  *  @sa SYSTEMCONFIG_GetIntegerValue
  *  @sa SYSTEMCONFIG_GetBooleanValue
  *  @sa SYSTEMCONFIG_GetStringValue
  */
/*===========================================================================*/
const char* SYSTEMCONFIG_GetStatusString(SYSTEM_STATUS status)
{
    uint32_t idx;

    for(idx = 0U; idx < (f_SYSCFG_error_table_size - 1U); idx++)
    {
        if (f_SYSCFG_error_table[ idx ].status == status)
        {
            break;
        }
    }
    return (f_SYSCFG_error_table[ idx ].string);
}
#if 0
void test_sfm()
{
    SYSTEMCONFIG_HANDLE file_handle;
    uint32_t value = 0;
    char short_buffer[20];
    uint32_t buffer_length = 20;
    SYSTEM_STATUS status;

    printf("test_sfm entered mhc_cfg %p\n", g_mhc_cfg);

    status = SYSTEMCONFIG_OpenFile("mhc.cfg", &file_handle);
    printf("test_sfm SYSTEMCONFIG_OpenFile ox%X \n", status);

    status = SYSTEMCONFIG_GetIntegerValue( file_handle,
                                  "MHC_GENERAL",
                                  "MHC_MAX_MODULE",
                                            &value);
    printf("test_sfm SYSTEMCONFIG_GetIntegerValue ox%X \n", status);

    printf("test_sfm integer value %d \n", value);

    status = SYSTEMCONFIG_GetStringValue(file_handle,
                                "MHC_UTIL_MEMPOOL",
                                "MHC_MEM_POOL_NAME",
                                &buffer_length,
                                short_buffer);
    printf("test_sfm SYSTEMCONFIG_GetStringValue ox%X \n", status);

    printf("test_sfm string %s \n", short_buffer);
    status = SYSTEMCONFIG_CloseFile(file_handle);
    printf("test_sfm SYSTEMCONFIG_CloseFile ox%X \n", status);

}
#endif

