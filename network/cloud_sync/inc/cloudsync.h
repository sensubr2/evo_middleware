/*****************************************************************************
*  Copyright (c) 2013       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Cloud sync
*  Task/Module Name    : cloud sync
*  File Name           : cloud_sync.h
*  Author              : Megha G
*  Originated          : 16th dec 2018
*
*  Description         : This file provides the interfaces for creation of threadpool
*                   to be used for background activities for instance syncing to cloud
******************************************************************************/

#ifndef CLOUDSYNC_H_
#define CLOUDSYNC_H_




#define CLOUDSYNC_STRING_LENGTH_8B            8
#define CLOUDSYNC_STRING_LENGTH_16B           16
#define CLOUDSYNC_STRING_LENGTH_32B           32
#define CLOUDSYNC_STRING_LENGTH_64B           64
#define CLOUDSYNC_STRING_LENGTH_128B          128
#define CLOUDSYNC_STRING_LENGTH_256B          256
#define CLOUDSYNC_STRING_LENGTH_1024B         1024




/**  @brief Cloud Sync Component Initialization
  *  @param[in] none
  *  @retval SYSTEM_STATUS_OK - Upon success.
  *  @retval SYSTEM_STATUS_NOT_OK - Otherwise.
  *  Request the component initialize its memory pool, thread pool
  */
SYSTEM_STATUS CLOUD_SYNC_Init(void);


/**  @brief Cloud Sync Component Termination
  *  @param[in] none
  *  @retval None.
  *  Request the component terminate its memory pool, thread pool, context
  */
void CLOUD_SYNC_Term(void);


/**  @brief Cloud Sync pvr mode changed
  *  @param[in] pvr mode
  *  @retval None.
  *  Pvr mode change notification
  */
void CLOUD_SYNC_PvrModeChanged(uint32_t new_mode);

/**  @brief Cloud Sync FTI SetUp
  *  @param[in] none
  *  @retval None.
  *  FTI SetUp Done Notification
  */
void CLOUD_SYNC_NotifyFTIDone(void);

/******************************************************************************
 *  Function Name : CLOUD_SYNC_DeploymentModeSynced
 *****************************************************************************/
 /*!
 *  \brief        This function provides an interface to the client to
 *                get notified about any changes in deployment mode
 *
 *  \param[IN]      None
 *
 *  \param[OUT]     None
 *
 *  \return      None
 *
 *  \pre            Cloud sync module is initialized
 *
 *  \post           All clients interested in getting the deployment mode
 *                  change notification are notified.
 *
 *****************************************************************************/
void CLOUD_SYNC_DeploymentModeSynced(void);


#endif /* !CLOUDSYNC_H_ */

