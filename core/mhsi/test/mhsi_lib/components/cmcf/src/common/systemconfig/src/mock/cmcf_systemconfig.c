
#include "systemconfig.h"
#include "systemconfig_private.h"

typedef struct _SYSTEMCONFIG_LIST
{
    char* keyword;
    unsigned int* value;
}SYSTEMCONFIG_LIST;


#include "mhc.h"
#include "mhsi.h"

#define MAX_NUM_OF_CONFIG_FILES_SUPPORTED 5U
static SYSTEMCONFIG_HANDLE_HDI systemconfig_handle_hdi[MAX_NUM_OF_CONFIG_FILES_SUPPORTED];

static SYSTEM_STATUS SYSCFG_GetValue( SYSTEMCONFIG_HANDLE handle,
                                    const char *section,
                                    const char *keyword,
                                    void *value,
                                    uint32_t *value_size,
                                    SYSTEMCONFIG_ITEM_TYPE type);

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
SYSTEM_STATUS SYSTEMCONFIG_OpenFile( const char *filename,
                                    SYSTEMCONFIG_HANDLE *handle)
{
    unsigned int  loop = 0U;
    char*         temp_handle = NULL;
    SYSTEM_STATUS retval = SYSTEMCONFIG_STATUS_NOT_OK;

    if ((handle != NULL) && (filename != NULL))
    {
        for(loop = 0U; loop < MAX_NUM_OF_CONFIG_FILES_SUPPORTED; ++loop)
        {
            if (systemconfig_handle_hdi[loop].arr_handle == NULL)
            {
                if(strcmp(filename, "mhc.cfg") == 0)
                {
                    temp_handle = ( char* ) g_mhc_config;
                }
                else if(strcmp(filename, "mhsi.cfg") == 0)
                {
                    temp_handle = ( char* ) g_mhsi_config;
                }
                else
                {
                    break;
                }

                systemconfig_handle_hdi[loop].arr_handle    = temp_handle;
                systemconfig_handle_hdi[loop].arr_idx       = 0U;
                *handle = (SYSTEMCONFIG_HANDLE) &systemconfig_handle_hdi[loop];
                retval = SYSTEMCONFIG_STATUS_OK;
                break;
             }
        }
     }

     return ( retval );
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
    SYSTEM_STATUS            retval = SYSTEMCONFIG_STATUS_NOT_OK;
    SYSTEMCONFIG_HANDLE_HDI* handle_syscfg =(SYSTEMCONFIG_HANDLE_HDI *)handle;

    if(NULL != handle_syscfg)
    {
        handle_syscfg->arr_handle = NULL;
        handle_syscfg->arr_idx = 0U;
        retval =  SYSTEMCONFIG_STATUS_OK;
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

    status = SYSCFG_GetValue(  handle,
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
    return (SYSCFG_GetValue( handle,
                             section,
                             keyword,
                             (void*)buffer,
                             buffer_len,
                             ITEM_TYPE_STRING));
}

/*===========================================================================*/
/**  @brief Gets the specified item from an open config file given its file
  *  handle. The function first checks that the supplied section name and
  *  keyword name contain only valid characters. It then reads and parses the
  *  file in order to find the given section/keyword and, if successful, the
  *  value of the item is extracted. From the nature of the characters in the
  *  value, the type of the value is determined and compared with the expected
  *  type. An error is returned if these do not match.
  *
  *  @param[in]  handle         The handle to the config file.
  *  @param[in]  *section       The name of the section within the config file.
  *  @param[in]  *keyword       The name of the keyword within the given
  *                             section of the config file.
  *  @param[out] *value         The value which corresponds to the supplied
  *                             section/keyword pair.
  *  @param[out] *value_size    The size in bytes of the value.
  *  @param[in]  type           The type of the item to be read.
  *
  *  @pre       The file whose handle is supplied must currently be open.
  *
  *  @return    #SYSTEMCONFIG_STATUS_OK if request is successful.
  *  @return    #SYSTEMCONFIG_STATUS_KEY_TYPE_INVALID if the value retreived is
  *             not of the type requested.
  *  @return    #SYSTEMCONFIG_STATUS_NULL_PASSED_TO_FUNCTION if section,
  *             keyword, value or value_size are NULL.
  *  @return    #SYSTEMCONFIG_STATUS_SECTION_INVALID if the section name given
  *             was invalid.
  *  @return    #SYSTEMCONFIG_STATUS_KEYWORD_INVALID if the keyword name given
  *             was invalid.
  *  @return    #SYSTEMCONFIG_STATUS_LSEEK_FAILED if the lseek() call fails.
  *             Use errno to diagnose.
  *  @return    #SYSTEMCONFIG_STATUS_READ_FAILED if the read() call fails.
  *             Use errno to diagnose.
  *  @return    #SYSTEMCONFIG_STATUS_SECTION_NOT_FOUND if the section requested
  *             does not exist.
  *  @return    #SYSTEMCONFIG_STATUS_KEYWORD_NOT_FOUND if the keyword requested
  *             does not exist in the section.
  *  @return    #SYSTEMCONFIG_STATUS_KEY_VALUE_INVALID if the key is found in
  *             the section but its value does not contain valid syntax for any
  *             parameter type.
  *  @return    #SYSTEMCONFIG_STATUS_NOT_OK on any other error.
  */

static SYSTEM_STATUS SYSCFG_GetValue( SYSTEMCONFIG_HANDLE handle,
                                    const char *section,
                                    const char *keyword,
                                    void *value,
                                    uint32_t *value_size,
                                    SYSTEMCONFIG_ITEM_TYPE type)
{
    SYSTEM_STATUS           retval    = SYSTEMCONFIG_STATUS_NOT_OK;
    SYSTEMCONFIG_HANDLE_HDI *system_config_handle;
    SYSTEMCONFIG_LIST       *system_cfg_list;
    unsigned int            index;
    do
    {
        if ((NULL == value) ||
            (NULL == section) ||
            (NULL == keyword) ||
            (NULL == value_size)
            ||(NULL == handle))
        {
            retval = SYSTEMCONFIG_STATUS_NULL_PASSED_TO_FUNCTION;
            break;
        }

        system_config_handle = ( SYSTEMCONFIG_HANDLE_HDI * ) handle;

        if ( NULL != system_config_handle )
        {
            retval = SYSTEMCONFIG_STATUS_NULL_PASSED_TO_FUNCTION;
            break;
        }

        system_cfg_list = ( SYSTEMCONFIG_LIST *)
                            ( system_config_handle ->arr_handle );

        if ( NULL != system_cfg_list )
        {
            retval = SYSTEMCONFIG_STATUS_NULL_PASSED_TO_FUNCTION;
            break;
        }

        index = 0;
        retval = SYSTEMCONFIG_STATUS_NOT_OK;

        while( strcmp(system_cfg_list[index] .keyword,"NULL") )
        {
            if ( !strcmp(system_cfg_list[index] .keyword,keyword ) )
            {
                retval = SYSTEMCONFIG_STATUS_OK;
                break;
            }
            index++;
        }

        if ( SYSTEMCONFIG_STATUS_OK != retval )
        {
            if( ITEM_TYPE_STRING == type )
            {
                strcpy(value, system_cfg_list[index] .value);
                *value_size = strlen(value);
            }
            else if ( ITEM_TYPE_BOOLEAN == type )
            {
                *value = system_cfg_list[index] .value;
                *value_size = sizeof(bool);
            }
            else if ( ITEM_TYPE_STRING == type )
            {
                *value = system_cfg_list[index] .value;
                *value_size = sizeof(uint32_t);
            }
        }

    }while( false );

    return retval;
}
