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
*  Project Name        : PPM
*  Task/Module Name    : Util interfaces prototypes
*  File Name           : ppm_util.h
*  Author              : Dilip Kumar
*  Originated          :
*
*  Description         : PPM Util interfaces.prototypes.
*
******************************************************************************/

#ifndef _PPM_UTIL_H_
#define _PPM_UTIL_H_

/* @brief : Enumeration consisting of PPM update property masks. */
typedef enum
{
    PPM_UPDATE_MASK_NONE              = 0x00,
    PPM_UPDATE_MASK_BOOKING           = 0x01,        /*!< Update for booking type (strategy change) of planner item      */
    PPM_UPDATE_MASK_KEEP_FLAG         = 0x02,        /*!< Update KEEP flag, of planner item                              */
    PPM_UPDATE_MASK_LOCK_FLAG         = 0x04,        /*!< Update LOCK flag, of planner item (not applicable for local)   */
    PPM_UPDATE_MASK_VIEW_STATUS       = 0x08,        /*!< Update fully viewed status, of planner item                    */
    PPM_UPDATE_MASK_LAST_VIEW_POS     = 0x10,        /*!< Update last viewed position, of planner item                   */
    PPM_UPDATE_MASK_COLLECTION_TITLE  = 0x20,        /*!< Update collection title, of planner group event                */
    PPM_UPDATE_MASK_MAX_EVENTS        = 0x40,        /*!< Update max record events, of planner group event               */
    PPM_UPDATE_MASK_PURCHASE_INFO     = 0x80,        /*!< Update purchase info of planner item                           */
    PPM_UPDATE_MASK_PURCHASE_AUX_DATA = 0X100,       /*!< Update purchase auxiliary info of planner item                 */
    PPM_UPDATE_MASK_BOOKMARK_INFO     = 0x200,       /*!< Update bookmark info */
    /*ULive02397136 : Changed the order of interpretation of reminder accepted and autotune option.
    Reminder acceptance in PPM local agent was failing because while checking for the mask auto tune
    related function was called first and which was checking for reminder shown property*/
    PPM_UPDATE_MASK_REMINDER_ACCEPTED = 0x400,       /*!< Update the reminder accepted flag */
    PPM_UPDATE_MASK_AUTOTUNE_OPTION   = 0x800,       /*!< Update the autotune option */
    PPM_UPDATE_QUEUE_POS_VALUE        = 0x1000,      /*!< Update the queue posn */
    PPM_UPDATE_MASK_LAST_VALUE        = 0x2000
} PPM_UPDATE_MASK;

PPM_INT_STATUS PPM_UTIL_CreateMutex(void);
PPM_API_STATUS PPM_UTIL_LockMutex(void);
PPM_API_STATUS PPM_UTIL_UnlockMutex(void);
PPM_INT_STATUS PPM_UTIL_DestroyMutex(void);

/* @brief : Generate a unique handle, to be used as request handle / reference */
PPM_API_CLIENT_HANDLE PPM_UTIL_GenerateUniqueHandle(void);

/* @brief : Get request count for given traget type.                           */
uint32_t PPM_UTIL_GetRequest_CountByTarget(
                                PPM_INT_PARAM_LIST             *int_param_list,
                                PPM_API_TARGET_TYPE             target_type);

/* @brief : Get request params for given target, as double pointer array.      */
PPM_INT_STATUS PPM_UTIL_GetRequest_ParamsByTarget(
                                PPM_INT_PARAM_LIST             *int_param_list,
                                PPM_API_TARGET_TYPE             target_type,
                                PPM_INT_PARAMS_ARR              int_params[],
                                uint32_t                        count_in);

/* @brief : Create and copy string (strdup).                            */
PPM_INT_STATUS PPM_UTIL_StringCopy(uint8_t *src_string, uint8_t **p_dest_string);

/* @brief : For a update request, get update operations as mask.        */
PPM_INT_STATUS PPM_UTIL_GetUpdateMask(
                                PPM_INT_PARAMS                 *int_params,
                                uint32_t                       *update_mask);

/* @brief : Checks that are carried out on PPM params before executing  */
/*          PPM request.                                                */
PPM_INT_STATUS PPM_UTIL_RunExecPrerequisits(
                                PPM_INT_PARAM_LIST             *param_indx_list);

/* @brief : Retrieve the param node in list given the item_id.          */
PPM_INT_STATUS PPM_UTIL_PARAM_LIST_GetNodeByItemID(
                                uint32_t                        item_id,
                                PPM_INT_PARAM_LIST            **head,
                                PPM_INT_PARAM_LIST            **node);

/* @brief : Delete by program ID only in SQLDB                          */
PPM_INT_STATUS PPM_UTIL_DeleteDVRContent(ULONG program_id);

/* @brief : Create PVR content identifier given program id and PPS uri. */
PPM_INT_STATUS PPM_DP_UTIL_CreatePPS_PVRCI(
                                uint8_t                        *uri,
                                uint32_t                        prog_id,
                                uint8_t                        *content_identifier);

/* @brief : Get program id for given IP locator */
PPM_INT_STATUS PPM_DP_UTIL_GetProgIDFromIpProgID(ULONG ip_prog_id,
                                                 ULONG *program_id);
#endif /* _PPM_UTIL_H_ */
