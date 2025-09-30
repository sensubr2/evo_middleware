/*****************************************************************************
*  Copyright (c) 2012  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      : Companion Device
*  Task/Module Name  : Tuner Container
*  File Name         : ums_dm_plugin_common_utils.c
*  Author            : Abhijit Pal
*  Originated        :
*
*  Description       : This containes the definitions of the functions common for all plugins
*                      to allocate and free search and sort filters and list handle
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#include <ctype.h>
#include "type.h"
#include "apitype.h"
#include "upnp_mgr.h"
#include "ums_common.h"
#include "ums_dm_plugin_common_utils.h"
#include "coredbg.h"

/*This is the maximum number of search filters for all the plugins combined
  This needs to be increased based on simultaneous searches on the registered containers*/
#define MAX_NUM_OF_SEARCH_FILTERS   (5)
#define MAX_NUM_OF_SORT_ORDERS      (5)
#define MAX_NUM_OF_LIST_HANDLES     (5)

/*Maximum length of the boolean string. Considered based on the string "false"*/
#define MAX_BOOLEAN_STRING_LENGTH   (6)

/*Pool of search filters*/
static PLUGIN_RESOURCE_DATA f_search_filter_pool[MAX_NUM_OF_SEARCH_FILTERS];
/*Pool of sort order handles*/
static PLUGIN_RESOURCE_DATA f_sort_order_pool[MAX_NUM_OF_SORT_ORDERS];
/*Pool of list handles*/
static PLUGIN_RESOURCE_DATA f_list_handle_pool[MAX_NUM_OF_LIST_HANDLES];

/*******************************************************************************
 *  Function Name : GetResDataStructByType
 *  Description   : Returns the resource pool and number of resource units based
 *                  on the resource type
 *
 *  Parameters    : [in] res_type => The type of the resource
 *                  [out]num_of_resource => Max number of resource units for the
 *                                          specifed resource
 *  Changes       :
 *  Returns       : Valid Resource data else NULL
 ******************************************************************************/
static PLUGIN_RESOURCE_DATA *GetResDataStructByType(PLUGIN_RESOURCE_TYPE res_type,UBYTE *num_of_resource)
{
    PLUGIN_RESOURCE_DATA *res_data = NULL;
    switch(res_type)
    {
        case TYPE_SEARCH_FILTER:
        {
            res_data = f_search_filter_pool;
            *num_of_resource = MAX_NUM_OF_SEARCH_FILTERS;
            break;
        }
        case TYPE_SORT_ORDER:
        {
            res_data = f_sort_order_pool;
            *num_of_resource = MAX_NUM_OF_SORT_ORDERS;
            break;
        }
        case TYPE_LIST_HANDLE:
        {
            res_data = f_list_handle_pool;
            *num_of_resource = MAX_NUM_OF_LIST_HANDLES;
            break;
        }
        default:
            break;
    }
    return res_data;
}

/*******************************************************************************
 *  Function Name : PluginGetResource
 *  Description   : Acquire a resource handle based on the resource type
 *
 *  Parameters    : [in] res_type => Resource type
 *                  [out]resource => The handle to the resource data
 *  Changes       :
 *  Returns       : OK => Success,
 *                  NOT_OK  => Failure
 ******************************************************************************/
STATUS PluginGetResource(PLUGIN_RESOURCE_TYPE res_type,PLUGIN_RESOURCE_DATA **resource)
{
    STATUS status = NOT_OK;
    UBYTE res_index = 0;
    UBYTE max_num_of_res = 0;
    PLUGIN_RESOURCE_DATA *res_array = NULL;

    res_array = GetResDataStructByType(res_type,&max_num_of_res);

    if(res_array != NULL)
    {
        for(;res_index < max_num_of_res;res_index++)
        {
            if(res_array[res_index].in_use == FALSE)
            {
                res_array[res_index].in_use = TRUE;
                *resource = res_array + res_index;
                status = OK;
                break;
            }
        }
    }
    return status;
}


/*******************************************************************************
 *  Function Name : PluginFreeResource
 *  Description   : Free a resource handle based on the resource type
 *
 *  Parameters    : [in]res_type => Resource type
 *                  [in]resource_to_free => The handle to the resource data which
 *                                          needs to be freed
 *  Changes       :
 *  Returns       : OK => Success,
 *                  NOT_OK  => Failure
 ******************************************************************************/
STATUS PluginFreeResource(PLUGIN_RESOURCE_TYPE res_type,PLUGIN_RESOURCE_DATA *resource_to_free)
{
    STATUS status = NOT_OK;

    status = ValidatePluginResource(res_type,resource_to_free);
    if(status == OK)
    {
        if(resource_to_free->data != NULL)
        {
            UPNP_MGR_MemoryFree(resource_to_free->data);
            resource_to_free->data = NULL;
        }
        resource_to_free->in_use = FALSE;
    }
    return status;
}

/*******************************************************************************
 *  Function Name : ValidatePluginResource
 *  Description   : Validates a resource handle based on the resource type
 *
 *  Parameters    : [in]res_type => Resource type
 *                  [in]resource => The handle to the resource data which
 *                                  needs to be validated
 *  Changes       :
 *  Returns       : OK => Valid,
 *                  NOT_OK  => Invalid
 ******************************************************************************/
STATUS ValidatePluginResource(PLUGIN_RESOURCE_TYPE res_type,PLUGIN_RESOURCE_DATA *resource)
{
    STATUS status = NOT_OK;
    UBYTE res_index = 0;
    UBYTE max_num_of_res = 0;
    PLUGIN_RESOURCE_DATA *res_array = NULL;

    res_array = GetResDataStructByType(res_type,&max_num_of_res);

    for(;res_index < max_num_of_res;res_index++)
    {
        if(resource == (res_array + res_index))
        {
            status = OK;
            break;
        }
    }
    return status;
}

 /*******************************************************************************
 *  Function Name : AsciiHexToNibble
 *  Description   : Converts an ASCII hex character to the corresponding nibble.
 *                  Only hex characters are supported. Therefore the input character
 *                  must belong to the following set: ‘0’, ‘1’, ‘2’, ‘3’, ‘4’, ‘5’,
 *                  ‘6’, ‘7’, ‘8’, ‘9’, ‘A’,‘B’, ‘C’, ‘D’, ‘E’, ‘F’.
 *
 *  Parameters    : [in] value - character to convert.
 *                  [out] nibble - storage for the nibble (nibble will be stored in
 *                                   least significant 4 bits).
 *  Changes       :
 *  Returns       : OK upon successful completion else NOT_OK
 ******************************************************************************/
static STATUS AsciiHexToNibble(UBYTE value, UBYTE *nibble)
{
    STATUS status = OK;

    if ((value >= (UBYTE)'0') && (value <= (UBYTE)'9'))
    {
        *nibble = (value - (UBYTE)'0');
    }
    else if ((toupper(value) >= (UBYTE)'A') && (toupper(value) <= (UBYTE)'F'))
    {
        *nibble = ((toupper(value) - (UBYTE)'A') + 10u) ;
    }
    else
    {
        UMS_DM_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                             "AsciiHexToNibble",
                                             "Failed to convert character to nibble %u", value));
        status = NOT_OK;
    }

    return status;
}

 /*******************************************************************************
 *  Function Name : AsciiHexCharsToByte
 *  Description   : Converts hex values to byte
 *
 *  Parameters    : [in]left_value => a character that will be converted to
 *                                      the most significant nibble
 *                  [in]right_value => a character that will be converted to
 *                                      the least significant nibble
 *                  [out] byte - storage for the assembled byte
 *  Changes       :
 *  Returns       : OK => Valid,
 *                  NOT_OK  => Invalid
 ******************************************************************************/
static STATUS AsciiHexCharsToByte(UBYTE left_value,
                                         UBYTE right_value,
                                         UBYTE *byte)
{
    STATUS status = OK;
    uint8_t nibble;

    status = AsciiHexToNibble(left_value, &nibble);
    if (status == OK)
    {
        *byte = ((UBYTE)(nibble << 4u)) & 0xF0u;

        status = AsciiHexToNibble(right_value, &nibble);
        if (status == OK)
        {
            *byte |= (nibble & 0x0Fu);
        }
    }

    return status;
}

/*******************************************************************************
 *  Function Name : ParseHexString
 *  Description   : Parses input hex string to byte array
 *
 *  Parameters    : [in]hex_string => input hex string
 *                  [out]**data  => output byte array
 *                  [in] *data_len => length of output array
 *  Changes       :
 *  Returns       : OK => Valid,
 *                  NOT_OK  => Invalid
 ******************************************************************************/
STATUS ParseHexString(UBYTE *hex_string, UBYTE **data, ULONG *data_len)
{
    STATUS status = OK;
    ULONG i, j = 0u;
    ULONG hex_string_len = 0;
    UBYTE *buffer = NULL;
    ULONG buffer_length = 0;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                                         "UMS_parseHexString",
                                         "Entered"));

    if ((hex_string == NULL) || (data == NULL) || (data_len == NULL))
    {
        UMS_DM_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                             "Invalid parameter: NULL input data",
                                             "Invalid parameter: NULL input data"));
        status = NOT_OK;
    }
    else
    {
        hex_string_len = (ULONG)strlen((const char *)hex_string);

        if (hex_string_len == 0u)
        {
            UMS_DM_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                             "Invalid parameter: empty input string",
                                             "Invalid parameter: empty input string"));
            status = NOT_OK;
        }
        else if ((hex_string_len % 2u) != 0u)
        {
            UMS_DM_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                             "Invalid parameter: incorrect length of input string",
                                             "Invalid parameter: incorrect length of input string"));
            status = NOT_OK;
        }
        else
        {
            buffer_length = hex_string_len / 2u;

            buffer = UPNP_MGR_MemoryAllocate((size_t)buffer_length);
            if (buffer == NULL)
            {
                UMS_DM_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                             "Invalid parameter: incorrect length of input string",
                                             "Invalid parameter: incorrect length of input string"));
                buffer_length = 0u;
                status = NOT_OK;
            }
            else
            {
                for (i = 0u; i < buffer_length; i++,j+= 2u)
                {
                    if (AsciiHexCharsToByte(hex_string[j], hex_string[j+1u],
                            &(buffer[i])) != OK)
                    {
                        UMS_DM_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                                             "Failed to assemble a byte",
                                                             "Failed to assemble a byte"));
                        (void)UPNP_MGR_MemoryFree(buffer);
                        status = NOT_OK;
                        break;
                    }
                }
            }

            if (status == OK)
            {
                *data = buffer;
                *data_len = buffer_length;
            }
        }
    }

    return status;
}

/**************************************************************************************
 *  Function Name : ValidateUPNPBooleanString
 *  Description   : The function validates the input boolean string and returns the
 *                  corresponding value.
 *  Parameters    : [in]  *boolean_string : boolean string to be validated
 *                  [out] *value : For "1", "yes" and "true" input, it will be set to TRUE
 *                                 For "0", "no" and "false" input, it will be set to FALSE
 *
 *  Changes       : None
 *  Returns       : OK on successful validation of input
 *                  NOT_OK if input paramter is incorrect or input string is unexpected
 ***************************************************************************************/
STATUS ValidateUPNPBooleanString(char *boolean_string, BOOLEAN *value)
{
    STATUS status = NOT_OK;
    UBYTE bool_str[MAX_BOOLEAN_STRING_LENGTH]={0};
    UBYTE string_idx = 0;
    UBYTE boolean_string_len = 0;

    if ((boolean_string != NULL) && (value != NULL))
    {
        UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ValidateUPNPBooleanString", \
                       "Input boolean string = %s ",boolean_string));

        boolean_string_len = strlen(boolean_string);

        if (boolean_string_len < MAX_BOOLEAN_STRING_LENGTH)
        {
            for(string_idx = 0; string_idx < boolean_string_len ; string_idx++)
            {
                bool_str[string_idx] = (char)tolower(boolean_string[string_idx]);
            }

            if ((0 == strcmp((const char *)bool_str,"0"))
             || (0 == strcmp((const char *)bool_str,"no"))
             || (0 == strcmp((const char *)bool_str,"false")))
            {
                *value = FALSE;
                status = OK;
            }
            else if ((0 == strcmp((const char *)bool_str,"1"))
                  || (0 == strcmp((const char *)bool_str,"yes"))
                  || (0 == strcmp((const char *)bool_str,"true")))
            {
                *value = TRUE;
                status = OK;
            }
        }
        else
        {
            UMS_DM_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ValidateUPNPBooleanString", \
                       "Input string of incorrect length! %d ",boolean_string_len));
        }
    }
    else
    {
        UMS_DM_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ValidateUPNPBooleanString", \
                   "Input parameter(s) invalid "));

    }

    return status;
}

