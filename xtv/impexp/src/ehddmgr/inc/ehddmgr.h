/*****************************************************************************
*  Copyright (c) 2003  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        	:
*  Task/Module Name   	: EHDDMGR
*  File Name           	: eHDDMgr.h
*  Author              		: Sahana Vadwa
*  Creation Date       	:
*  Description        	 	: Internal Interface exposed by EHDDMGR
*
******************************************************************************/

#ifndef __eHDDMGR_H_
#define __eHDDMGR_H_

#include "xtvtypes.h"
#include "xtvser_common.h"
#include "x37_common.h"
#include "x37_xdevman.h"
#include "xdevman_xtv.h"
#include "x37_ehddmgr.h"
#include "xquota.h"
#include "pscser_common.h"

#define eHDDMGR_MAX_CLIENTS				10
#define eHDDMGR_CLIENT_NAME				"eHDDMGR"
#define eHDDMGR_MAX_DEVICES				2
#define eHDDMGR_MAX_DEVICE_WAIT_TIME 	120000
#define eHDDMGR_CLIENT_NOT_FOUND			2
#define eHDDMGR_MAX_NAME_LEN 			20
#define	eHDDMGR_TOP_MOST_ITEM			0
#define eHDDMGR_DEFAULT_TRANSFER_PCT	60
#define eHDDMGR_DSC_THRESHOLD_DURATION	9000/*2.5*60*60*/

typedef enum _E_eHDDMGR_MSG_TYPE 
{
	E_eHDDMGR_MSG_TYPE_ACTIVATION = XNOTIFY_TYPE_eHDDMGR_RANGE_START,
	E_eHDDMGR_MSG_TYPE_TX_PREPARE,	
	E_eHDDMGR_MSG_TYPE_TX_START,
	E_eHDDMGR_MSG_TYPE_TX_STARTED,	
	E_eHDDMGR_MSG_TYPE_TX_STOP,	
	E_eHDDMGR_MSG_TYPE_TX_ABORTED,
	E_eHDDMGR_MSG_TYPE_TX_COMPLETED,
	E_eHDDMGR_MSG_TYPE_TX_IN_PROGRESS,
	E_eHDDMGR_MSG_TYPE_TX_EVT_PLAY_STOPPED,
	E_eHDDMGR_MSG_TYPE_TX_ERROR_OCCURED,
	E_eHDDMGR_MSG_TYPE_LAST
} E_eHDDMGR_MSG_TYPE;

typedef enum eHDDMGR_TRANSFER_MODE_
{
	eHDDMGR_TRANSFER_MODE_NONE = -1,
	eHDDMGR_TRANSFER_MODE_AUTO,
	eHDDMGR_TRANSFER_MODE_MANUAL,
	eHDDMGR_TRANSFER_MODE_LAST
} eHDDMGR_TRANSFER_MODE;

typedef enum eHDDMGR_DISK_ACTIVATION_TYPE_
{
	eHDDMGR_DISK_ACTIVATION_NONE = 1,
	eHDDMGR_DISK_ACTIVATION_PREPARE,
	eHDDMGR_DISK_ACTIVATION_EXECUTE,
	eHDDMGR_DISK_ACTIVATION_LAST
} eHDDMGR_DISK_ACTIVATION_TYPE;

typedef enum eHDDMGR_CONFLICT_HANDLER_ACTION_
{
	eHDDMGR_CONFLICT_HANDLER_NONE = -1,
	eHDDMGR_CONFLICT_HANDLER_CHECK_FOR_DSC,
	eHDDMGR_CONFLICT_HANDLER_RESOLVE_DSC,
	eHDDMGR_CONFLICT_HANDLER_LAST
} eHDDMGR_CONFLICT_HANDLER_ACTION;

typedef enum  eHDDMGR_POST2TASK_
{
	eHDDMGR_POST2NONE = -1,
	eHDDMGR_POST2PSCTASK,
	eHDDMGR_POST2XINITBGTASK,	
	eHDDMGR_POST2LAST

}eHDDMGR_POST2TASK;

typedef struct eHDDMGR_CLIENT_INFO_
{
	XBOOL		isUsed;		/* flag to mark if this entry is used */
	XCHAR		clientName[eHDDMGR_MAX_NAME_LEN];		/* client name - for debug purposes */
	eHDDMGR_NOTIFY_CALLBACK	notifyFunc;		/* client notify function */
	void	* clientData;		/* client data for notify function */
       XCLIENT_ID clientID;		/* Client id. XClient component uses the ID to route the notification */
} eHDDMGR_CLIENT_INFO;

typedef struct eHDDMGR_CONFLICT_HANDLER_PARAMS_
{
	eHDDMGR_CONFLICT_HANDLER_ACTION action;
	XQUOTA_PART_HANDLE quotaPartHndl; 
	XPROGRAM_ID progId;
	XRCM_CONFLICT_HANDLE conflictHandle;
	XBOOL	isConflictExists;
	XDEL_MODE 	deletionMode;
} eHDDMGR_CONFLICT_HANDLER_PARAMS;

/*****************************************************************************\
  \Function prototypes
\*****************************************************************************/
PUBFUNC XSTATUS eHDDMGR_Init ( void );
PUBFUNC XSTATUS eHDDMGR_Term ( void );

PUBFUNC	XSTATUS eHDDMGR_Notify ( _in_  E_PSC_EVENT event,
								  _in_ PSC_EVENT_DATA * pEventData );
PUBFUNC XSTATUS eHDDMGR_ProcessMsg ( 
								_in_ XULONG msg_Id, 
								_in_ XMESSAGE_INFO* msgRecv );
PUBFUNC XSTATUS eHDDMGR_GetActiveSessionCount ( _out_ XUSHORT* noOfSessions);
PUBFUNC XSTATUS eHDDMGR_StopActiveSessions ( void );
PUBFUNC	void eHDDMGR_SetTransferMode ( eHDDMGR_TRANSFER_MODE modeofTransfer );
/*=========================================================================*/
/**	@brief API call from Xinit to start de-activation of eHDD
*	@param[in] deviceHandle. The XDEVMAN_LOGICAL_DEVICE_HANDLE of the connected eHDD.
*	@param[out]
*	@param[in,out]
*	@return XSTATUS. Status of the api call.
*	@comments 
**/
PUBFUNC XSTATUS eHDDMGR_StopDeviceActivity( 
									_in_	XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice,
									_in_	XSTOP_DEVICE_REASON reason, 
									_in_	XINIT_STOP_DEVICE_CALLBACK cb_func, 
									_in_	XULONG compTag );

#endif /*__eHDDMGR_H_*/ 

