/*****************************************************************************
*  Copyright (c) 2017  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : EVO MDM
*  Task/Module Name    : Task Interfaces Implementation
*  File Name           : enc_task.h
*  Author              : Satish Ambati
*  Originated          :
*
*  Description         : Implementation of Task interfaces.
*
******************************************************************************/

#ifndef _ENCTASK_H_
#define _ENCTASK_H_

/*!
 *\brief  ENC Events Base Value
 */
#define ENC_EVENT_BASE                          (0xA0000000U)

/*!
 *  \brief  Event for Poster acquired notification.
 */
#define ENC_EVENT_POSTER_NOTIFY                 (ENC_EVENT_BASE + 0x00000001U)

/*!
 *  \brief  Event for handling the housekeeping job.
 */
#define ENC_EVENT_HOUSEKEEPING_WAKEUP           (ENC_EVENT_BASE + 0x00000002U)

/*!
 *  \brief  Event for storage related notification.
 */
#define ENC_EVENT_RELEASE_DISK_ACCESS           (ENC_EVENT_BASE + 0x00000003U)

/*!
 *  \brief  Max event notify payload for ENC
 */
#define ENC_MAX_PAYLOAD_SIZE                    (500)

typedef struct _ENC_PL_EVENT_POSTER_NOTIFY_
{
    char  media_url[ENC_MAX_FILE_PATH_LENGTH];
    char existing_file_name[ENC_SERVICE_LOGO_TOC_MAX_URL_LEN];
    UBYTE slot_indx;
    UBYTE pid;
    UBYTE asset_type;
} ENC_PL_EVENT_POSTER_NOTIFY;

typedef struct _ENC_PL_EVENT_HOUSEKEEPING_
{
    ULONG quota_reached;
} ENC_PL_EVENT_HOUSEKEEPING;

typedef struct _ENC_PL_EVENT_RELEASE_DISK_ACCESS_
{
    uint32_t mdm_storage_state;
} ENC_PL_EVENT_RELEASE_DISK_ACCESS;

/*****************************************************************************
 *  Function Declarations
 *****************************************************************************/

/* @brief : This function will initalize the ENC task */
MDM_ENC_STATUS ENC_TaskInit(void);

/* @brief : This function will create ENC Queue */
MDM_ENC_STATUS ENC_CreateQueue(void);

/* @brief : This function will create ENC task. */
MDM_ENC_STATUS ENC_CreateTask(void);

/* @brief : This function will create ENC TOC DB. */
MDM_ENC_STATUS ENC_HandleCreateTOC(void);

/* @brief : This function will post event to ENC task. */
MDM_ENC_STATUS ENC_PostEventToEncTask(uint32_t                        event,
                                     const void*                     payload,
                                     uint32_t                        payload_length);

/* @brief : This function fetch the poster name from the absolute path. */
void ENC_ExtractModuleName(char * media_url,
                           char * module_name);

#endif /* _ENCTASK_H_ */

