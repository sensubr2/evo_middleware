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
*  Task/Module Name     : Utils module Header File
*  File Name            : mdm_utils.h
*  Author               : Mahind PG
*  Originated           : 07/06/12
*
*  Description          : MDM Utilities Defines
*
*******************************************************************************/
#ifndef __INC_MDM_UTILS__
#define __INC_MDM_UTILS__

/*! \file mdm_utils.h
 *  \brief  Internal header file for MDM component. It provides all the
 *          exposed data structures about Utilities.
 */

#ifdef __cplusplus
extern "C" {
#endif

#ifdef ENABLE_LP64_SUPPORT\
#include <stdint.h>
#endif /* ENABLE_LP64_SUPPORT\ */


/******************************************************************************
##############################################################
#                                 enum of MDM.                             #
##############################################################
******************************************************************************/

typedef enum _MDM_XML_STATE_
{
    MDM_XML_STATE_NOT_STARTED,
    MDM_XML_STATE_RUNNING,
    MDM_XML_STATE_SUSPENDED,
    MDM_XML_STATE_FINISHED
} MDM_XML_STATE;

typedef enum _MDM_XML_READ_STATE_
{
    MDM_XML_READ_STATE_INVALID,
    MDM_XML_READ_STATE_READ_DATA,
    MDM_XML_READ_STATE_VALIDATE_DATA,
    MDM_XML_READ_STATE_WAITING_FOR_TAG,
    MDM_XML_READ_STATE_WAITING_FOR_VALUE
} MDM_XML_READ_STATE;

typedef MDM_INT_STATUS (* MDM_Utils_RECORD_CB)(void * data);

/******************************************************************************
##############################################################
#                                 Defines of MDM.                             #
##############################################################
******************************************************************************/

#define MDM_MDXCIM_MAX_INDEX_COPY_MEMORY            (4096)
#define MDM_MAX_XML_BUFFER_SIZE                     (1024)
/* Considering "\ImageFileSubType" as the end of a record, while reading the 
   XML configuartion for Multiple channel Logo support */
#define MDM_XML_END_OF_LOGO_TAG(data_buffer)        (strcasecmp("/ImageFileSubType", data_buffer) == 0)

/******************************************************************************
##############################################################
#                                 Structures of MDM.                             #
##############################################################
******************************************************************************/

typedef struct _MDM_NODE_
{
    struct _MDM_NODE_* next;
}MDM_NODE;

typedef struct _MDM_ALARM_PAYLOAD_
{
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t client_type;
    uintptr_t   client_user_tag;
#else
    uint32_t    client_type;
    uint32_t    client_user_tag;
#endif /* ENABLE_LP64_SUPPORT */
} MDM_ALARM_PAYLOAD;

typedef struct _SERVICE_LOGO_INFO_
{
    uint16_t    onid;
    uint16_t    tsid;
    uint16_t    sid;
    uint32_t    sub_type;
    uint32_t    activation_dateTime;
    uint8_t *   url;
} SERVICE_LOGO_INFO;

/******************************************************************************
##############################################################
*                               Extern variable                              *
##############################################################
******************************************************************************/

/******************************************************************************
##############################################################
#                                 Prototypes of MDM.                             #
##############################################################
******************************************************************************/

void MDM_Utils_Itoa(uint32_t value, char* string);

uint32_t MDM_Utils_Atoi(char* buffer);

uint32_t MDM_UtilsGetHash(const char* string);

MDM_INT_STATUS MDM_Utils_CreateString(
                                            uint8_t *           iso639,
                                            uint8_t *           search_str,
                                            SYSTEMSTRING_Handle *sys_str_handle);

MDM_INT_STATUS MDM_Utils_DecodeSystemString(
                                            SYSTEMSTRING_Handle sys_str_handle,
                                            uint8_t**           string );

MDM_INT_STATUS  MDM_Utils_RemovePrefixString(
                                        uint8_t *   input_data,
                                        uint8_t *   string,
                                        uint32_t *  ret_value);

#ifdef ENABLE_LP64_SUPPORT
MDM_INT_STATUS MDM_Alarmset(
                        uint32_t                    timeout,
                        uintptr_t                    user_data,
                        SYSTEMALARM_ALARM_HANDLE *  alarm_handle,
                        SYSTEMALARM_Callback        alarm_callback);

#else
MDM_INT_STATUS MDM_Alarmset(
                        uint32_t                timeout,
                        uint32_t                user_data,
                        uint32_t *              alarm_handle,
                        SYSTEMALARM_Callback    alarm_callback);
#endif /* ENABLE_LP64_SUPPORT */

MDM_INT_STATUS MDM_AlarmCallback(
                    SYSTEMALARM_ALARM_HANDLE    handle,
#ifdef ENABLE_LP64_SUPPORT
                    uintptr_t                    user_data_handle);
#else
                    uint32_t   user_data_handle);
#endif /* ENABLE_LP64_SUPPORT */

MDM_INT_STATUS MDM_Utils_AddNode(
                        MDM_NODE **  node_head,
                        MDM_NODE *   new_node);

MDM_INT_STATUS MDM_Utils_AddNodetoLast(
                        MDM_NODE **  node_head,
                        MDM_NODE *   new_node);
						
MDM_INT_STATUS MDM_Utils_RemoveNode(
                        MDM_NODE **  node_head,
                        MDM_NODE *   del_node);

MDM_INT_STATUS MDM_Utils_RemoveAllNodes(MDM_NODE**  node_head);


MDM_INT_STATUS MDM_Utils_OpenFile(
                        const int8_t *          filename,
                        SYSTEMCONFIG_HANDLE *   handle);

MDM_INT_STATUS MDM_Utils_CloseFile(
                            SYSTEMCONFIG_HANDLE handle);

MDM_INT_STATUS MDM_Utils_GetIntegerValue(
                                SYSTEMCONFIG_HANDLE     handle,
                                const int8_t *          section,
                                const int8_t *          keyword,
                                uint32_t *              value);

MDM_INT_STATUS MDM_Utils_GetServiceIdentifier(
                                SYSTEMLOCATOR_Handle dvb_triplet,
                                MDM_IP_SERVICE_REF   *service_triplet);

MDM_INT_STATUS MDM_Utils_CopyFile(
                            char *      src_file_name,
                            char *      dest_file_name,
                            uint32_t    max_dest_file_size);

MDM_INT_STATUS MDM_XML_GetVersion(
                            uint8_t *   buffer,
                            uint32_t    buffer_size,
                            uint32_t *  version_number);
MDM_INT_STATUS MDM_XML_GetNextRecord(
                            uint8_t *           buffer,
                            uint32_t            buffer_size,
                            MDM_Utils_RECORD_CB callback,
                            uint32_t *          reset_position);

#ifdef __cplusplus
}
#endif




#endif /*! __INC_MDM_UTILS__ */


