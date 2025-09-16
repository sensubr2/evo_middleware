/*****************************************************************************\
Copyright (c) NDS Limited 2005

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
/*****************************************************************************\
 \Purpose: eHDDMGR part of XTT037 interface for XTV Services
\*****************************************************************************/

#ifndef _X37_eHDDMGR_H_
#define _X37_eHDDMGR_H_

#ifdef __cplusplus
extern "C" {
#endif

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xtvtypes.h"
#include "x37_common.h"

/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define E_eHDDMGR_NOTIFY_eHDD_ACTIVITY (E_eHDD_ACTIVITY_NOTIFY_RANGE_START)		/* eHDD activity Notify Event*/

typedef enum eHDD_ACTIVATION_STATE_
{
	eHDD_ACTIVITY_ACTIVATION_START 		= 0x00,	/* New eHDD activation started */
	eHDD_ACTIVITY_GHOST_CLEANUP_START 	= 0x01,	/* eHDD ghost event cleanup started */
	eHDD_ACTIVITY_CATALOG_SYNC_START	= 0x02,	/* catalog sync started for eHDD*/
	eHDD_ACTIVITY_ACTIVATION_COMPLETE	= 0x03,	/* eHDD activated, ready for use*/
	eHDD_ACTIVITY_DEACTIVATION_START	= 0x04,	/* New eHDD deactivation started */
	eHDD_ACTIVITY_CATALOG_UNSYNC_START	= 0x05,	/* Catalog unsync started for eHDD */
	eHDD_ACTIVITY_DEACTIVATION_COMPLETE	= 0x06,	/* eHDD deactivated, not available for use*/
	eHDD_ACTIVITY_ACTIVATION_ERROR		= 0x07,	/* Error occurred during activation */
	eHDD_ACTIVITY_DEACTIVATION_ERROR	= 0x08,	/* Error occurred during deactivation */	
	eHDD_ACTIVITY_LAST      			
} eHDD_ACTIVATION_STATE;
	
typedef enum eHDD_TRANSFER_STATUS_
{
	eHDD_TRANSFER_NONE			= -1,
	eHDD_TRANSFER_STARTED 		= 0x00,	/* Transfer of Content started */
	eHDD_TRANSFER_INPROGRESS 	= 0x01,	/* Content transfer is in progress */
	eHDD_TRANSFER_COMPLETED		= 0x02,	/* Transfer is completed */
	eHDD_TRANSFER_INTERRUPTED	= 0x03, /* Transfer is interrupted */
	eHDD_TRANSFER_LAST
} eHDD_TRANSFER_STATUS;

typedef enum _eHDD_ACTION_
{
	e_Activate_eHDD = 0,
	e_Deactivate_eHDD
} eHDD_ACTION;


typedef XULONG eHDDMGR_ID;
typedef XULONG eHDDMGR_CLIENT_ID;
#define eHDDMGR_ILLEGAL_ID 	(0xffffffff) /*!< @brief eHDDMgr ID illegal value */

/* notify callback function with eHDD activity data */
typedef void (*eHDDMGR_NOTIFY_CALLBACK) (eHDDMGR_CLIENT_ID clientId,XLONG activityType,\
											void* payLoad1,void* payLoad2);

/* no notify callback function id - for clients that do not want notifications */
#define eHDDMGR_NOTIFY_CALLBACK_NONE	((eHDDMGR_NOTIFY_CALLBACK) XNULL)
#define eHDDMGR_NOTIFY_CALLBACK_ACTIVITY (activityType) (eHDD_ACTIVATION_STATE) ((activityType) & 0xff))


/*****************************************************************************\
  \Function Prototypes
\*****************************************************************************/
/*=========================================================================*/
/**	@brief API call from Xinit to start activation of eHDD
*	@param[in] deviceHandle. The XDEVMAN_LOGICAL_DEVICE_HANDLE of the connected eHDD.
*	@param[out]
*	@param[in,out]
*	@return XSTATUS. Status of the api call.
*	@comments 
**/
PUBFUNC XSTATUS eHDDMGR_UseDevice(_in_ XDEVMAN_LOGICAL_DEVICE_HANDLE deviceHandle, _in_ XULONG action);
/*=========================================================================*/
/**	@brief API for registering non-native clients of eHDDMGR
*	@param[in] eHDDClientName. Name of the client registering.
*	@param[out] ehddmgrID. The ID returned to the registered client.
*	@param[in,out]
*	@return XSTATUS. Status of the api call.
*	@comments 
**/
PUBFUNC XSTATUS eHDDMGR_RegisterClient(_in_ XUCHAR* XferClientName, 
										_in_out_ eHDDMGR_CLIENT_ID * xferID);

/*=========================================================================*/
/**	@brief API for registering native clients of eHDDMGR
*	@param[in] eHDDClientName. Name of the client registering.
*	@param[in] notify_func. The callback function for client notifications.
*	@param[out] ehddmgrID. The ID returned to the registered client.
*	@param[in,out]
*	@return XSTATUS. Status of the api call.
*	@comments 
**/
PUBFUNC XSTATUS eHDDMGR_RegisterNativeClient(
							_in_ XUCHAR* XferClientName, 
							_in_ eHDDMGR_NOTIFY_CALLBACK cbknotify, 
							_in_out_ eHDDMGR_CLIENT_ID * xferID);

/*=========================================================================*/
/**	@brief API for un-registering clients of eHDDMGR
*	@param[in] eHDDClientName. Name of the registered client.
*	@param[in] ehddmgrID. The eHDDMGR_ID of the registered client.
*	@param[out]
*	@param[in,out]
*	@return XSTATUS. Status of the api call.
*	@comments 
**/
PUBFUNC XSTATUS eHDDMGR_UnregisterClient(_in_ eHDDMGR_CLIENT_ID xferID);

#ifdef __cplusplus
}
#endif

#endif      /* #ifndef _X37_eHDDMGR_H_ */

