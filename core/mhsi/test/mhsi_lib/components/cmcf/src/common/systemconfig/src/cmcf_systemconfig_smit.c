
#include "systemconfig.h"
#include "systemconfig_private.h"

typedef struct _SYSTEMCONFIG_LIST
{
    char* keyword;
    unsigned int* value;
}SYSTEMCONFIG_LIST;


#include "mhc_smit.h"
#include "mhsi_smit.h"

#define MAX_NUM_OF_CONFIG_FILES_SUPPORTED 5U

static SYSTEMCONFIG_HANDLE_HDI
                    systemconfig_handle_hdi[MAX_NUM_OF_CONFIG_FILES_SUPPORTED];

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

/*===========================================================================*/
/**  @brief Allows clients within the system to open a config file for
  *   future access.
  *
  *  @param[in] filename   The name of the file to be opened, relative to the
  *                        default path
  *  @param[out] handle    Returned handle to the opened config file
  *
  *  @return               #SYSTEMCONFIG_STATUS_OK if request is successful,
  *                        #SYSTEMCONFIG_STATUS_NOT_OK on any other error.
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
                    temp_handle = ( char* ) &g_mhc_config[0];
                }
                else if(strcmp(filename, "mhsi.cfg") == 0)
                {
                    temp_handle = ( char* ) &g_mhsi_config[0];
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
  *                      #SYSTEMCONFIG_STATUS_NOT_OK if the close()
  *                      call fails. Use errno to diagnose.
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
  *                       #SYSTEMCONFIG_STATUS_NULL_PASSED_TO_FUNCTION if
  *                       value, section or keyword are NULL.
  *                       #SYSTEMCONFIG_STATUS_NOT_OK on any other error.
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMCONFIG_GetIntegerValue( SYSTEMCONFIG_HANDLE handle,
                                            const char *section,
                                            const char *keyword,
                                            uint32_t *value)
{
    uint32_t value_size = sizeof( uint32_t );
    return (SYSCFG_GetValue( handle,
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
  *  @return              #SYSTEMCONFIG_STATUS_OK if request is successful,
  *                       #SYSTEMCONFIG_STATUS_NULL_PASSED_TO_FUNCTION if
  *                       value, section or keyword are NULL.
  *                       #SYSTEMCONFIG_STATUS_NOT_OK on any other error.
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
  *  @return              #SYSTEMCONFIG_STATUS_OK if request is successful,
  *                       #SYSTEMCONFIG_STATUS_NULL_PASSED_TO_FUNCTION if
  *                       value, section or keyword are NULL.
  *                       #SYSTEMCONFIG_STATUS_NOT_OK on any other error.
  *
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
  *  @return              #SYSTEMCONFIG_STATUS_OK if request is successful,
  *                       #SYSTEMCONFIG_STATUS_NULL_PASSED_TO_FUNCTION if
  *                       value, section or keyword are NULL.
  *                       #SYSTEMCONFIG_STATUS_NOT_OK on any other error.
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
    uint32_t                *int_val;
    bool                    *bool_val;

    DIAG_DECLARE_FUNCTION(("SYSCFG_GetValue"));

    do
    {
        if ((NULL == value) ||
            (NULL == section) ||
            (NULL == keyword) ||
            (NULL == value_size)||
            (NULL == handle))
        {

            retval = SYSTEMCONFIG_STATUS_NULL_PASSED_TO_FUNCTION;
            break;
        }

        system_config_handle = ( SYSTEMCONFIG_HANDLE_HDI * ) handle;

        if ( NULL == system_config_handle )
        {

            retval = SYSTEMCONFIG_STATUS_NULL_PASSED_TO_FUNCTION;
            break;
        }

        system_cfg_list = ( SYSTEMCONFIG_LIST *)
                            ( system_config_handle ->arr_handle );

        if ( NULL == system_cfg_list )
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

        if ( SYSTEMCONFIG_STATUS_OK == retval )
        {
            if( ITEM_TYPE_STRING == type )
            {
                strcpy((unsigned char *)value, system_cfg_list[index] .value);
                *value_size = strlen(value);
            }
            else if ( ITEM_TYPE_BOOLEAN == type )
            {
                bool_val = (bool *) value;
                *bool_val = system_cfg_list[index] .value;
                *value_size = sizeof(bool);
            }
            else if ( ITEM_TYPE_INTEGER == type )
            {
                int_val = (uint32_t *) value;
                *int_val = system_cfg_list[index] .value;
                *value_size = sizeof(uint32_t);
            }
        }
        else
        {
        }

    }while( false );

    return retval;
}
