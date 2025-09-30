/*****************************************************************************\
Copyright (C) 2007  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================
\Purpose:

	Content Transfer Manager is a generic component responsible for management of
	moving content in and out of the PVR system. It uses ImpExp XTV interface for
	communication with the XTV, and uses File Transfer component for data transfer.

	Terms:

	CONTENT : Data that can be imported to the XTV system. Supported data types
	are content stream (henceforth called 'stream') and content metadata (henceforth
	called 'metadata').

	NFF : NDS File Format. A single file that contains both stream data and
	its associated metadata.

	DOWNLOAD : Importing content of a specific type to the PVR, i.e. importing
	stream or importing metadata.

	TRANSFER : A context which encapsulates a contiguous transfer of content.
	Notifications regarding the download state are provided through callbacks
	registered by the CTM clients.

	SESSION : A CTM Session provides a context in which stream and metadata
	transfer is executed, based on the location of a NFF file. The session
	provides an interface for management of multiple transfer requests.

\*****************************************************************************/

#ifndef __CTM_CONTROL_H__
#define __CTM_CONTROL_H__


/*****************************************************************************\
\Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "xtvtypes.h"
#include "xi64api.h"
#include "xtv1_037.h" /* ImpExp uses XPROGRAM_ID */
#include "xtvser_common.h" /* ImpExp uses XMSG */
#include "ctm_common.h"
#include "impexp.h"

/*****************************************************************************\
\Definitions
\*****************************************************************************/
#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/*! @brief Handle to a parameter bag used for opening sessions with the CTM */
typedef XULONG CTM_SESSION_PARAMS_HANDLE;
/*! @brief Illegal CTM session parameter bag handle */
#define CTM_SESSION_PARAMS_HANDLE_ILLEGAL	(0xFFFFFFFF)

/*! @brief Handle to a parameter bag used for content transfer */
typedef XULONG CTM_TRANSFER_PARAMS_HANDLE;
/*! @brief Illegal content transfer parameter bag handle */
#define CTM_TRANSFER_PARAMS_HANDLE_ILLEGAL	(0xFFFFFFFF)


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/**
	@brief Initializes the CTM component: opens queue, creates task,
	initializes and runs the CTM.

	@return XSTATUS_OK if the operation completed successfully.
	@return Other XSTATUS values if an error occurred.
*/
XSTATUS CTM_Run(void);
/*===========================================================================*/

/*===========================================================================*/
/**
	@brief Performs clean up of the CTM component

	@return XSTATUS_OK if the operation completed successfully
	@return Other XSTATUS values if an error occurred.
*/
XSTATUS CTM_Shutdown(void);
/*===========================================================================*/

/*===========================================================================*/
/**
	@brief Initializes the CTM component.

	@return XSTATUS_OK if the operation completed successfully.
	@return Other XSTATUS values if an error occurred.
*/
XSTATUS CTM_Init(void);
/*===========================================================================*/

/*===========================================================================*/
/**
  @brief Start specific mode in CTM

  @param[in] mode	The required mode to start
  @param[in] action	The required action
  @param[in] cb     A callback function to call at completetion, in case this EnterMode function is asynchronous.
  @param[in] tag	Should be sent as a parameter to the above cb. For the caller-use.

  @return  XSTATUS_OK  Upon successful completion.
  @return  Other XSTATUS value if an error occurred.
*/
XSTATUS CTM_EnterMode(
	_in_	XSYSTEM_MODE_BITMASK	mode,
	_in_	XSYSTEM_MODE_ACTION 	action,
	_in_	XINIT_CHANGE_MODE_CALLBACK cb, 
	_in_	XULONG tag);
/*===========================================================================*/

/*===========================================================================*/
/**
  @brief Stop activity on a specific device

  @param[in] hDevice	The stopped device
  @param[in] reason		The reason for stopping the device
  @param[in] cb			A callback function to call at completetion, in case this StopDeviceActivity function is asynchronous.
  @param[in] tag		Should be sent as a parameter to the above cb. For the caller-use.

  @return  XSTATUS_OK  Upon successful completion.
  @return  Other XSTATUS value if an error occurred.
*/
XSTATUS CTM_StopDeviceActivity(
	_in_	XDEVMAN_LOGICAL_DEVICE_HANDLE	hDevice,
	_in_	XSTOP_DEVICE_REASON				reason,
	_in_	XINIT_STOP_DEVICE_CALLBACK		cb_func,
	_in_	XULONG							compTag);
/*===========================================================================*/


/*===========================================================================*/
/**
	@brief Creates a parameter bag used for creating a session with the CTM.

	The caller of this function must release the parameter bag with CTM_SessionParamsDestroy()
	when it is no longer required.

	@param[out] pSessionParams Unique handle to the newly created parameter bag
	@return XSTATUS_OK Upon successful completion.
	@return CTM_ERR_CANT_ALLOCATE In case that CTM cannot allocate a new parameter bag.
	@return Other XSTATUS values if an error occurred.

	@see CTM_SessionCreate()
	@see CTM_SessionParamsDestroy()
*/
XSTATUS CTM_SessionParamsCreate(CTM_SESSION_PARAMS_HANDLE *pSessionParams);
/*===========================================================================*/


/*===========================================================================*/
/**
	@brief Releases a previously created session parameter bag.

	@param[in] sessionParams Handle of parameter bag to be released
	@return XSTATUS_OK Upon successful completion.
	@return CTM_ERR_INVALID_HANDLE In case the parameter bag is not a valid handle
	@return Other XSTATUS values if an error occurred.
	@post Handle becomes illegal.
	@see CTM_SessionParamsCreate()
*/
XSTATUS CTM_SessionParamsDestroy(CTM_SESSION_PARAMS_HANDLE sessionParams);
/*===========================================================================*/


/*===========================================================================*/
/**
	@brief Set an ImpExp session handle in the parameter bag.
	Overrides the previous ImpExp handle set in the bag.

	@param[in] sessionParams Handle of parameter bag to set the value in
	@param[in] impexpSession Handle to open the Import-Export session object
	@return XSTATUS_OK Upon successful completion.
	@return CTM_ERR_INVALID_HANDLE In case the parameter bag is not a valid handle
	@return CTM_ERR_INVALID_PARAMS In case the ImpExp handle is invalid.
	@return Other XSTATUS values if an error occurred.
	@see CTM_SessionParamsCreate()
*/
XSTATUS CTM_SessionParamsSetImpExpHandle(CTM_SESSION_PARAMS_HANDLE sessionParams,
		IMPEXP_HANDLE impexpSession);
/*===========================================================================*/

/*===========================================================================*/
/**
	@brief Set a transfer request url in given parameter bag.
	Overrides the previously set transfer request handle in the bag.

	@param[in] sessionParams Handle of parameter bag to set the value in
	@param[in] pUrl Location of an NFF file represented as a null terminated string.
	@return XSTATUS_OK Upon successful completion.
	@return CTM_ERR_INVALID_HANDLE In case the parameter bag is not a valid handle
	@return CTM_ERR_INVALID_PARAMS In case the URL is invalid.
	@return Other XSTATUS values if an error occurred.
	@see CTM_SessionParamsCreate()
*/
XSTATUS CTM_SessionParamsSetTransferRequestUrl(CTM_SESSION_PARAMS_HANDLE sessionParams,
		char const *pUrl);
/*===========================================================================*/


/*===========================================================================*/
/**
	@brief Constructs a new session object.
	Sessions that are no longer in use must be released via CTM_SessionClose().

	@param[in] sessionParams Handle of parameter bag where information required for session
							 creation was set.
	@param[out] pSession Unique handle to the new session object.
	@return XSTATUS_OK upon successful completion.
	@return CTM_ERR_INVALID_HANDLE In case the parameter bag handle is invalid
	@return CTM_ERR_INVALID_PARAMS In case the parameter bag contains wrong data.
	@return CTM_ERR_CANT_ALLOCATE CTM cannot create a new session
	@return Other XSTATUS values if an error occurred.

	@pre Caller has set required values in the parameter bag.
	Mandatory parameters: CTM_SetImpExpHandle() ; CTM_SetTransferRequestUrl();
	Optional parameters: <empty>
*/
XSTATUS CTM_SessionCreate(CTM_SESSION_PARAMS_HANDLE sessionParams,
        CTM_SESSION_HANDLE *pSession);
/*===========================================================================*/

/*===========================================================================*/
/**
	@brief Closes the session with the CTM.

	@param[in] session handle to the CTM session
	@return XSTATUS_OK If session was closed successfully.
	@return CTM_ERR_INVALID_HANDLE In case the session handle is invalid.
	@return Other XSTATUS values if an error occurred.

	If the session has an active content transfer (see definitions in header of this file)
	it is illegal to close it.

	@post Session handle becomes illegal.
 */
XSTATUS CTM_SessionClose(CTM_SESSION_HANDLE session);
/*===========================================================================*/


/*===========================================================================*/
/**
	@brief Creates a parameter bag used for starting a content transfer.

	The caller of this function must release the parameter bag with
	CTM_TransferParamsDestroy() when it is no longer required.

	@param[out] pTransferParams Unique handle to the newly created parameter bag
	@return XSTATUS_OK Upon successful completion.
	@return CTM_ERR_CANT_ALLOCATE In case that CTM Cannot allocate a new parameter bag.
	@return Other XSTATUS values if an error occurred.

*/
XSTATUS CTM_TransferParamsCreate(CTM_TRANSFER_PARAMS_HANDLE *pTransferParams);
/*===========================================================================*/

/*===========================================================================*/
/**
	@brief Releases a previously created content transfer parameter bag.

	@param[in] transferParams Handle of parameter bag to be released
	@return XSTATUS_OK Upon successful completion.
	@return CTM_ERR_INVALID_HANDLE In case the parameter bag is not a valid handle
	@return Other XSTATUS values if an error occurred.
	@post Handle becomes illegal.
	@see CTM_SessionParamsCreate()
*/
XSTATUS CTM_TransferParamsDestroy(CTM_TRANSFER_PARAMS_HANDLE transferParams);
/*===========================================================================*/

/*===========================================================================*/
/**
	@brief Initiates content transfer - downloads files from an external source and imports it
	into the PVR system. If a requirement to support upload will be introduced in the future
	then transfer type will be added to the transfer parameter bag.
	Notifications regarding the download status are passed through the CTM_LISTENER_STATE_NOTIFY mechanism.

	Download of a specific content type can be performed only once per session,
	i.e. this function call has an effect only the first time it is called per
	content type. All of the following function calls are considered an error.
	In order to resume a download the current session should be closed, and
	the download resumption should be performed in a new session.

	@param[in] session Handle to the CTM session object
	@param[in] type Type of content to be downloaded
	@param[in] transferParams Handle of parameter bag where information required
			   for download was set.
	@param[out] pTransfer Handle to the transfer context, to identify a specific
			   transfer within the session.
	@return XSTATUS_OK If download can be started.
	@return CTM_ERR_INVALID_HANDLE In case the session handle is invalid.
	@return CTM_ERR_INVALID_PARAMS In case component type is invalid
	@return Other XSTATUS values if an error occurred.

	 This function is asynchronous - E_CTM_EV_TRANSFER_STARTED will be sent to the session client when download had started.

	@see CTM_SessionCreate()
*/
XSTATUS CTM_SessionTransferStart(CTM_SESSION_HANDLE session, CTM_CONTENT_TYPE type, CTM_TRANSFER_PARAMS_HANDLE transferParams,
		CTM_TRANSFER_HANDLE *pTransfer);
/*===========================================================================*/


/*===========================================================================*/
/**
	@brief Stops the specified content transfer.
	The stop operation is asynchronous, the status of the transfer will be updated
	via CTM_LISTENER_STATE_NOTIFY.

	It is considered an error to call this function of the transfer has already stopped, i.e.
	CTM has notified its transfer listeners with E_CTM_EV_TRANSFER_COMPLETE or
	E_CTM_EV_TRANSFER_ERROR with regards to the transfer.
	Consecutive calls to this function for a specific transfer are considered an error.

	@param[in] session Handle to the CTM session object with the transfer to stop.
	@param[in] transfer	Handle to the content transfer context to stop.
	@return XSTATUS_OK If stop request processing began successfully.
	@return CTM_ERR_INVALID_HANDLE In case the session handle is invalid.
	@return CTM_ERR_TRANSFER_NOT_RUNNING in case the transfer is already stopped or didn't start.
	@return Other XSTATUS values if an error occurred.
	@pre CTM_SessionTransferStart() was called.
*/
XSTATUS CTM_TransferStop(CTM_TRANSFER_HANDLE transfer);
/*===========================================================================*/

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* __CTM_CONTROL_H__ */
