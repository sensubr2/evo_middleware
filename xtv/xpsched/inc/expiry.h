/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: Management of PSC expiration time feature.
	 Expiry module is an internal module, responsible for deleting programs
	 after they expire.

  ===========================================================================
  VSS file:    $Workfile: Expiry.h $    $Revision: 8 $
  VSS last change:    $Author: Dtoubian $    $Date: 3/30/04 6:27p $    $Modtime: 3/30/04 2:30p $
  
\*****************************************************************************/

#ifndef EXPIRY_H
#define EXPIRY_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS EXPIRY_Term(void);
/*!<
  \Description: Terminate EXPIRY module.
  \Parameters: 
      \- void : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
/**  @brief Notifies Expiry that device is going to disconnected
  *
  *  @param[in] hDevice the device handle
  *  @param[in] reason
  *  @param[in] cb_func
  *  @param[in] compTag
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  */
PUBFUNC XSTATUS EXPIRY_StopDeviceActivity(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice,
										  XSTOP_DEVICE_REASON reason,
										  XINIT_STOP_DEVICE_CALLBACK cb_func,
										  XULONG compTag);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Commands Expiry to enter LIVE/PVR mode.
  *         This API will be called after for each device the was a call to
  *			EXPIRY_StopDeviceActivity, and thus nothing needs to be done here.
  *
  *  @param[in] mode LIVE/PVR mode.
  *  @param[in] action PREPARE/RUN.
  *  @param[in] cb_func
  *  @param[in] compTag
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  */
PUBFUNC XSTATUS EXPIRY_EnterMode(XSYSTEM_MODE_BITMASK mode,
								 XSYSTEM_MODE_ACTION action,
								 XINIT_CHANGE_MODE_CALLBACK cb_func,
								 XULONG compTag);
/*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS EXPIRY_TimeArrived (void);
/*!<
  \Description: When time arrives start removing expired programs.
  \Parameters: 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS EXPIRY_Notify(_in_ E_PSC_EVENT event, _in_ PSC_EVENT_DATA * pEventData);
/*!<
  \Description: Handle notifications relevant to Expiry
  \Parameters: 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS EXPIRY_ReceiveMessage(XMSG *msg);
/*!<
  \Description: Handle messages relevant to Expiry
  \Parameters: 
      \- msg : The message.
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS EXPIRY_Update(void);
/*!<
  \Description: Update the next expired program and set timer
  \Parameters: 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS EXPIRY_DeleteExpired(XCATHANDLE cat_handle,
									XPROGHANDLE prog_handle,
                                    XBOOL *was_deleted);
/*!<
  \Description: Delete an expired program.
  \Parameters: 
		 In:                                                               
		   cat_handle           Catalog handle.                            
		   prog_handle          Expired program handle.                    
		 Out:                                                              
		   was_deleted          TRUE if program was actually deleted.      
  \Returns: 
\*===========================================================================*/

PUBFUNC XSTATUS EXPIRY_XCLIENT_Notify(_in_ XCLIENT_notifyParams *params);


#endif
