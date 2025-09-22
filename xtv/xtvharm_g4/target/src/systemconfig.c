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
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include "systemconfig_private.h"
#include "systemconfig.h"
#include "xstd.h"
#include <arpa/inet.h>

#define ONE     1
/*===========================================================================*/
/**  @brief useful macros for parsing strings
  */
/*===========================================================================*/
#define isValidFileCharacter(C) (isValidNameCharacter((C)) || ((C) == '.') || ((C) == '/'))
#define BINARY_FILENAME "bsysconfig.bin"

/* Base location for files */
static const char *f_SYSCFG_root_path = "/NDS/config/";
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
    {   SYSTEMCONFIG_STATUS_TELL_FAILED,                "SYSTEMCONFIG TELL_FAILED"               },
    {   0U,                                             "SYSTEMCONFIG status out of range"       }
};

static const uint32_t f_SYSCFG_error_table_size = sizeof(f_SYSCFG_error_table) / sizeof(ERROR_TABLE_RECORD);
/*===========================================================================*/
/**  @brief Changes a 4 byte string to its equivalent u32
  *
  *  @param[in] char* optr  string
  *
  *  @return             u32 integer
  *
  */
/*===========================================================================*/

static uint32_t get_int32_for_byte_array(const uint8_t* optr);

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
    char pathname[ MAX_CONFIG_PATHNAME_LENGTH + 1U ];
    uint32_t pathname_length;
    bool filename_error = false; /* Assume this until proven otherwise */
    bool filename_is_only_dots = true; /* Assume this until proven otherwise */
    FILE* fh;
    SYSTEM_STATUS retval = SYSTEMCONFIG_STATUS_NOT_OK;
    const char *cptr = filename;

    /* Validate input parameters */
    if ((handle != NULL) && (filename != NULL))
    {
        /* Check supplied filename is short enough */
        pathname_length = (uint32_t) (strlen( f_SYSCFG_root_path ) + strlen( filename ));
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
            uint32_t TOC_size=0U;
            uint32_t TOC_start=0U;
            uint32_t TOC_end=0U;
            uint8_t filename_length=0U;
            char TOC_filename[256];
            int32_t file_offset=0;
            bool file_found = false;
            uint8_t optr[8]={0U,0U,0U,0U,0U,0U,0U,0U};
            /* Build full filename and try to open it */
            (void)strcpy( pathname, f_SYSCFG_root_path );
            (void)strcat( pathname, BINARY_FILENAME);

            fh = OPEN( pathname, "rb" );
            if(NULL == fh)
            {
                retval = SYSTEMCONFIG_STATUS_OPEN_FAILED;
            }
            else
            {
               retval = SYSTEMCONFIG_STATUS_OK;
               *handle = fh;
               TOC_start=0U;
               memset((void *)optr, 0,(size_t)8);
               if(READ((void*)optr, sizeof(TOC_size), (size_t)ONE,fh) <= 0)/*Reading TOC_size*/
               {
                   retval = SYSTEMCONFIG_STATUS_READ_FAILED;
               }
               else
               {
                   uint32_t current_position=0U;
                   TOC_size=get_int32_for_byte_array(optr);
                   TOC_end=TOC_start + TOC_size;
                   current_position=(uint32_t)(TOC_start+sizeof(TOC_size));
                   while(((!file_found) && (current_position < TOC_end)) && (retval == SYSTEMCONFIG_STATUS_OK) )
                   {
                        if(READ((char*)&filename_length, sizeof(filename_length), (size_t)ONE,fh) <= 0)
                        {
                            retval = SYSTEMCONFIG_STATUS_READ_FAILED;
                        }
                        else
                        {
                            current_position+=sizeof(filename_length);
                            /*Read file name */
                            if(READ((char*)TOC_filename, (size_t)filename_length, (size_t)ONE,fh) <= 0)
                            {
                                retval = SYSTEMCONFIG_STATUS_READ_FAILED;
                            }
                            else
                            {
                                current_position+=filename_length;
                                TOC_filename[filename_length]='\0';
                                if(0 == strncmp(TOC_filename, filename, (size_t)filename_length))
                                {
                                    memset((void *)optr, 0,(size_t)8);
                                    if(READ((void*)optr, sizeof(file_offset), (size_t)ONE,fh)>0)/* Reading file_offset */
                                    {
                                        current_position+=sizeof(file_offset);
                                        file_offset=(int32_t)get_int32_for_byte_array(optr);
                                        (void)LSEEK(fh, file_offset, SEEK_SET);
                                        file_found=true;
                                        retval = SYSTEMCONFIG_STATUS_OK;
                                    }
                                    else
                                    {
                                        retval = SYSTEMCONFIG_STATUS_READ_FAILED;
                                    }
                                }
                                else
                                {
                                    if( (current_position+ sizeof(file_offset)) <TOC_end)
                                    {
                                        (void)LSEEK(fh, (int32_t)sizeof(file_offset),SEEK_CUR);
                                    }
                                    else
                                    {
                                        retval = SYSTEMCONFIG_STATUS_OPEN_FAILED;
                                    }
                                }
                            }
                        }
                   }
                   if(!file_found)
                   {
                       *handle=NULL;
                        retval = SYSTEMCONFIG_STATUS_OPEN_FAILED;
                   }
               }
               if(SYSTEMCONFIG_STATUS_OK != retval)
               {
                   if( CLOSE(fh)<0 )
                   {
                       retval = SYSTEMCONFIG_STATUS_CLOSE_FAILED;
                   }
               }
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
    int status;
    SYSTEM_STATUS retval = SYSTEMCONFIG_STATUS_NOT_OK;

    status = CLOSE(handle);
    if (status != POSIX_ERROR)
    {
        retval =  SYSTEMCONFIG_STATUS_OK;
    }
    else
    {
        retval =  SYSTEMCONFIG_STATUS_CLOSE_FAILED;
    }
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
// SYSTEM_STATUS SYSTEMCONFIG_GetIntegerValue( SYSTEMCONFIG_HANDLE handle,
                                            // const char *section,
                                            // const char *keyword,
                                            // uint32_t *value)
// {
    // xuint64_t value64;
    // uint32_t top;
    // uint32_t value_size = sizeof( xuint64_t );
    // SYSTEM_STATUS status;

    // if (value == NULL)
    // {
        // status = SYSTEMCONFIG_STATUS_NULL_PASSED_TO_FUNCTION;
    // }
    // else
    // {

        // status = SYSCFG_PRIV_GetValue(  handle,
                                        // section,
                                        // keyword,
                                        // (void*)&value64,
                                        // &value_size,
                                        // ITEM_TYPE_INTEGER);

        // if (SYSTEM_STATUS_IS_OK(status))
        // {
            // top = xuint64_t_high(&value64);
            // if (top == 0U)
            // {
                // /* Easy - straight 32 bit positive integer */
                // *value = xuint64_t_low(&value64);
            // }
            // else if (top == 0xFFFFFFFF)
            // {
                // /* Negative number, may fit in uint32_t? */
                // uint32_t low = xuint64_t_low(&value64);
                // if ((low & 0x80000000) == 0x80000000)
                // {
                    // /* Will fit - All is well */
                    // *value = low;
                // }
                // else
                // {
                    // /* Not going to fit in uint32_t */
                    // status = SYSTEMCONFIG_STATUS_NOT_OK;
                // }
            // }
            // else
            // {
                // /* Won't fit in uint32_t */
                // status = SYSTEMCONFIG_STATUS_NOT_OK;
            // }
        // }
    // }
    // return status;
// }

SYSTEM_STATUS SYSTEMCONFIG_GetInt64Value( SYSTEMCONFIG_HANDLE handle,
                                          const char *section,
                                          const char *keyword,
                                          xuint64_t *value)
{
    uint32_t value_size = sizeof( xuint64_t );

    return SYSCFG_PRIV_GetValue(  handle,
                                  section,
                                  keyword,
                                  (void*)value,
                                  &value_size,
                                  ITEM_TYPE_INTEGER);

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
/*===========================================================================*/
/**  @brief Changes a 4 byte string to its equivalent u32
  *
  *  @param[in] char* optr  string
  *
  *  @return             u32 integer
  *
  */
/*===========================================================================*/

static uint32_t get_int32_for_byte_array(const uint8_t* optr)
{
    return (uint32_t)(((uint32_t)(*(optr))<<24) + ((uint32_t)(*(optr+1))<<16)+ ((uint32_t)(*(optr+2))<<8)+ ((uint32_t)(*(optr+3))));
}


