/*****************************************************************************\
  Copyright (C) 2003  : NDS  Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: xsems-handling sems and messages

    CODE STANDARDS - for developer to do:
    1. Fill in function headers
    2. Translate comments to understandable English

  ===========================================================================
  VSS file:    $Workfile: XSEMS.h $    $Revision: 12 $
  VSS last change:    $Author: Dtoubian $    $Date: 3/30/04 6:27p $    $Modtime: 3/30/04 2:34p $

\*****************************************************************************/

#ifndef _XSEMS_H_
#define _XSEMS_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define MAX_SEMS_SIZE 50 /* the maximum amount of entires we can put in SEMS */


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PKGFUNC XSTATUS XSEMS_Init (void);
/*!<
  \Description: Initilize XSEMS
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS XSEMS_Term (void);
/*!<
  \Description: Terminate XSEMS
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS XSEMS_Add (
            _in_ XCATHANDLE     cat_handle ,
            _in_ XPROGHANDLE prog_handle );
/*!<
  \Description: Add event to SEMS (if event exists, delete and re-enter)
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS XSEMS_Delete (
            _in_ XCATHANDLE     cat_handle ,
            _in_ XPROGHANDLE prog_handle );
/*!<
  \Description: Delete Event from SEMS
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS XSEMS_Update (void);
/*!<
  \Description:
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS XSEMS_ReceiveMessage (
            _in_  XMSG  *msg);
/*!<
  \Description: Receive SEMS message
  \Parameters:
      \- msg :
      \- pIsUsed :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS XSEMS_DeleteDissappearIfCatalogFull (void);
/*!<
  \Description: Delete dissappear if catalog is full
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
/**  @brief Notifies XSEMS that device is going to disconnected
  *
  *  @param[in] hDevice the device handle
  *  @param[in] reason
  *  @param[in] cb_func
  *  @param[in] compTag
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  */
PUBFUNC XSTATUS XSEMS_StopDeviceActivity(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice,
										 XSTOP_DEVICE_REASON reason,
										 XINIT_STOP_DEVICE_CALLBACK cb_func,
										 XULONG compTag);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Commands XSEMS to enter LIVE/PVR mode.
  *         This API will be called after for each device the was a call to
  *			XSEMS_StopDeviceActivity, and thus nothing needs to be done here.
  *
  *  @param[in] mode LIVE/PVR mode.
  *  @param[in] action PREPARE/RUN.
  *  @param[in] cb_func
  *  @param[in] compTag
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  */
PUBFUNC XSTATUS XSEMS_EnterMode(XSYSTEM_MODE_BITMASK mode,
								XSYSTEM_MODE_ACTION action,
								XINIT_CHANGE_MODE_CALLBACK cb_func,
								XULONG compTag);
/*===========================================================================*/

#endif /* #ifndef _XSEMS_H_ */
