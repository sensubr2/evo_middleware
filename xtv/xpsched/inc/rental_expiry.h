/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: Management of ppv rental expiration time feature.
	 The expiration time is set by setting the property E_PPVMAN_PROP_EXPIRATION_TIME for that event.
	 If this property is set to 0, that means this ppv program never expires.

  ===========================================================================
  VSS file:    $Workfile: Rental_Expiry.h $    $Revision: 1 $
  VSS last change:    $Author: karthikg $    $Date: 7/29/10 5:31p $    $Modtime: 7/19/10 4:30p $
  
\*****************************************************************************/

#ifndef RENTAL_EXPIRY_H
#define RENTAL_EXPIRY_H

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
PUBFUNC XSTATUS RENTAL_EXPIRY_Term(void);
/*!<
  \Description: Terminate rental EXPIRY module.
  \Parameters: 
      \- void : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
/**  @brief Notifies rental Expiry that device is going to disconnected
  *
  *  @param[in] hDevice the device handle
  *  @param[in] reason
  *  @param[in] cb_func
  *  @param[in] compTag
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  */
PUBFUNC XSTATUS RENTAL_EXPIRY_StopDeviceActivity(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice,
										  XSTOP_DEVICE_REASON reason,
										  XINIT_STOP_DEVICE_CALLBACK cb_func,
										  XULONG compTag);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Commands rental Expiry to enter LIVE/PVR mode.
  *         This API will be called after for each device the was a call to
  *			RENTAL_EXPIRY_StopDeviceActivity, and thus nothing needs to be done here.
  *
  *  @param[in] mode LIVE/PVR mode.
  *  @param[in] action PREPARE/RUN.
  *  @param[in] cb_func
  *  @param[in] compTag
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  */
PUBFUNC XSTATUS RENTAL_EXPIRY_EnterMode(XSYSTEM_MODE_BITMASK mode,
								 XSYSTEM_MODE_ACTION action,
								 XINIT_CHANGE_MODE_CALLBACK cb_func,
								 XULONG compTag);
/*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RENTAL_EXPIRY_TimeArrived (void);
/*!<
  \Description: When time arrives start removing expired ppvman programs.
  \Parameters: 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RENTAL_EXPIRY_Notify(_in_ E_PSC_EVENT event, _in_ PSC_EVENT_DATA * pEventData);
/*!<
  \Description: Handle notifications relevant to Expiry
  \Parameters: 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RENTAL_EXPIRY_ReceiveMessage(XMSG *msg);
/*!<
  \Description: Handle messages relevant to rental Expiry
  \Parameters: 
      \- msg : The message.
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RENTAL_EXPIRY_Update(void);
/*!<
  \Description: Update the next expired ppv program and set timer
  \Parameters: 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RENTAL_EXPIRY_DeleteExpired(XPPVMAN_LIST_HANDLE ppvman_list_handle,
									PPVMAN_HANDLE Ppvman_handle,
                                    XBOOL *was_deleted);
/*!<
  \Description: Delete an expired ppvman program.
  \Parameters: 
		 In:                                                               
		   cat_handle           Catalog handle.                            
		   prog_handle          Expired program handle.                    
		 Out:                                                              
		   was_deleted          TRUE if program was actually deleted.      
  \Returns: 
\*===========================================================================*/

#endif /* RENTAL_EXPIRY_H */

