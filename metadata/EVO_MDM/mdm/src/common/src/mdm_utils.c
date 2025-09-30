/*!******************************************************************************
*  Copyright (c) NDS Limited 2011-2012
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
*  of the license that you have entered into with NDS Limited.
*  Use of this material without an express license from NDS Limited
*  shall be an infringement of copyright and any other intellectual
*  property rights that may be incorporated with this material.
********************************************************************************
*
*  Project Name         : MDM
*  Task/Module Name     : MDM utils file
*  File Name            : mdm_utils.c
*  Author               : Mahind PG
*  Originated           : 29/12/11
*
*  Description          : This file will have all utility function
*                         implementation
*
*******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830*/
/* ANSI Includes */
#include <string.h>
#include <nds/xstd.h>

/* CMCF Inc */
#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemalarm.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemconfig_private.h"
#include "memman_api.h"
#include "diag_log.h"


/* MDM API Includes */
#include "apimdm.h"
#include "apiofs.h"

/* External includes */
/*lint -e760 */
#include "deviceman.h"
#include "sam.h"
/*lint +e760 */

/* MDM Internal Includes */
#include "mdm_internal.h"
#include "mdm_log.h"
#include "mdm_interface.h"
#include "mdm_mdxcim_interface.h"
#include "mdm_utils.h"
#include "apiofs.h"
#include "mdm_interface.h"
#include "dbengine_api.h"
#include "mdm_dbe_sqlite.h"
#include "mdm_cache_mgr.h"
#include "mdm_storage.h"

/* For Testing Purpose */
//#define MDM_TEST_CODE

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830*/

SERVICE_LOGO_INFO service_info ={0};

/* ULive02379303: backward compatibility */
MDM_DB_HASH_KEY_TYPE f_db_hash_key_type =  MDM_DB_HASH_KEY_32;

#ifdef MDM_FUTURE_SUPPORT

static MDM_INT_STATUS MDM_Utils_ApplyHashAlgorithm(
                            const int8_t*   asset_id,
                            uint32_t    image_type,
                            int8_t *        hash_string);
#endif

static uint8_t MDM_XML_IsSpecialCharacter(uint8_t char_value);
static uint8_t MDM_XML_IsValidTag(int8_t * tag_name);
static void MDM_XML_UpdateValue(int8_t * tag_name, int8_t * data_buffer);

/******************************************************************************
 *  Function Name : MDM_Utils_Itoa
 *****************************************************************************/
 /*!
 *  \brief            This Function convert integer to String
 *
 *  \param[in]        value     - Value to be converted to string.
 *
 *  \param[out]       string    - Value in String format
 *
 *  \return           None.
 *
 *****************************************************************************/
void MDM_Utils_Itoa(uint32_t value, char* string)
{
    char *      ptr = string;
    char *      ptr1 = string;
    char        tmp_char;
    uint32_t    tmp_value;

    do
    {
        tmp_value = value;
        value /= 16;
        *ptr++ = "zyxwvutsrqponmlkjihgfedcba9876543210123456789abcdefghijklmnopqrstuvwxyz" [35 + (tmp_value - value * 16)];
    } while ( value );

    *ptr-- = '\0';

    while(ptr1 < ptr)
    {
        tmp_char = *ptr;
        *ptr--= *ptr1;
        *ptr1++ = tmp_char;
    }
}

/*lint -e737 */ /* To resolve Loss of sign in promotion from int to unsigned int */
/******************************************************************************
 *  Function Name : MDM_Utils_Atoi
 *****************************************************************************/
 /*!
 *  \brief            This Function Integer String to Integer
 *
 *  \param[out]       string    - Value in String format
 *
 *  \return           Integer value of string.
 *
 *****************************************************************************/
uint32_t MDM_Utils_Atoi(char* buffer)
{
    uint32_t        value = 0;
    uint32_t        mdm_index = 0;

    while(buffer[mdm_index] != '\0')
    {
        value = ((value<<3) + (value<<1) + (buffer[mdm_index] - '0'));
        mdm_index++;
    }
    return value;
}
/*lint +e737 */

/*lint -e778 */
/*****************************************************************************
 *  Function Name : MDM_Utils_CreateString
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_Utils_CreateString(
                                uint8_t *           iso639,
                                uint8_t *           search_str,
                                SYSTEMSTRING_Handle *sys_str_handle)
{
    SYSTEM_STATUS     sys_status = SYSTEMLANG_STATUS_INVALIDPARAM;
    MDM_INT_STATUS    mdm_status = MDM_INT_STATUS_OK;
    SYSTEMLANG_ISO639 language;


    MDM_DECLARE_FUNCTION("MDM_Utils_CreateString");
    MDM_LOG_FN_ENTRY();

    do
    {
        /* map the language to be used in system string create */
        sys_status = SYSTEMLANG_MapIso639(iso639, &language);
        if(sys_status != SYSTEMLANG_STATUS_OK)
        {
            MDM_LOG_ERROR(("SYSTEMLANG_MapIso639 failed"));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        /* get system string handle from system string create */
        sys_status = SYSTEMSTRING_Create(search_str,
                                        (uint8_t)strlen((const char *)search_str),
                                        SYSTEMSTRING_ENCODING_UTF8,
                                        language,
                                        (bool)true,
                                        sys_str_handle);
        if(sys_status != SYSTEMSTRING_STATUS_OK)
        {
            MDM_LOG_ERROR(("SYSTEMSTRING_Create failed"));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        MDM_LOG_INFO1(("sys_str_handle: 0x%X", sys_str_handle));

    } while(false);

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
*  Function Name : MDM_Utils_DecodeSystemString
*****************************************************************************/
/*!
*  \brief         This function decode the Sytem string & retuns back the
*                  actual string pointer.
*
*                 REMIND: Need to free the memory after uses of string
*                         by the caller.
*
*  \param[in]
*
*  \return         Returns the status of the request as MDM_INT_STATUS.
*                  possible values are
*                  MDM_INT_STATUS_OK - Request executed successfully.
*                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
*
*****************************************************************************/
MDM_INT_STATUS MDM_Utils_DecodeSystemString(
                                SYSTEMSTRING_Handle sys_str_handle,
                                uint8_t**           string )
{
    SYSTEM_STATUS           sys_status = SYSTEMLANG_STATUS_INVALIDPARAM;
    MDM_INT_STATUS          mdm_status = MDM_INT_STATUS_OK;
    SYSTEMSTRING_Encoding   encoding_type;
    uint32_t                actual_length = 0;
    uint32_t                byte_length=0;
    uint8_t *               temp_string = 0;

    MDM_DECLARE_FUNCTION("MDM_Utils_DecodeSystemString");
    MDM_LOG_FN_ENTRY();

    do
    {
        /* Get String Encoding Type */
        sys_status = SYSTEMSTRING_GetEncoding(
                            sys_str_handle,
                            &encoding_type);
        if(SYSTEMSTRING_STATUS_OK != sys_status)
        {
            MDM_LOG_ERROR(("Failed to get Encoding Type. status:0x%X",sys_status));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        MDM_LOG_INFO1(("encoding_type:0x%X",encoding_type));

        sys_status = SYSTEMSTRING_GetByteLength(
                                    sys_str_handle,
                                    encoding_type,
                                    &byte_length);
        if(SYSTEMSTRING_STATUS_OK != sys_status)
        {
            MDM_LOG_ERROR(("Failed to get byte length"
                            "for systemstring handle status:0x%X",sys_status));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        mdm_status = MDM_CTRL_AllocateMemory(
                                            (byte_length+1),
                                            (void **)string);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Failed to Allocate a Memory"));
            break;
        }

        sys_status  = SYSTEMSTRING_GetBytes(
                                    sys_str_handle,
                                    encoding_type,
                                    byte_length,
                                    &actual_length,
                                    *string);
        if(SYSTEMSTRING_STATUS_OK != sys_status ||
          (actual_length != byte_length))
        {
            MDM_LOG_ERROR(("Failed to get byte length "
                        " for systemstring status:0x%X",sys_status));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        temp_string = *string;
        temp_string[byte_length] = '\0';

    }while(false);

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}
/*lint +e778 */


/******************************************************************************
 *  Function Name : MDM_UtilsGetHash
 *****************************************************************************/
 /*!
 *  \brief            This is created a unique number by using given string.
 *
 *  \param[in]        string - String to be converted to unique no.
 *
 *  \return           hash_num - Unique Number
 *
 *****************************************************************************/
uint32_t MDM_UtilsGetHash(const char* string)
{
    uint32_t        hash_num = 0;
    unsigned char   temp_num;
    int count;

    if (MDM_DB_HASH_KEY_16 == f_db_hash_key_type )
    {
        hash_num = 5381;
        while ((count = *string++))
        {
            hash_num = ((hash_num << 5) + hash_num) + count; /* Same things as: hash * 33 + count */
        }
    }
    /* default go with 32 bit hashing */
    else /* if (MDM_DB_HASH_KEY_32 == f_db_hash_key_type ) */ 
    {
        /* Convert string into one unique number */
        while ((temp_num = (unsigned char)*string++))
        {
            hash_num = temp_num + (hash_num<< 6) + (hash_num << 16) - hash_num;
        }
    }
    return hash_num;
}

#ifdef MDM_FUTURE_SUPPORT

/******************************************************************************
 *  Function Name : MDM_Utils_ApplyHashAlgorithm
 *****************************************************************************/
 /*!
 *  \brief            This Function convert integer to String
 *
 *  \param[in]        value     - Value to be converted to string.
 *
 *  \param[out]       string    - Value in String format
 *
 *  \return           None.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_Utils_ApplyHashAlgorithm(
                            const char* asset_id,
                            uint32_t    image_type,
                            char *      hash_string)
{
    uint32_t            temp_num =0;
    char                temp_string[10] = {0};

    sprintf(temp_string,"%s%u",asset_id, image_type);

    /* Get Unique number by applying Hash Algorithm */
    temp_num = MDM_UtilsGetHash(temp_string);

    /* Convert Integer number to string */
    MDM_Utils_Itoa((int32_t)temp_num, hash_string);

    return (MDM_INT_STATUS_OK);
}
#endif



/******************************************************************************
 *  Function Name : MDM_Alarmset
 *****************************************************************************/
 /*!
 *  \brief            This Function sets the alarm
 *
 *  \param[in]        timeout     - timeout to be set
 *  \param[in]        user_data   - userdata received on callback
 *  \param[out]       alarm_handle - output resultant alarm handle
 *  \return           None.
 *
 *****************************************************************************/
#ifdef ENABLE_LP64_SUPPORT
MDM_INT_STATUS MDM_Alarmset(
                        uint32_t                    timeout,
                        uintptr_t                    user_data,
                        SYSTEMALARM_ALARM_HANDLE *  alarm_handle,
                        SYSTEMALARM_Callback        alarm_callback)
#else
MDM_INT_STATUS MDM_Alarmset(
                        uint32_t                    timeout,
                        uint32_t                    user_data,
                        SYSTEMALARM_ALARM_HANDLE *  alarm_handle,
                        SYSTEMALARM_Callback        alarm_callback)
#endif /* ENABLE_LP64_SUPPORT */
{
    MDM_INT_STATUS           mdm_status = MDM_INT_STATUS_OK;
    SYSTEM_STATUS            system_status;
    SYSTEMALARM_ALARM_INFO   info;


    MDM_DECLARE_FUNCTION("MDM_Alarmset");
    MDM_LOG_FN_ENTRY();

    info.is_absolute = false;
    info.alarm_data.rel_info.callback = alarm_callback;
    info.alarm_data.rel_info.timeout = timeout;
    info.alarm_data.rel_info.is_repeating = false;
    info.alarm_data.rel_info.user_data = user_data;

    MDM_LOG_INFO1(("MDM_Alarmset %u",user_data));

    system_status = SYSTEMALARM_Set(
                       &info,
                       alarm_handle);

                MDM_LOG_INFO1(("alarm_handle %u",*alarm_handle));

    if (SYSTEMALARM_STATUS_OK != system_status)
    {
       mdm_status = MDM_INT_STATUS_NOT_OK;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);

}



/******************************************************************************
 *  Function Name : MDM_AlarmCallback
 *****************************************************************************/
 /*!
 *  \brief            Callback received on alram expire
 *
 *  \param[in]        handle           - alarm handle
 *
 *  \param[out]       user_data_handle - user data
 *
 *  \return           None.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_AlarmCallback(
                    SYSTEMALARM_ALARM_HANDLE    handle,
#ifdef ENABLE_LP64_SUPPORT
                    uintptr_t                    user_data_handle )
#else
                    uint32_t                    user_data_handle )
#endif /* ENABLE_LP64_SUPPORT */
{
    MDM_INT_STATUS      mdm_status = MDM_INT_STATUS_OK;
    MDM_PL_EV_ALARM     alarm_payload;
    MDM_ALARM_PAYLOAD*  user_payload = (MDM_ALARM_PAYLOAD* )user_data_handle;
    uint32_t            event = 0U;

    MDM_DECLARE_FUNCTION("MDM_AlarmCallback");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_INFO1(("user_data_handle:%u handle %u", user_data_handle, handle));

    if(NULL != user_payload)
    {
        alarm_payload.user_tag = user_payload->client_user_tag;
        alarm_payload.handle = handle;

        event = MDM_INT_EV_ALARM;
        MDM_SET_PRIORITY(event, MDM_EVENT_PRIORITY_TYPE_LOW);
        MDM_SET_CLIENT_TYPE(event, user_payload->client_type);

        MDM_LOG_INFO1(("client_type:%u handle %u", user_payload->client_type, handle));

        MDM_PostEventToMDM( event,
                            &alarm_payload,
                            sizeof(MDM_PL_EV_ALARM));
    }
    else
    {
        MDM_LOG_ERROR(("NULL received from alarm"));
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_Utils_RemovePrefixString
 *****************************************************************************/
/*!
 *
 * @Brief    Removes string programid from the string given.
 *                         references.
 * @Params:
 *             IN: input_data          data intended to be converted
 *             IN: string              string to be removed
 *             OUT::ret_value          ret_value after converstion
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
 MDM_INT_STATUS  MDM_Utils_RemovePrefixString(
                                        uint8_t *   input_data,
                                        uint8_t *   string,
                                        uint32_t *  ret_value)
{
    MDM_INT_STATUS  mdm_status = MDM_INT_STATUS_OK;
    uint32_t        value = 0;
    uint32_t        mdm_index = 0;

    MDM_DECLARE_FUNCTION("MDM_MDXCIM_RemovePrefixString");
    MDM_LOG_FN_ENTRY();

    do
    {
        if (NULL == string || NULL == input_data )
        {
             mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }
        while(*input_data != '\0' && *string != '\0')
        {
            if (*input_data != *string)
            {
                break;
            }
            input_data++;
            string++;
        }

        if (*string !='\0')
        {
            mdm_status = MDM_INT_STATUS_NOT_OK;
        }
        else
        {
            if (*input_data != '\0')
            {
                while(input_data[mdm_index] != '\0')
                {
                    value = ((value<<3) + (value<<1) + (input_data[mdm_index] - '0'));
                    mdm_index++;
                }
                *ret_value = value;
            }
            else
            {
                mdm_status = MDM_INT_STATUS_NOT_OK;
            }

            MDM_LOG_INFO1(("MDM content id parsing passed return "
                            " status input_data:%s ret_value:%d",
                            input_data, *ret_value));
        }
    }while(false);

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_Utils_AddNode
 *****************************************************************************/
 /*!
 *  \brief        : This function adds the the given Node list into
 *                  the Head Node
 *
 *  \param[in/out]     : node_head - Head of the  node.
 *  \param[in]     : new_node     - new node needs to be added.
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_STATUS_OK - Request executed successfully.
 *                    MDM_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_Utils_AddNode(
                        MDM_NODE **  node_head,
                        MDM_NODE *   new_node)
{
    MDM_INT_STATUS    mdm_status = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("MDM_Utils_AddNode");
    MDM_LOG_FN_ENTRY();

    do
    {
        if(NULL == node_head || NULL == new_node)
        {
            MDM_LOG_ERROR(("One of the input parameter is NULL,"
            "node_head : 0x%X, new_node: 0x%X",
            node_head, new_node));
            break;
        }

        /*
         * If Head of the Node is NULL, add the node at the the Head of Node
         * Or add the node before Head
         */
        if(NULL == *node_head)
        {
            *node_head = new_node;
        }
        else
        {
            new_node->next  = *node_head;
            *node_head      = new_node;
        }

        /* Everything is OK */
        mdm_status = MDM_INT_STATUS_OK;

    } while(false);

#ifdef MDM_TEST_CODE
    MDM_NODE *   temp_node;

    temp_node = *node_head;

    while(NULL != temp_node)
    {
        printf("@@@@@@@@@\nADD TEST NODE   0x%X\n@@@@@@\n",
        temp_node);
        temp_node = temp_node->next;
    }
#endif

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}

/******************************************************************************
 *  Function Name : MDM_Utils_AddNodetoLast
 *****************************************************************************/
 /*!
 *  \brief        : This function adds the the given Node list into
 *                  the last Node
 *
 *  \param[in/out]     : node_head - Head of the  node.
 *  \param[in]     : new_node     - new node needs to be added.
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_STATUS_OK - Request executed successfully.
 *                    MDM_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_Utils_AddNodetoLast(
                        MDM_NODE **  node_head,
                        MDM_NODE *   new_node)
{
    MDM_INT_STATUS    mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_NODE *        temp_node  = NULL;

    MDM_DECLARE_FUNCTION("MDM_Utils_AddNode");
    MDM_LOG_FN_ENTRY();

    do
    {
        if(NULL == node_head || NULL == new_node)
        {
            MDM_LOG_ERROR(("One of the input parameter is NULL,"
            "node_head : 0x%X, new_node: 0x%X",
            node_head, new_node));
            break;
        }

        /*
         * If Head of the Node is NULL, add the node at the the Head of Node
         * Or add the node to the last
         */
        temp_node = *node_head;        
        new_node->next = NULL;
        if (NULL == *node_head)
        {
            *node_head = new_node;
        }
        else
        {
            while (temp_node->next)
            {
                temp_node = temp_node->next;
            }           
            temp_node->next = new_node;
        }     

        /* Everything is OK */
        mdm_status = MDM_INT_STATUS_OK;

    } while(false);


    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}


/*lint -e613*/ /* To avoid Possible use of null pointer warning which is not valids*/
/******************************************************************************
 *  Function Name : MDM_Utils_RemoveNode
 *****************************************************************************/
 /*!
 *  \brief        : This function Removes the the given del_node list
 *                  from the node_head

 *  \param[in/out] : node_head - Head of the  node.
 *  \param[in]     : del_node     -  Node needs to be deleted.
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_STATUS_OK - Request executed successfully.
 *                    MDM_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_Utils_RemoveNode(
                                MDM_NODE **  node_head,
                                MDM_NODE *   del_node)
{
    MDM_INT_STATUS  mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_NODE *          temp_node_curr = NULL;
    MDM_NODE *          temp_node_prev = NULL;

    MDM_DECLARE_FUNCTION("MDM_Utils_RemoveNode");
    MDM_LOG_FN_ENTRY();

    temp_node_curr = *node_head;

    while(NULL != temp_node_curr)
    {
        if(del_node == temp_node_curr)
        {
            if(temp_node_curr == *node_head)
            {
                *node_head = temp_node_curr->next;

                /* Free the Node */
                (void)MDM_CTRL_FreeMemory((void *) temp_node_curr);
                temp_node_curr = NULL;

                 mdm_status = MDM_INT_STATUS_OK;
                 break;
            }
            else
            {
                temp_node_prev->next = temp_node_curr->next;

                /* Free the Node */
                (void)MDM_CTRL_FreeMemory((void *) temp_node_curr);
                temp_node_curr = NULL;

                 mdm_status = MDM_INT_STATUS_OK;
                 break;
            }
        }
        else
        {
            temp_node_prev = temp_node_curr;
            temp_node_curr = temp_node_curr->next;
        }
    }

#ifdef MDM_TEST_CODE
    MDM_NODE *   temp_node;

    temp_node = *node_head;

    while(NULL != temp_node)
    {
        printf("@@@@@@@@@\nREMOVE TEST NODE : 0x%X\n@@@@@@\n",
            temp_node);
            temp_node = temp_node->next;
    }
#endif

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}

/******************************************************************************
 *  Function Name : MDM_Utils_RemoveAllNodes
 *****************************************************************************/
 /*!
 *  \brief        : This function Removes all the  nodes from the given list

 *  \param[in/out] : node_head - Head of the  node.
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_STATUS_OK - Request executed successfully.
 *                    MDM_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_Utils_RemoveAllNodes(MDM_NODE**  node_head)
{
    MDM_INT_STATUS  mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_NODE *          temp_node_curr = NULL;

    MDM_DECLARE_FUNCTION("MDM_Utils_RemoveNode");
    MDM_LOG_FN_ENTRY();

    temp_node_curr = *node_head;

    while(NULL != *node_head)
    {
        *node_head = temp_node_curr->next;

        /* Free the Node */
        (void)MDM_CTRL_FreeMemory((void *) temp_node_curr);
        temp_node_curr = NULL;

        mdm_status = MDM_INT_STATUS_OK;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_Utils_GetServiceIdentifier
 *****************************************************************************/
 /*!
 *  \brief          As part of CMDC result, we will get service triplet in the form
 *                  of system locator. Using this api, we can extract the locator
 *                  and get service triplet
 *
 *  \param[in]      dvb_triplet-> system locator of dvb triplet
 *  \param[out]     service_triplet-> extract system locator and fill ONID,TSID and SID
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - invalid param given/NULL param passed
 *                  MDM_INT_STATUS_NOT_OK        - if failed to extract any dvb info
 *****************************************************************************/
MDM_INT_STATUS MDM_Utils_GetServiceIdentifier(
                                    SYSTEMLOCATOR_Handle    dvb_triplet,
                                    MDM_IP_SERVICE_REF *    service_triplet)
{
    MDM_INT_STATUS      status = MDM_INT_STATUS_NOT_OK;
    SYSTEM_STATUS       system_status;
    uint32_t            dvb_value;

    MDM_DECLARE_FUNCTION("MDM_Utils_GetServiceIdentifier");
    MDM_LOG_FN_ENTRY();

    do
    {
        if((SYSTEMLOCATOR_NULL_HANDLE == dvb_triplet) ||
           (SYSTEMLOCATOR_ILLEGAL_HANDLE == dvb_triplet) ||
           (NULL == service_triplet) )

        {
            MDM_LOG_ERROR(("invalid Param"));
            status = MDM_INT_STATUS_INVALID_PARAM;
            break;
        }

        /* Extract the service triplet from the locator and create the contnet identifier */
        system_status = SYSTEMLOCATOR_GetIntegerProperty(
                                                    dvb_triplet,
                                                    SYSTEMLOCATOR_PROPID_I_SERVICE_ID,
                                                    &dvb_value);
        if(SYSTEMLOCATOR_STATUS_OK != system_status)
        {
            MDM_LOG_ERROR(("Retrieving Service Id failed with status %u",system_status));
            break;
        }

        service_triplet->sid = (uint16_t)dvb_value;

        system_status = SYSTEMLOCATOR_GetIntegerProperty(
                                                        dvb_triplet,
                                                        SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID,
                                                        &dvb_value);
        if(SYSTEMLOCATOR_STATUS_OK != system_status)
        {
            MDM_LOG_ERROR(("Retrieving Transport Id failed with status %u",system_status));
            break;
        }

        service_triplet->tsid = (uint16_t)dvb_value;

        system_status = SYSTEMLOCATOR_GetIntegerProperty(
                                                        dvb_triplet,
                                                        SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID,
                                                        &dvb_value);
        if(SYSTEMLOCATOR_STATUS_OK != system_status)
        {
            MDM_LOG_ERROR(("Retrieving Network Id failed with status %u",system_status));
            break;
        }

        service_triplet->onid = (uint16_t)dvb_value;

        MDM_LOG_INFO1(("CMDC Response Triplet ONID:%u TSID:%u SID:%u",
                                                        service_triplet->onid,
                                                        service_triplet->tsid,
                                                        service_triplet->sid));

        status = MDM_INT_STATUS_OK;

    }while(false);

    MDM_LOG_FN_EXIT(status);
    return (status);
}

/*****************************************************************************
 *  Function Name : MDM_Utils_CopyIndexFile
 *****************************************************************************/
 /*!
 *  \brief          This function copy files from src to dest.
 *
 *  \param[in]      src_file_name -> it could be bfs://dirctory/filename
 *  \param[in]      dest_file_name -> it could be ffs://dirctory/filename
 *  \param[in]      max_dest_file_size -> This value should be non zero incase of
 *                  destination file name is in ffs. Because if we wants to create
 *                  file in ffs, the we should say the max size of the file which
 *                  we are going to use.
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_Utils_CopyFile(
                            char *      src_file_name,
                            char *      dest_file_name,
                            uint32_t    max_dest_file_size)
{
    MDM_INT_STATUS          mdm_status = MDM_INT_STATUS_OK;
    OFS_OBJECT_ATTRIBUTES   ofs_obj_attribute;
    ULONG                   bytes_written;
    ULONG                   bytes_read;
    OBJ_TAG                 src_object_tag  = 0;
    OBJ_TAG                 dest_object_tag = 0;
    uint32_t                src_file_size = 0;
    uint32_t                alloc_mem_size = 0;
    UBYTE *                 mem_ptr = NULL;
    STATUS                  ofs_status = OK;
    bool                    is_copy_done = false;

    MDM_DECLARE_FUNCTION("MDM_Utils_CopyFile");
    MDM_LOG_FN_ENTRY();

    do
    {
        MDM_LOG_INFO1(("src_file_name:%s dest_file_name:%s", src_file_name, dest_file_name));

        /* Open the File stored in the BFS with ofs as "r" mode */
        ofs_status = APIOfsObjectOpen(
                            (const UBYTE *)src_file_name,
                            (UBYTE *)"r",
                            0,
                            &src_object_tag);
        if(OK != ofs_status)
        {
            MDM_LOG_FATAL(("%s Open failed Status:0x%X", src_file_name,ofs_status));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        /* Create new Index File into the HDD using ofs as "w" mode */
        ofs_status = APIOfsObjectOpen(
                            (const UBYTE *)dest_file_name,
                            (UBYTE *)"w",
                            max_dest_file_size,
                            &dest_object_tag);
        if(OK != ofs_status)
        {
            MDM_LOG_FATAL(("dest file open failed Status:0x%X", ofs_status));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        /* Get the Index file size stored in the BFS */
        ofs_status =  APIOfsGetObjectAttributes((UBYTE *)src_file_name, &ofs_obj_attribute);
        if(OK != ofs_status)
        {
            MDM_LOG_FATAL(("Failed to get Object Attributes with OFS,"
                            "Status: 0x%X", ofs_status));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        /* Read the File Size from the Attributes */
        src_file_size = (uint32_t)ofs_obj_attribute.object_size.data[0];

        if( (max_dest_file_size != 0U) &&
            (max_dest_file_size < src_file_size))
        {
            MDM_LOG_ERROR(("exceeding file size src:%u dest:%u", src_file_size, max_dest_file_size));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        alloc_mem_size = MDM_MDXCIM_MAX_INDEX_COPY_MEMORY;

        mdm_status =  MDM_CTRL_AllocateMemory(alloc_mem_size, (void **)&mem_ptr);
        if (MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("MDM_CTRL_AllocateMemory failed"));
            break;
        }

        MDM_LOG_INFO1(("src_file_size: 0x%X", src_file_size));
        while(!is_copy_done)
        {
            if(MDM_MDXCIM_MAX_INDEX_COPY_MEMORY > src_file_size)
            {
                if(0 == src_file_size)
                {
                    /* If remaining file size is ZERO, break the loop */
                    break;
                }

                alloc_mem_size          = src_file_size;
                /* Set Copy Complete Flag */
                is_copy_done            = true;
            }
            else
            {
                alloc_mem_size  = MDM_MDXCIM_MAX_INDEX_COPY_MEMORY;
                src_file_size   -= MDM_MDXCIM_MAX_INDEX_COPY_MEMORY;
            }

            /* Read data into the pbuffer from the file */
            ofs_status = APIOfsObjectReadData(
                                src_object_tag,
                                mem_ptr,
                                alloc_mem_size,
                                (BOOLEAN)true, /* for synchronous read operation */
                                &bytes_read);

            if((OK != ofs_status) || (alloc_mem_size != bytes_read))
            {
                MDM_LOG_FATAL(("Failed to Read data with OFS, Status: 0x%X "
                            "alloc_mem_size: 0x%X bytes_read: 0x%X",
                             ofs_status, alloc_mem_size, bytes_read));
                mdm_status = MDM_INT_STATUS_NOT_OK;
                break;
            }

            /* Write data into the file by using pbuffer & object_tag */
            ofs_status = APIOfsObjectWriteData (
                                dest_object_tag,
                                mem_ptr,
                                alloc_mem_size,
                                (BOOLEAN)true,  /* for synchronous write operation */
                                &bytes_written);

            if((OK != ofs_status) || (alloc_mem_size != bytes_written))
            {
                MDM_LOG_FATAL(("Failed to write data to dest, Status: 0x%X "
                               "alloc_mem_size: 0x%X bytes_written: 0x%X",
                                ofs_status, alloc_mem_size, bytes_written));
                mdm_status = MDM_INT_STATUS_NOT_OK;
                break;
            }
        }
        if (NULL != mem_ptr)
        {
            mdm_status =  MDM_CTRL_FreeMemory(mem_ptr);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_ERROR(("free failed"));
            }
            mem_ptr = NULL;
        }

    } while(false);

    /* Delete the HDD Index File in Failure Case */
    if((0 != dest_object_tag) && (MDM_INT_STATUS_OK != mdm_status))
    {
        if (MDM_INT_STATUS_OK != MDM_SE_DeleteData((const uint8_t *)dest_file_name))
        {
            MDM_LOG_FATAL(("Failed to clear data"));
        }
        else
        {
            /* Reset the Object tag */
            dest_object_tag = 0;
        }
    }

    if(0 != src_object_tag)
    {
        /* Close the BFS Index file */
        ofs_status = APIOfsObjectClose(src_object_tag);
        if(OK != ofs_status)
        {
            MDM_LOG_FATAL(("Failed to Close BFS File, Status: 0x%X", ofs_status));
        }
    }

    if(0 != dest_object_tag)
    {
        /* Close the HDD Index file */
        ofs_status = APIOfsObjectClose(dest_object_tag);
        if(OK != ofs_status)
        {
            MDM_LOG_FATAL(("Failed to Close BFS File, Status: 0x%X", ofs_status));
        }
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_XML_GetVersion
 *****************************************************************************/
 /*!
 *  \brief          This function will get the version of xml.
 *
 *  \param[in]      buffer -> xml buffer
 *  \param[in]      buffer_size -> size of xml buffer
 *  \param[in/out]  version_number -> version of the xml
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_XML_GetVersion(
                            uint8_t *   buffer,
                            uint32_t    buffer_size,
                            uint32_t *  version_number)
{
    MDM_INT_STATUS      mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_XML_READ_STATE  state = MDM_XML_READ_STATE_READ_DATA;
    MDM_XML_STATE       xml_state = MDM_XML_STATE_NOT_STARTED;
    uint32_t            read_index = 0U;
    uint32_t            write_index = 0U;
    uint8_t             data_buffer[MDM_MAX_XML_BUFFER_SIZE];
    MDM_XML_READ_STATE  xml_sub_state = MDM_XML_READ_STATE_INVALID;
    uint8_t             need_to_read_xml = true;
    uint8_t             skip_quotation = false;

    MDM_DECLARE_FUNCTION("MDM_XML_GetVersion");
    MDM_LOG_FN_ENTRY();

    do
    {
        memset((char*)data_buffer, 0x00, MDM_MAX_XML_BUFFER_SIZE);

        if( (NULL == buffer) ||
            (NULL == version_number) ||
            (0U   == buffer_size))
        {
            MDM_LOG_FATAL(("\n invalid param buffer:%x version:0x%x size:%u",
                                                buffer, version_number, buffer_size));
            break;
        }
        else
        {
            /* assigning to invalid version */
            *version_number = 0U;

            while( read_index < buffer_size)
            {
                if(MDM_XML_IsSpecialCharacter(buffer[read_index]))
                {
                    state = MDM_XML_READ_STATE_VALIDATE_DATA;
                }

                switch(state)
                {
                    case MDM_XML_READ_STATE_READ_DATA:
                    {
                        data_buffer[write_index++] = buffer[read_index];
                    }
                    break;

                    case MDM_XML_READ_STATE_VALIDATE_DATA:
                    {
                        switch(xml_sub_state)
                        {
                            case MDM_XML_READ_STATE_WAITING_FOR_TAG:
                            {
                                xml_sub_state = MDM_XML_READ_STATE_WAITING_FOR_VALUE;
                            }
                            break;

                            case MDM_XML_READ_STATE_WAITING_FOR_VALUE:
                            {
                                /* tag attribute value will be like "100". in this case we have to
                                 * skip " character  */
                                if(buffer[read_index]== '"')
                                {
                                    skip_quotation = !skip_quotation;
                                }

                                if(skip_quotation == false)
                                {
                                    *version_number     = MDM_Utils_Atoi((char *)data_buffer);
                                    need_to_read_xml    = false;
                                }
                            }
                            break;
                            
                            default: MDM_LOG_INFO1(("Invalid xml_sub_state :%d",xml_sub_state));
                            break;
                        }

                        if( (MDM_XML_STATE_NOT_STARTED == xml_state) &&
                            (0== strcmp("ChannelLogos", (const char *)data_buffer)))
                        {
                            xml_state = MDM_XML_STATE_RUNNING;
                            xml_sub_state = MDM_XML_READ_STATE_WAITING_FOR_TAG;
                        }
                        memset(data_buffer, 0x00, MDM_MAX_XML_BUFFER_SIZE);
                        write_index = 0U;
                        state = MDM_XML_READ_STATE_READ_DATA;
                    }
                    break;
                    
                    default: MDM_LOG_INFO1(("state :%d",state));
                    break;
                }
                if(need_to_read_xml == false)
                {
                    mdm_status = MDM_INT_STATUS_OK;
                    break;
                }

                ++read_index;
            }
        }
    } while(need_to_read_xml);

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_XML_GetNextRecord
 *****************************************************************************/
 /*!
 *  \brief          This function will get the next record from xml.
 *
 *  \param[in]      buffer -> xml buffer
 *  \param[in]      buffer_size -> size of xml buffer
 *  \param[in]      callback -> This function will be registered with  MDM utils,
 *                  to get a next single record based on image mask provided,
 *                  by application while configuring MDM.
 *  \param[in]      reset_position -> reset_position for xml.
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_XML_GetNextRecord(
                            uint8_t *           buffer,
                            uint32_t            buffer_size,
                            MDM_Utils_RECORD_CB callback,
                            uint32_t *          reset_position)
{
    MDM_XML_READ_STATE  state = MDM_XML_READ_STATE_READ_DATA;
    uint32_t        read_index;
    int32_t        write_index = 0U;
    int8_t         data_buffer[MDM_MAX_XML_BUFFER_SIZE];
    uint8_t         tag_value[MDM_MAX_XML_BUFFER_SIZE];
    MDM_XML_READ_STATE  xml_sub_state = MDM_XML_READ_STATE_WAITING_FOR_TAG;
    uint8_t         need_to_read_xml = true;
    uint8_t         skip_quotation = false;
    SERVICE_LOGO_INFO *service_parsed_info = NULL;
    MDM_INT_STATUS      mdm_status = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("MDM_XML_GetNextRecord");
    MDM_LOG_FN_ENTRY();

    do
    {
        if( (NULL   == buffer) ||
            (0U     == buffer_size))
        {
            MDM_LOG_FATAL(("\n invalid param buffer:%x size:%u", buffer, buffer_size));
            break;
        }

        memset((char*)data_buffer, 0x00, MDM_MAX_XML_BUFFER_SIZE);

        buffer_size = buffer_size - (*reset_position);

        buffer      = buffer + (*reset_position);

        MDM_LOG_INFO1(("buffer_size:%u reset_position:%u", buffer_size, *reset_position));

        read_index = 0U;
        while( read_index < buffer_size)
        {
            if(MDM_XML_IsSpecialCharacter(buffer[read_index]))
            {
                state = MDM_XML_READ_STATE_VALIDATE_DATA;
            }

            switch(state)
            {
                case MDM_XML_READ_STATE_READ_DATA:
                {
                    data_buffer[write_index++] = buffer[read_index];
                }
                break;

                case MDM_XML_READ_STATE_VALIDATE_DATA:
                {
                    switch(xml_sub_state)
                    {
                        case MDM_XML_READ_STATE_WAITING_FOR_TAG:
                        {
                            /* if character is '>' , then it could be below tag
                             *      <tag>value</tag>
                             * if character is '=', then it could be below tag
                             *          <tag attribute="value" attribute="value" />
                             */
                            if( (MDM_XML_IsValidTag(data_buffer)) &&
                                (buffer[read_index] == '>' || buffer[read_index] == '='))
                            {
                                xml_sub_state = MDM_XML_READ_STATE_WAITING_FOR_VALUE;
                                /* copy the tag value */
                                strcpy((char *)tag_value, (char *)data_buffer);
                            }

                            if(MDM_XML_END_OF_LOGO_TAG((const char *)data_buffer))
                            {
                                /* update the position index. so that we can start next record from the
                                 * same position where we left earlier */
                                *reset_position = *reset_position + read_index + 1;
                                need_to_read_xml = false;
                                service_parsed_info = &service_info;
                            }
                        }
                        break;

                        case MDM_XML_READ_STATE_WAITING_FOR_VALUE:
                        {
                            /* avoid spaces. because tag value could be
                             * =<space><value> or  =<space><space><value>
                             * like this also */
                            if(buffer[read_index]== ' ')
                            {
                                break;
                            }

                            /* tag attribute value will be like "100". in this case we have to
                             * skip " character  */
                            if(buffer[read_index]== '"')
                            {
                                /* invert skip index. because we have to read value at next " character*/
                                skip_quotation = !skip_quotation;
                            }

                            /* we can read value for the corresponding tag now */
                            if(skip_quotation == false)
                            {
                                xml_sub_state = MDM_XML_READ_STATE_WAITING_FOR_TAG;
                                MDM_XML_UpdateValue((int8_t *)tag_value,(int8_t *)data_buffer);
                            }
                        }
                        break;

                        default: MDM_LOG_INFO1(("Invalid xml_sub_state :%d",xml_sub_state));
                        break;
                    }

                    /* if we are waiting for TAG_VALUE, then we should avoid spaces.
                     * because tag value could be
                     * <tag><spaces>value<spaces></tag>
                     * Otherthan spaces, we have reset write buffer & index.
                     * Because we are going to read another tag
                     */
                    if( !( (MDM_XML_READ_STATE_WAITING_FOR_VALUE == xml_sub_state) &&
                           (buffer[read_index]== ' ')))
                    {
                        memset((char*)data_buffer, 0x00, MDM_MAX_XML_BUFFER_SIZE);
                        write_index = 0U;
                    }
                    state = MDM_XML_READ_STATE_READ_DATA;
                }
                break;
                
                default: MDM_LOG_INFO1(("Invalid State :%d",state));
                break;
            }

            /* one record read is done. so we can break loop */
            if(need_to_read_xml == false)
            {            
                mdm_status = callback(service_parsed_info);
                if(MDM_INT_STATUS_OK == mdm_status)
                {
                    MDM_LOG_INFO1(("NIT[%d] TSID[%d] SID[%d] IMAGE_TYPE[%d] , Valid record found \n",
                        service_parsed_info->onid,service_parsed_info->tsid,service_parsed_info->sid,service_parsed_info->sub_type));
                    break;
                }
            }

            ++read_index;
        }

        /* we read complete file. no more records are there in xml */
        if(read_index == buffer_size)
        {
            *reset_position = *reset_position + read_index;
            break;
        }
    } while(need_to_read_xml);

    MDM_LOG_FN_EXIT(mdm_status);
    return mdm_status;
}

/*****************************************************************************
 *  Function Name : MDM_XML_IsSpecialCharacter
 *****************************************************************************/
 /*!
 *  \brief          This function will check for any special read from xml.
 *
 *  \param[in]      char_value -> single byte from xml file.
 *
 *  \return         Returns TRUE/FALSE
 *
 *****************************************************************************/
static uint8_t MDM_XML_IsSpecialCharacter(uint8_t char_value)
{
    uint8_t ret_value = false;

    if( char_value == ' ' || char_value == '?' || char_value == '<' ||
        char_value == '=' || char_value == '>' || char_value == '"')
    {
        ret_value = true;
    }

    return ret_value;
}

/*****************************************************************************
 *  Function Name : MDM_XML_IsValidTag
 *****************************************************************************/
 /*!
 *  \brief          This function will check for any valid tag read from xml.
 *
 *  \param[in]      tag_name -> tag_name could be tsid,onid,sid,imagetype etc.
 *
 *  \return         Returns TRUE/FALSE
 *
 *****************************************************************************/
static uint8_t MDM_XML_IsValidTag(int8_t * tag_name)
{
    uint8_t ret_value = false;
    /*lint -save -e718 -e746 -e737 */
    /* check for valid tag name */
    if( (0 == strcasecmp((const char *)tag_name,"activationDateTime")) ||
        (0 == strcasecmp((const char *)tag_name,"serviceId")) ||
        (0 == strcasecmp((const char *)tag_name,"tsId")) ||
        (0 == strcasecmp((const char *)tag_name,"networkId")) ||
        (0 == strcasecmp((const char *)tag_name,"ImageFileSubType")) ||
        (0 == strcasecmp((const char *)tag_name,"sourcefilename")))
    {
        /* if valid, then return true. so that only the corresponding
        *  tag value will be stroed */
        ret_value = true;
    }
    /*lint -restore */
    return (ret_value);
}

/*****************************************************************************
 *  Function Name : MDM_XML_UpdateValue
 *****************************************************************************/
 /*!
 *  \brief          This function will update the values for the valid tags.
 *
 *  \param[in]      tag_name -> tag_name could be tsid,onid,sid,imagetype etc.
 *  \param[in]      data_buffer -> actual raw data for the tags.
 *
 *  \return         Returns void
 *
 *****************************************************************************/
static void MDM_XML_UpdateValue(int8_t * tag_name, int8_t * data_buffer)
{
    uint32_t length;

    MDM_DECLARE_FUNCTION("MDM_XML_UpdateValue");
    MDM_LOG_FN_ENTRY();
    /*lint -save -e718 -e746 -e737 */
    if(0 == strcasecmp((const char *)tag_name,"activationDateTime"))
    {
        service_info.activation_dateTime = MDM_Utils_Atoi((char *)data_buffer);
    }
    else if(0 == strcasecmp((const char *)tag_name,"serviceId"))
    {
        service_info.sid = (uint16_t)MDM_Utils_Atoi((char *)data_buffer);
    }
    else if(0 == strcasecmp((const char *)tag_name,"tsId"))
    {
        service_info.tsid = (uint16_t)MDM_Utils_Atoi((char *)data_buffer);
    }
    else if(0 == strcasecmp((const char *)tag_name,"networkId"))
    {
        service_info.onid = (uint16_t)MDM_Utils_Atoi((char *)data_buffer);
    }
    else if(0 == strcasecmp((const char *)tag_name,"ImageFileSubType"))
    {
        service_info.sub_type = MDM_Utils_Atoi((char *)data_buffer);
    }
    else if(0 == strcasecmp((const char *)tag_name,"sourcefilename"))
    {
        length = strlen((const char *)data_buffer);
        if(service_info.url)
        {
            MDM_CTRL_FreeMemory(service_info.url);
            service_info.url = NULL;
        }
        if (MDM_INT_STATUS_OK == MDM_CTRL_AllocateMemory((length + 1), (void**)&service_info.url))
        {
            strncpy((char *)service_info.url,(char *)data_buffer,length);
            service_info.url[length] = '\0';
        }
        else
        {
            MDM_LOG_ERROR(("malloc failed size:%u", (length + 1)));
        }
    }
    else
    {
        MDM_LOG_FATAL(("\n Invalid tag came tagname:%s", tag_name));
    }
    /*lint -restore */
}

