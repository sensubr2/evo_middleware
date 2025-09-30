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
*  File Name            : pvr_access.h
*  Author               :
*  Originated           :
*
*  Description          :
*
******************************************************************************/
#ifndef _PVR_ACCESS_H_
#define _PVR_ACCESS_H_

/*****************************************************************************
 *  Function Name : PVR_InitAccess
 *****************************************************************************/
 /*!
 *  \brief          This interface will init PVR access
 *
 *  \return         Returns the status of the request
 *                  DP_API_STATUS_OK - Request executed successfully.
 *                  DP_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
SYSTEM_STATUS PVR_InitAccess(void);

/*****************************************************************************
 *  Function Name : PVR_AcquireDBAccess
 *****************************************************************************/
 /*!
 *  \brief          This interface will access control
 *
 *  \return         Returns the status of the request
 *                  DP_API_STATUS_OK - Request executed successfully.
 *                  DP_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
SYSTEM_STATUS PVR_AcquireDBAccess(DBC_DB_ACCESS_TYPE access_type);


/*****************************************************************************
 *  Function Name : PVR_ReleaseDBAccess
 *****************************************************************************/
 /*!
 *  \brief          This interface will release control
 *
 *  \return         Returns the status of the request
 *                  DP_API_STATUS_OK - Request executed successfully.
 *                  DP_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
 SYSTEM_STATUS PVR_ReleaseDBAccess(DBC_DB_ACCESS_TYPE access_type);
#ifdef PPVR_SERIES_SUPPORTED

/*****************************************************************************
 *  Function Name : PVR_SignupAcquireDBAccess
 *****************************************************************************/
 /*!
 *  \brief          This interface will access control
 *
 *  \return         Returns the status of the request
 *                  DP_API_STATUS_OK - Request executed successfully.
 *                  DP_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
SYSTEM_STATUS PVR_SignupAcquireDBAccess(DBC_DB_ACCESS_TYPE access_type);


/*****************************************************************************
 *  Function Name : PVR_SignupReleaseDBAccess
 *****************************************************************************/
 /*!
 *  \brief          This interface will release control
 *
 *  \return         Returns the status of the request
 *                  DP_API_STATUS_OK - Request executed successfully.
 *                  DP_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
SYSTEM_STATUS PVR_SignupReleaseDBAccess(DBC_DB_ACCESS_TYPE access_type);
#endif /* PPVR_SERIES_SUPPORTED */


/*****************************************************************************
 *  Function Name : PVR_ReminderAcquireDBReadAccess
 *****************************************************************************/
 /*!
 *  \brief          This interface will access control
 *
 *  \return         Returns the status of the request
 *                  DP_API_STATUS_OK - Request executed successfully.
 *                  DP_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
SYSTEM_STATUS PVR_ReminderAcquireDBReadAccess();


/*****************************************************************************
 *  Function Name : PVR_ReminderReleaseDBAccess
 *****************************************************************************/
 /*!
 *  \brief          This interface will release control
 *
 *  \return         Returns the status of the request
 *                  DP_API_STATUS_OK - Request executed successfully.
 *                  DP_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
SYSTEM_STATUS PVR_ReminderReleaseDBAccess(DBC_DB_ACCESS_TYPE access_type);


SYSTEM_STATUS DP_DB_AcquireDBAccess(DBP_DB_TYPE db_type, DBC_DB_ACCESS_TYPE  access_type);

SYSTEM_STATUS DP_DB_ReleaseDBAccess(DBP_DB_TYPE db_type, DBC_DB_ACCESS_TYPE  access_type);

#endif /* _PVR_ACCESS_H_ */

