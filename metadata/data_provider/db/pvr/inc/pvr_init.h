/*****************************************************************************
*  Copyright (c) 2010  : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         :
*  Task/Module Name     :
*  File Name            : pvr_init.h
*  Author               :
*  Originated           :
*
*  Description          :
*
******************************************************************************/
#ifndef _PVR_INIT_H_
#define _PVR_INIT_H_

typedef struct _STOP_DEVICE_ACTIVITY_INFO{
    USHORT old_state;
    XULONG xtv_user_handle;
    XULONG xtv_deviceman_handle;
    XULONG xtv_device_handle;
    XULONG stop_reason;
} STOP_DEVICE_ACTIVITY_INFO;
/*****************************************************************************
 *  Function Name : DBP_Init
 *****************************************************************************/
 /*!
 *  \brief          This interface will Init PVR module
 *
 *  \return         Returns the status of the request as SYSTEM_STATUS.
 *                  possible values are
 *                  DP_API_STATUS_OK - Request executed successfully.
 *                  DP_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
SYSTEM_STATUS DBP_Init(void);

#if defined (FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM) || defined (ENABLE_CDVR_CACHE_SUPPORT)
/******************************************************************************
*  Function Name : PVR_CreateQueue
******************************************************************************/
/*!
*  \brief         This function will create PVR Queue.
*
*  \param[in]     None
*  \param[out]    None
*
*  \return        DP_API_STATUS_OK - successful
*                 DP_API_STATUS_NOT_OK - failure
******************************************************************************/
SYSTEM_STATUS PVR_CreateQueue(void);

/******************************************************************************
*  Function Name : PVR_DestroyQueue
******************************************************************************/
/*!
*  \brief         This function will destroy PVR Queue.
*
*  \param[in]     None
*  \param[out]    None
*
*  \return        DP_API_STATUS_OK - successful
*                 DP_API_STATUS_NOT_OK - failure
******************************************************************************/
SYSTEM_STATUS PVR_DestroyQueue(void);

/******************************************************************************
*  Function Name : PVR_CreateTask
******************************************************************************/
/*!
*  \brief         This function will create PPM task.
*
*  \param[in]     None
*  \param[out]    None
*
*  \return        DP_API_STATUS_OK - successful
*                 DP_API_STATUS_NOT_OK - failure
******************************************************************************/
SYSTEM_STATUS PVR_CreateTask(void);

/******************************************************************************
*  Function Name : PVR_DestroyTask
******************************************************************************/
/*!
*  \brief         This function will destroy PPM task.
*
*  \param[in]     None
*  \param[out]    None
*
*  \return        DP_API_STATUS_OK - successful
*                 DP_API_STATUS_NOT_OK - failure
******************************************************************************/
SYSTEM_STATUS PVR_DestroyTask(void);

#endif /* FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM || ENABLE_CDVR_CACHE_SUPPORT */


#endif /* _PVR_INIT_H_ */

