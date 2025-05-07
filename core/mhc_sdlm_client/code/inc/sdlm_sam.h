/*****************************************************************************
*  Copyright (c) 2018  : CISCO VIDEO TECHNOLOGIES
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         : MHC SDLM
*  Task/Module Name     : MHC SDLM
*  File Name            : sdlm_sam.h
*  Author               : SHRKAMAT
*  Originated           : 20/01/18
*
*  Description          : MHC SDLM interactions with SAM module ro manage
*                         CMAF package installers
*
******************************************************************************/
#ifndef __INC_SDLM_SAM__
#define __INC_SDLM_SAM__

#ifdef __cplusplus
extern "C" {
#endif

/*============================================================================*/
/*  Definitions                                                               */
/*============================================================================*/
#define XFS_HDD_MODE_NONE           (0)         /*!< Waiting for mode notification from XTV                         */
#define XFS_HDD_MODE_PVR            (1)         /*!< XTV notified mode change to PVR, proceed with SAM calls        */
#define XFS_HDD_MODE_DEGRADED       (2)         /*!< XTV notified mode change to DEGRADED, can't make any SAM calls */

/*!
 *  \brief  Initialize, register with XTV for mode change callbacks
 */
void SDLM_SAM_Init(void);

/*!
 *  \brief  Initilaize in PVR mode
 *          Retrieve directory listing, and notify vsCVT for each installer
 */
SDLM_INT_STATUS SDLM_SAM_PvrModeInit(void);

/*!
 *  \brief  Backbup installer to SAM, this call is exposed over DBus
 */
SDLM_INT_STATUS SDLM_SAM_BackupInstaller(char *crx_path);

/*!
 *  \brief  Handles SDLM_CC_MHCH_EV_BACKUP_INSTALLER event in SDLM
 */
SDLM_INT_STATUS SDLM_SAM_HandleBackupInstallerEvent(char *packageUrl);

/*!
 *  \brief  Detele installer from SAM, this call is exposed over DBus
 */
SDLM_INT_STATUS SDLM_SAM_DeleteInstaller(char *packageUrl);

/*!
 *  \brief  Get current hdd mode
 */
int32_t SDLM_SAM_getHddMode(void);

/*!
 *  \brief  Set current hdd mode
 */
void SDLM_SAM_setHddMode(int32_t mode);

#ifdef __cplusplus
}
#endif

#endif      /* __INC_SDLM_SAM__ */

