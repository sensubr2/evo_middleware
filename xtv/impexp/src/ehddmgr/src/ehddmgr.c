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
*  Project Name        		:
*  Task/Module Name    		: eHDDMGR
*  File Name           		: eHDDMgr.c
*  Author              		: Sahana Vadwa
*  Creation Date       		:
*  Description         		: eHDDMGR main file
*
******************************************************************************/

/** @brief system include files*/
#include "xdebug_ng.h"
#include "xdebug_api.h"
#include "xtvser_common.h"
#include "xtv1_037.h"
#include "xinfo.h"
#include "ctlg.h"
#include "xpsched.h"
#include "pscser_common.h"
#include "xinit_int.h"
#include "rcm_proj_defs.h"
#include "rcm_common.h"
#include "xsetup.h"
#include "xutils_common.h"
#include "xinit_bg_task.h"
#include "event.h"
#include "deviceman.h"
/** @brief project include files*/
#include "ehddmgr.h"
#include "ehddmgr_int.h"
#include "ehddmgr_utils.h"
#define eHDDMGR_SET_STAT_IN_USE 	deviceNeedStat = monitorStat = XSTATUS_IN_USE

XDEBUG_DEFINE_VAR(IMPEXP_eHDDMGR)
XDEBUG_DEFINE_FILE("ehddmgr.c", IMPEXP_eHDDMGR)

/** @brief  eHDDMGR clients */
static eHDDMGR_CLIENT_INFO	eHDDMgrClientsList[eHDDMGR_MAX_CLIENTS];
/** @brief eHDDMGR registers with Deviceman & stores the client handle */
static XDEVMAN_USER_HANDLE	eHDDMGR_XdevmanHndl = XDEVMAN_ILLEGAL_HANDLE;
/** @brief Quota handle. Register with Quota for monitoring used space in iHDD  */
static XQUOTA_USER_HANDLE 	eHDDMGR_QuotaClientHndl = XQUOTA_ILLEGAL_HANDLE;
/** @brief For XINIT stop device activity confirmation*/
static XINIT_STOP_DEVICE_CALLBACK		eHDDMGR_xinit_cb_func;
static XDEVMAN_LOGICAL_DEVICE_HANDLE	eHDDMGR_xinit_DevHandle = XDEVMAN_ILLEGAL_HANDLE;
static XDEVMAN_LOGICAL_DEVICE_HANDLE	srcDevLDHandle = XDEVMAN_ILLEGAL_HANDLE,destDevLDHandle = XDEVMAN_ILLEGAL_HANDLE ; 
static XULONG							xinit_eHDDMGR_comp_tag;
/** @brief Transfer session handle*/
static eHDDMGR_SESSION_HANDLE txSessionHandle = (eHDDMGR_SESSION_HANDLE)eHDDMGR_INVALID_SESSION_HANDLE;

/** @brief eHDDMGR xclient id */
static XCLIENT_ID eHDDMgrClientID = XCLIENT_ILLEGAL_ID;
/** @brief Transferable events catalog view */
static XCATHANDLE txViewcatHandle = XCATHANDLE_ILLEGAL;
/** @brief Mode of Transfer Auto/Manual*/
static eHDDMGR_TRANSFER_MODE	txMode = eHDDMGR_TRANSFER_MODE_AUTO;
/** @brief Transfer activity Stop Status*/
static XBOOL bWaitForTx2Complete = XFALSE;
/** @brief to Check eHDD entitlement status */
static XBOOL bIseHddEntitled = XFALSE;
/** @brief to have EGT value */
static XDURATION end_guard_time = XDURATION_NULL;
/** @brief eHDD Disconnected */
static XBOOL iseHDDDisconnection = XFALSE;

	
/** @brief Private Function Prototypes*/
PRVFUNC	XSTATUS	eHDDMGR_PostMsg2Task( XMSG* recvMsg );
PRVFUNC XSTATUS eHDDMGR_DevicePowerNeed ( XBOOL bIsDeviceNeeded );
PRVFUNC XSTATUS eHDDMGR_CatalogSyncUp ( XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, XBOOL isDiskActivation );
PRVFUNC	XSTATUS eHDDMGR_MonitorQuotaForTransfer ( 
									XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, 
									XBOOL bStartMonitoring);
PRVFUNC	XSTATUS eHDDMGR_GetAnItemFromTxQ ( 
									eHDDMGR_TRANSFER_MODE transferMode, 
									XPROGHANDLE *topItemprogHandle,
									XUSHORT noOfEntries,
									XUSHORT	itemIndex );
/*=====================================================================*/
/** @brief Validate if transfer can be triggered/proceed */
/*This API may be made as PUBFUNC and so retain it for future use*/
#if 0
PRVFUNC	XSTATUS eHDDMGR_ValidateTxCriteria ( XBOOL* bIsValid  )
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_ValidateTxCriteria)
	XSTATUS retStat = XSTATUS_OK;
	
	/*Check if ehdd entitlement bit is enabled */
	*bIsValid = bIseHddEntitled;

	XDEBUG_EAPIEXIT_2(0u, "Returning from eHDDMGR_ValidateTxCriteria bIsValid=%d,status = %d",*bIsValid,retStat);
	return retStat;
}
#endif

PRVFUNC	XSTATUS	eHDDMGR_XClientCallback ( XCLIENT_ID client_id, XCLIENT_notifyParams *params )
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_XClientCallback)
	XSTATUS retStat = XSTATUS_OK;

	switch ( params->reason )
	{
		case E_XSETUP_NOTIFY_VALUE_CHANGED:
		{
			switch ( params->identifier )
			{
				case E_XSETUP_PROP_END_RECORD_GUARD_TIME:
				{
					retStat = XSETUP_GetEndRecordGuardTime(&end_guard_time);
					XDEBUG_LOW_REPORT_1(0u,"end_guard_time = %d", end_guard_time );
				}	
				break;
				/*
				 * Whenever entitlement bit is changed, we get xclient notification from  
				 * xsetup about the change and so get the entitlement only at that time.
				 * This is to avoid unnecessary call to xsetup DB for retrieving 
				 * eHDD bit before every transfer. 
				 */
				case E_XSETUP_PROP_FEATURE_SET_BITS:
				{
					retStat = XSETUP_GetEntitlement( XSETUP_FEATURE_EHDD_ENTITLEMENT,&bIseHddEntitled );
					XDEBUG_LOW_REPORT_1(0u,"bIseHddEntitled = %d", bIseHddEntitled );
				}
				break;

				default:
				break;	
			}
		}
		default:
		break;	
	}
	return retStat;
}

PRVFUNC	void eHDDMGR_QuotaCallback (
							XQUOTA_PART_HANDLE	partHandle, 
							XQUOTA_MONITOR_EVENT event, 
							void* payLoad1, 
							void* payLoad2 )
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_QuotaCallback)
	XSTATUS stat = XSTATUS_OK;
	XMSG msg2Send = { 0 };

	if ((txViewcatHandle != XCATHANDLE_ILLEGAL ) && \
				(event==XQUOTA_MONITOR_EVENT_USED_SIZE_PCT) &&\
								(eHDDMGR_QuotaClientHndl!= XQUOTA_ILLEGAL_HANDLE))
	{
		msg2Send.XCLASS = eHDDMGR_POST2PSCTASK;	
		msg2Send.XTYPE = E_eHDDMGR_MSG_TYPE_TX_PREPARE;
		msg2Send.info.l[0] = partHandle;
		stat = eHDDMGR_PostMsg2Task(&msg2Send);
	
		XDEBUG_HIGH_REPORT_1(0u, "eHDDMGR_PostMsg2Task status = %d", stat);
	}	
	return;
}

PUBFUNC	XSTATUS eHDDMGR_Notify ( _in_  E_PSC_EVENT event,
								  _in_ PSC_EVENT_DATA * pEventData )
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_Notify)
	XSTATUS retStat = XSTATUS_OK;
	XPROGHANDLE progHandle = XPROGHANDLE_ILLEGAL;
	XMSG 	msg2Send = { 0 };
	XBOOL   bPostMsg = XFALSE;
	XCATHANDLE catalogHandle;

	XJMP_GO((txViewcatHandle != XCATHANDLE_ILLEGAL));
	
	msg2Send.info.l[0] = XQUOTA_PART_ILLEGAL;
	switch ( event )
	{
		case E_PSC_EVENT_CATALOG_PROP_CHANGED:
		case E_PSC_EVENT_CATALOG_PROG_REFRESHED:
		{
			switch ( pEventData->catalog_data.prop_num )
			{
				case E_XCATALOG_PROP_CONTENT_MOVE_STATE:
				{
						XULONG	contentMoveState = E_XCATALOG_CONTENT_MOVE_STATE_UNDEF;

						retStat = XCATALOG_FindById(
												txViewcatHandle,
												&progHandle,
												pEventData->catalog_data.prog_id);
						XDEBUG_HIGH_REPORT_1(0u,"XCATALOG_FindById retstat= %d",retStat);

						if((retStat!=XSTATUS_OK)||(progHandle==XPROGHANDLE_ILLEGAL))
						{
							retStat = CATALOG_GetHandle (&catalogHandle);
							XERR_OK_GO(retStat);
							retStat = XCATALOG_FindById(
												catalogHandle,
												&progHandle,
												pEventData->catalog_data.prog_id);
							XERR_OK_GO(retStat);
						}
						else
						{
							catalogHandle = txViewcatHandle;
						}
						retStat = XCATALOG_GetPropNumber(
											catalogHandle,
											progHandle,
											pEventData->catalog_data.prop_num,
											&contentMoveState );
											XERR_OK_GO(retStat);
						if (contentMoveState == E_XCATALOG_CONTENT_MOVE_STATE_COMPLETE)
						{
							bPostMsg = XTRUE;
						}
						msg2Send.XTYPE = E_eHDDMGR_MSG_TYPE_TX_PREPARE;
						XDEBUG_HIGH_REPORT_3(0u,"contentMoveState = %d::bPostMsg = %d::propnum=%d",
																			contentMoveState,
																			bPostMsg,
																			pEventData->catalog_data.prop_num);
				}
				break;

				case E_XCATALOG_PROP_IS_TO_BE_REMOVED:	
				{
					XBOOL	bIsEventMarkedForDeletion = XFALSE;

					retStat = CATALOG_GetHandle (&catalogHandle);
					if ( retStat == XSTATUS_OK )
					{
							retStat = XCATALOG_FindById(
												catalogHandle,
												&progHandle,
												pEventData->catalog_data.prog_id);
						if ((retStat==XSTATUS_OK)||(progHandle!=XPROGHANDLE_ILLEGAL))
						{
							retStat = XCATALOG_GetPropBool(
												catalogHandle,
												progHandle,
												pEventData->catalog_data.prop_num,
												&bIsEventMarkedForDeletion );
							bPostMsg = (bIsEventMarkedForDeletion == XTRUE);
							msg2Send.info.l[0] = txSessionHandle;
							msg2Send.XTYPE = E_eHDDMGR_MSG_TYPE_TX_STOP;
						}
					}
				}
				break;

				default:
				break;
			}
		}
		break;

		case E_PSC_EVENT_PLAY_STARTED:
		{
			retStat = CATALOG_GetHandle (&catalogHandle);

			if ( retStat == XSTATUS_OK )
			{
				retStat = XCATALOG_FindById(
										catalogHandle,
										&progHandle,
										pEventData->play_record_data.prog_id);
			}
			if((retStat==XSTATUS_OK)||(progHandle!=XPROGHANDLE_ILLEGAL))
			{
				XULONG	contentMoveState = 0;

				retStat = XCATALOG_GetPropNumber(
									catalogHandle,
									progHandle,
									E_XCATALOG_PROP_CONTENT_MOVE_STATE,
									&contentMoveState );	
				XDEBUG_LOW_REPORT_1(0u,"contentMoveState= %d",contentMoveState);
				if((contentMoveState == E_XCATALOG_CONTENT_MOVE_STATE_COPY_IN_PROGRESS)||\
				    (contentMoveState == E_XCATALOG_CONTENT_MOVE_STATE_PREPARING ))
				{
					retStat = XCATALOG_SetPropNumber(
								catalogHandle,
								progHandle,
								E_XCATALOG_PROP_CONTENT_MOVE_STATE,
								E_XCATALOG_CONTENT_MOVE_STATE_WAIT_FOR_PLAYBACK_END );	
				}	
			}	
		}
		break;
			
		case E_PSC_EVENT_PLAY_ENDED:
		{
			retStat = CATALOG_GetHandle (&catalogHandle);

			if ( retStat == XSTATUS_OK )
			{
				retStat = XCATALOG_FindById(
									catalogHandle,
								&progHandle,
								pEventData->play_record_data.prog_id);
				if((retStat==XSTATUS_OK)||(progHandle!=XPROGHANDLE_ILLEGAL))
				{
					bPostMsg = XTRUE;
					msg2Send.XTYPE = E_eHDDMGR_MSG_TYPE_TX_EVT_PLAY_STOPPED;
				}
			}
		}
		break;

		default:
		break;
	}

	if ( bPostMsg == XTRUE )
	{
		msg2Send.XCLASS = eHDDMGR_POST2PSCTASK; 
		msg2Send.info.l[1] = progHandle;
		retStat = eHDDMGR_PostMsg2Task(&msg2Send);				
	}
	else
	{
		retStat = XSTATUS_OK; 	
	}

	XDEBUG_EXIT_POINT;
	XDEBUG_EAPIEXIT_1(0u, "Returning from  eHDDMGR_Notify with status = %d", retStat);
	return retStat;
}


PRVFUNC	XSTATUS	eHDDMGR_NotifyConflict ( XRCM_CONFLICT_HANDLE conflictHandle )
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_NotifyConflict)

	/* Information needed to determine EPG XCLIENT id */
	static XLOCATOR	client_locators[XPVR_MAX_XCLIENT_DESTINATIONS];
	int				num_destinations = 0, resolveCounter,destCounter;
	XRCM_RESOLVER_PARAMS_HANDLE epg_params[MAX_CLIENT_INSTANCES];
	XCLIENT_NOTIFY_FILTER_DATA filter_data;
	XSTATUS stat = XSTATUS_OK;

	/* EPG XCLIENT ids */
	XCLIENT_ID epg_ids[MAX_CLIENT_INSTANCES];
	int num_resolvers = 0;						

	stat = RCM_GetAllResolvers(epg_ids,epg_params,&num_resolvers );
	XDEBUG_LOW_REPORT_2(0u,"num_resolvers = %d,stat=%d",num_resolvers,stat);

	XERR_OK_AB(stat);
	for ( resolveCounter = 0; resolveCounter < num_resolvers; ++resolveCounter)
	{
		XDEBUG_ASSERT(epg_ids[resolveCounter] != XCLIENT_ILLEGAL_ID);

		stat = XPVR_GetClientDestinations(
									epg_ids[resolveCounter], 
									&num_destinations,
									client_locators);
		XDEBUG_LOW_REPORT_2(0u,"num_destinations = %d,stat=%d",num_destinations,stat);
		XERR_OK_AB(stat);

		for (destCounter = 0; destCounter < num_destinations; ++destCounter)
		{
			/* Build notification data */
			filter_data.type = XCLIENT_NOTIFY_FILTER_TYPE_DESTINATION;
			filter_data.filter_data.destination = &client_locators[destCounter];

			stat = XCLIENT_SendNotification(
								eHDDMgrClientID,							/* from_client_id */
								epg_ids[resolveCounter], 					/* to_client_id */
								(XUSHORT)E_XRCM_NOTIFY_CONFLICT_OPENED,		/* event */
								conflictHandle,								/* identifier */
								0,											/* result */
								&filter_data );								/* notify filter data */
			XDEBUG_LOW_REPORT_2(0u,"XCLIENT_SendNotification To[%d]Stat=%d",epg_ids[resolveCounter],stat);						
			XERR_OK_AB(stat);
		} /* "For" loop over destination clients */
	} /* "For" loop over conflict clients */

	XDEBUG_EXIT_POINT;
	XDEBUG_EAPIEXIT_1(0u,"Returning from eHDDMGR_NotifyConflict with status = %d", stat);
	return stat;	
}

PRVFUNC	XSTATUS eHDDMGR_InvokeConflictHandler ( eHDDMGR_CONFLICT_HANDLER_PARAMS *conflictHandler )
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_InvokeConflictHandler)
	XSTATUS stat = XSTATUS_OK;
	XRCM_CONFLICT_PARAMS_HANDLE param_bag;			
	XQUOTA_ID				userQuotaId;
	XRCM_SESSION_HANDLE 	dscSession = XRCM_SESSION_HANDLE_ILLEGAL;
	XRCM_QUERY_HANDLE		query_handle;
	XRCM_JOB_SET			jobsSetForResolution;
	XBOOL 					bIsResolved = XFALSE;
	XUSHORT					jobCount;

	switch ( conflictHandler->action )
	{
		case eHDDMGR_CONFLICT_HANDLER_RESOLVE_DSC:
		{
			stat = XQUOTA_GetPartQuotaID( conflictHandler->quotaPartHndl,&userQuotaId );
			XERR_OK_GO(stat);

			stat = XRCM_CreateConflictParams(&param_bag);
			XERR_OK_GO(stat);

			stat = XRCM_SetConflictType(param_bag, E_XRCM_TYPE_DISK_SAVE );
			XERR_OK_GO(stat);

			stat = XRCM_SetPartHandle (param_bag,conflictHandler->quotaPartHndl );
			XERR_OK_GO(stat);

			stat = XRCM_SetProgramId( param_bag,conflictHandler->progId );
			XERR_OK_GO(stat);

			stat = XRCM_SetTargetQuota (param_bag,userQuotaId );
			XERR_OK_GO(stat);

			stat =  XRCM_GetConflictHandle (
									param_bag,
									eHDDMgrClientID,
									&conflictHandler->conflictHandle,
									&conflictHandler->isConflictExists );
			XERR_OK_GO(stat);
			XDEBUG_LOW_REPORT_2(0u,"conflictHandle=0x%x::isConflictExists=%d",
														conflictHandler->conflictHandle,
														conflictHandler->isConflictExists);			
			XDEBUG_LOW_REPORT_1(0u,"Deletion Mode =%d",conflictHandler->deletionMode );

			switch ( conflictHandler->deletionMode )
			{
				case E_XDEL_MODE_AUTO:
				{
					stat = XRCM_BeginConflictSession(
									conflictHandler->conflictHandle, 
									eHDDMgrClientID, 
									&dscSession);

					XERR_OK_GO(stat);

					stat = XRCM_OpenQuery(
										conflictHandler->conflictHandle, 
										dscSession, 
										E_XRCM_QUERY_TYPE_QUOTA_FREE_FOR_SAVE_OFFER,
										XTRUE, 
										&query_handle);

					XERR_OK_GO(stat);

					stat = XRCM_QueryGetNextJobs(
					   				conflictHandler->conflictHandle, 
					   				dscSession, 
					   				query_handle, 
					   				&jobsSetForResolution);

					XERR_OK_AB(stat);
					XDEBUG_LOW_REPORT_1(0u,"jobsSetForResolution.actual_num_jobs =%d",
																jobsSetForResolution.actual_num_jobs );
					
					if ( 0 == jobsSetForResolution.actual_num_jobs )
					{
						stat = eHDDMGR_NotifyConflict(conflictHandler->conflictHandle);
						XERR_OK_AB(stat);
						
						return stat;
					}
					else
					{
						for ( jobCount = 0; jobCount<jobsSetForResolution.actual_num_jobs; ++jobCount )
						{
							stat = XRCM_AddJobToResolution(
											conflictHandler->conflictHandle, 
											dscSession, 
											jobsSetForResolution.p_jobs[jobCount], 
											0);
						}
						XERR_OK_GO(stat);
						
						stat = XRCM_CommitResolution(
									conflictHandler->conflictHandle, 
									dscSession, 
									XFALSE, 
									&bIsResolved);
						XERR_OK_GO(stat);

						stat = XRCM_CloseQuery(
										conflictHandler->conflictHandle,
										dscSession, 
										query_handle);

						XERR_OK_GO(stat);
						stat = XRCM_EndConflictSession(
											conflictHandler->conflictHandle, 
											eHDDMgrClientID, 
											dscSession );
						XERR_OK_GO(stat);
						
						dscSession = XRCM_SESSION_HANDLE_ILLEGAL;

						stat = XRCM_ReleaseConflictHandle(conflictHandler->conflictHandle,eHDDMgrClientID );
						if ( stat == XSTATUS_OK )
						{
							conflictHandler->conflictHandle = XRCM_CONFLICT_HANDLE_ILLEGAL;
						}
					}
				}
				break;

				case E_XDEL_MODE_WARN:
				case E_XDEL_MODE_MANUAL:
				{
					stat = eHDDMGR_NotifyConflict(conflictHandler->conflictHandle);
					XERR_OK_GO(stat);
					return stat;
				}	
				break;				

				default:
				XDEBUG_ASSERT(0);
			}
		}
		break;

		case eHDDMGR_CONFLICT_HANDLER_CHECK_FOR_DSC:
		{
			/*NOP*/
		}
		break;

		default:
		break;	
	}

	XDEBUG_EXIT_POINT;
	if(dscSession != XRCM_SESSION_HANDLE_ILLEGAL)
	{
		XDEBUG_ASSERT(query_handle != XRCM_QUERY_HANDLE_ILLEGAL);

		stat = XRCM_CloseQuery(
					conflictHandler->conflictHandle,
					dscSession, 
					query_handle);

		stat |= XRCM_EndConflictSession(
						conflictHandler->conflictHandle, 
						eHDDMgrClientID, 
						dscSession );	
	}
	if (XRCM_CONFLICT_HANDLE_ILLEGAL != conflictHandler->conflictHandle)
	{
		stat = XRCM_ReleaseConflictHandle(conflictHandler->conflictHandle,eHDDMgrClientID );
	}
		
	XDEBUG_EAPIEXIT_1(0u,"Returning from eHDDMGR_InvokeConflictHandler with status = %d", stat);
	return stat;	
}

PRVFUNC	XSTATUS eHDDMGR_MonitorQuotaForTransfer ( 
									XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, 
									XBOOL bStartMonitoring)
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_MonitorQuotaForTransfer)
	XSTATUS retStat = XSTATUS_OK;
	XQUOTA_PART_HANDLE 	hpartHandle; 
	XQUOTA_MONITOR_PART monitorPart;
	XULONG  transferThreshold = 0;
	static XBOOL  bMonitorTrigger;
	
	/*Create Transfer Q */
	retStat = XQUOTA_GetPartHandle ( hLDevice,XQUOTA_ID_USER,&hpartHandle );
	XERR_OK_GO(retStat);

	XDEBUG_HIGH_REPORT_2(0u,"XQUOTA_GetPartHandle = %d::bStartMonitoring = %d",
													hpartHandle, bStartMonitoring);
	monitorPart.numberOfEvents = 1;
	monitorPart.eventConfig[0].event = XQUOTA_MONITOR_EVENT_USED_SIZE_PCT;

	monitorPart.partHandle = hpartHandle;
	if ( bStartMonitoring == XTRUE )
	{
		/*Get the transfer threshold from xsetup. If not available use default value*/
		retStat = XSETUP_GetXferThreshold( &transferThreshold );
		XDEBUG_HIGH_REPORT_2(0u,"retStat = %d::XSETUP_GetXferThreshold = %d", retStat, transferThreshold);
		if (  retStat == XSTATUS_NOT_INITIALIZED )
		{
			transferThreshold = eHDDMGR_DEFAULT_TRANSFER_PCT;
			retStat = XSTATUS_OK;
		}
	}
	else
	{
		transferThreshold = XQUOTA_MONITOR_EVENT_ILLEGAL_CONFIG;
	}
		
	monitorPart.eventConfig[0].config = transferThreshold;
	XDEBUG_HIGH_REPORT_1(0u,"transferThreshold = %d", transferThreshold);	
	if ( bMonitorTrigger !=  bStartMonitoring)
	{
		retStat = XQUOTA_MonitorPart ( eHDDMGR_QuotaClientHndl,&monitorPart );
		XDEBUG_HIGH_REPORT_1(0u,"MonitorPart stat= %d", retStat);
		if ( retStat == XSTATUS_OK )
		{
			bMonitorTrigger = bStartMonitoring;
		}	
	}	
	
	XDEBUG_EXIT_POINT;
	XDEBUG_EAPIEXIT_1(0u,"Returning from eHDDMGR_MonitorQuotaForTransfer with status = %d", retStat);
	return retStat;
}

PUBFUNC XSTATUS eHDDMGR_StopDeviceActivity( 
									_in_	XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice,
									_in_	XSTOP_DEVICE_REASON reason, 
									_in_	XINIT_STOP_DEVICE_CALLBACK cb_func, 
									_in_	XULONG compTag )
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_StopDeviceActivity)
	XSTATUS stat = XSTATUS_OK;
	XULONG	capabilities;
	XDATA 	capabilityData;
		
	capabilityData.data = (XUCHAR*)&capabilities;
	capabilityData.length = sizeof(capabilities);
	
	stat = XDEVMAN_GetLogicalDeviceProp(
							hDevice,
							XDEVMAN_LOGICAL_DEVICE_PROP_CAPABILITIES_FLAG,
							&capabilityData );
	
	XERR_CHECK_RAISE(
					((stat == XSTATUS_OK)&&\
	  				 (capabilities == XDEVMAN_LD_CAPABILITY_STREAMING_CONTENT_STORAGE)),
	  				 stat,XSTATUS_INVALID_HANDLE);
	stat = eHDDMGR_UseDevice( hDevice, e_Deactivate_eHDD );
	if ( stat == XSTATUS_OK )
	{
		eHDDMGR_xinit_cb_func = cb_func;	
		xinit_eHDDMGR_comp_tag = compTag;
		eHDDMGR_xinit_DevHandle = hDevice;
	}
	
	XDEBUG_EXIT_POINT;	
	XDEBUG_EAPIEXIT_1(0u,"eHDDMGR_StopDeviceActivity return status = %d", stat);
	return stat;
}

PRVFUNC void eHDDMGR_XDevmanCallback	(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice,
										 XDEVMAN_STATE_TYPE eStateType,
										 XUSHORT oldState,
										 XUSHORT newState,
										 XULONG nData)
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_XDevmanCallback);
	XSTATUS stat;

	switch ( eStateType )
	{
		case XDEVMAN_STATE_TYPE_ACTIVATION:
		{
			/*
			 * After Format succeeds,active notification is received from 
			 * xdevman. Enable Quota Monitoring here
			 */	
			switch ( newState ) 
			{
				case XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE:
				{
					if ( txViewcatHandle != XCATHANDLE_ILLEGAL )
					{
						if ( (hDevice == destDevLDHandle) && (srcDevLDHandle != XDEVMAN_ILLEGAL_HANDLE) )
						{
							stat = eHDDMGR_MonitorQuotaForTransfer(srcDevLDHandle,XTRUE);
						}
					}
				}	
				break;
				
				case XDEVMAN_DISK_ACTIVATION_STATE_DISCONNECTED:
				{
					if (hDevice == destDevLDHandle)
					{
						iseHDDDisconnection = XTRUE;
						XDEBUG_LOW_REPORT_1(0U,"eHDD is Disconnected = %d",iseHDDDisconnection);
					}
				}
				break;

				default:
				break;	
			}	
		}
		break;

        case XDEVMAN_STATE_TYPE_DISK_SUSPEND:
#ifdef XTVSER_ENABLE_PASSIVE_STANDBY_SUSPEND
        case XDEVMAN_STATE_TYPE_RELEASE_DISK:
#endif
		{
            DEVICEMAN_CommandStatusCallback(eHDDMGR_XdevmanHndl,nData,E_COMMAND_STATUS_SUCCESS);
		}
		break;

		default:
		break;
	}
	XDEBUG_EAPIEXIT_0(0u,"Returning from eHDDMGR_XDevmanCallback");
	return;
}

PUBFUNC	void eHDDMGR_SetTransferMode ( eHDDMGR_TRANSFER_MODE modeofTransfer )
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_SetTransferMode)

	if ( txMode != modeofTransfer )
	{
		txMode = modeofTransfer;
	}

	XDEBUG_EAPIEXIT_0(0u, "Returning from eHDDMGR_SetTransferMode");
	return;	
}

PUBFUNC XSTATUS eHDDMGR_Init ( void )
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_Init)
	XSTATUS stat = XSTATUS_ERROR;

	XDEBUG_EAPIENTER_0(0u,"Initializing eHDDMGR");

	stat = XCLIENT_Add((XUCHAR*)eHDDMGR_CLIENT_NAME, &eHDDMgrClientID);
	XDEBUG_HIGH_REPORT_1(0u,"XCLIENT_Add return stat = %d", stat);
	XERR_OK_GO(stat);

	stat = XCLIENT_Open(eHDDMgrClientID, E_XCLIENT_NOTIFY_TYPE_FUNCTION, eHDDMGR_XClientCallback);
	XDEBUG_HIGH_REPORT_1(0u,"XCLIENT_Open return stat = %d", stat);
	XERR_OK_GO(stat);

	stat = XCLIENT_SetPropNumber(eHDDMgrClientID, 
								E_XCLIENT_PROP_EVENT_MASK_ALL_ITEMS,
								F_XCLIENT_MSG_GROUP_XSETUP_EVENTS );
	XERR_OK_GO(stat);

	stat = XDEVMAN_AddDevicesNativeUser(
								(XCHAR*)eHDDMGR_CLIENT_NAME,
            					E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION,
            					eHDDMGR_XDevmanCallback,
            					0,
						&eHDDMGR_XdevmanHndl);

	XDEBUG_HIGH_REPORT_1(0u,"XDEVMAN_AddDevicesNativeUser return stat = %d", stat);
	XERR_OK_GO(stat);

	stat = eHDDMGR_Tx_Init ( );


	XDEBUG_EXIT_POINT;
	XDEBUG_EAPIEXIT_0(0u, "Returning from eHDDMGR_Init");
	return stat;
}

PUBFUNC XSTATUS eHDDMGR_Term ( void )
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_Term)
	XSTATUS stat = XSTATUS_ERROR;

	XDEBUG_EAPIENTER_0(0u,"Terminating eHDDMGR");

	stat = XCLIENT_Close(eHDDMgrClientID);
	XERR_OK_GO(stat);

	stat = eHDDMGR_DevicePowerNeed(XFALSE);

	XDEBUG_EXIT_POINT;
	XDEBUG_EAPIEXIT_0(0u, "Returning from eHDDMGR_Term");

	return stat;
}

PUBFUNC XSTATUS eHDDMGR_UseDevice ( 
							_in_	XDEVMAN_LOGICAL_DEVICE_HANDLE deviceHandle, 
							_in_	XULONG action )
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_UseDevice)
	XSTATUS stat = XSTATUS_OK;
	XMSG	msg2Send = { 0 };
	XNOTIFY_PAYLOAD msg;
	XCLIENT_NOTIFY_FILTER_DATA filter_data;
	XBOOL bUseDevice = XFALSE;
	XDEBUG_EAPIENTER_0(0u,"eHDDMGR_UseDevice");

	XERR_CHECK_RAISE((deviceHandle != XDEVMAN_ILLEGAL_HANDLE),stat,XSTATUS_INVALID_PARAMS );
	bUseDevice = ( action == e_Activate_eHDD );
	filter_data.type = XCLIENT_NOTIFY_FILTER_TYPE_UNDEF;
	msg.result.unsigned_short_val[0] = ( bUseDevice ? eHDD_ACTIVITY_ACTIVATION_START: eHDD_ACTIVITY_DEACTIVATION_START );
	stat = XCLIENT_SendNotification(
									eHDDMgrClientID,XCLIENT_ILLEGAL_ID,
									E_eHDDMGR_NOTIFY_eHDD_ACTIVITY, deviceHandle, 
									msg.result.unsigned_val, &filter_data );
	XERR_OK_GO(stat);

	msg2Send.XCLASS = eHDDMGR_POST2XINITBGTASK;
	msg2Send.info.l[0] = bUseDevice;		
	msg2Send.info.l[1] = deviceHandle;	
	stat = eHDDMGR_PostMsg2Task ( &msg2Send );

	XDEBUG_EXIT_POINT;
	XDEBUG_EAPIEXIT_1(0u, "eHDDMGR_UseDevice return status = %d", stat);
	return stat;
}

/*!<
  \Description: Filter function filters in Recorded programs and PDL events 
  				that are completely downloaded .Does not include failed PDL events.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/		
PRVFUNC XBOOL eHDDMGR_FilterRecordedFullyDownloaded ( 
									XCATHANDLE	cat_handle,
									XPROGHANDLE prog_handle )
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_FilterRecordedFullyDownloaded)

	XEVENT_STATUS	event_status;
	XSTATUS stat = XSTATUS_OK;
	XBOOL	is_hidden = XFALSE , is_marked_deleted, isSortofPPV; /*is program hidden*/
	XBOOL	is_deleted = XFALSE; /*is program going to be deleted or not*/
	F_XBOOKING_TYPE  booking_type = F_XBOOKING_TYPE_UNDEF;
	XHISTORY_STATE history_state = E_XHISTORY_STATE_UNDEF;
	XBOOL 	isIpvod = XFALSE;
	XULONG	download_stat = E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL;
	XULONG 	ppv_id;
	XBOOL 	is_failed = XFALSE;
	XBOOL	is_in_filter = XTRUE;
	XBOOL	marked_deleted, bIsPlaying, bIsRbEvent = XFALSE;
	XULONG	contentMoveState = 0;

	/*Get the content move state and if moved filter it out*/
	stat = XCATALOG_GetPropNumber(
							cat_handle,
							prog_handle,
							E_XCATALOG_PROP_CONTENT_MOVE_STATE,
							&contentMoveState );

	XDEBUG_HIGH_REPORT_1(0u,"contentMoveState = %d",contentMoveState);
	if (stat == XSTATUS_OK)
	{
		if (contentMoveState == E_XCATALOG_CONTENT_MOVE_STATE_COMPLETE)
		{
			return XFALSE;			
		}
	}

	/* check for  IPVOD assets */
	stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIpvod);

	XDEBUG_HIGH_REPORT_1(0u,"isIpvod = %d",isIpvod);
	if(isIpvod == XTRUE && stat == XSTATUS_OK)
	{
		/* here we want to filter in only completely downloaded and non-failed PDL assets */
		/* filter out deleted items */
		stat = XCATALOG_GetPropBool(
							cat_handle, 
							prog_handle, 
							E_XCATALOG_PROP_IS_TO_BE_REMOVED, 
							&marked_deleted );
		if ( (stat == XSTATUS_OK) && ( marked_deleted == XTRUE ) )
		{
			return XFALSE;
		}

		stat = XCATALOG_GetPropBool(
							cat_handle, 
							prog_handle, 
							E_XCATALOG_PROP_IS_DELETED, 
							&marked_deleted );

		if ( (stat == XSTATUS_OK) && ( marked_deleted == XTRUE ) )
		{
			return XFALSE;
		}

		/* filter out events that are 'Purchased' assets */		
		stat = XCATALOG_GetPropNumber (cat_handle,prog_handle, 
										E_XCATALOG_PROP_PPVMAN_ID, &ppv_id);
		
		if((stat == XSTATUS_OK) && (ppv_id != XPROGRAM_ID_ILLEGAL))
		{
			XDEBUG_LOW_REPORT_0(0u,"Purchased Asset.....\n" );
			return XFALSE;
		}

		/* filter out events that are not 'Download' events */
			stat = XCATALOG_GetPropNumber(
							cat_handle, 
							prog_handle, 
							E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, 
							&download_stat );
			is_in_filter = (download_stat == E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL) ? XFALSE : XTRUE;

		if ( (is_in_filter == XTRUE) && \
							(download_stat == E_XDOWNLOAD_BOOKING_STATUS_ENDED) &&\
										(stat == XSTATUS_OK ))
		{
			/* completely downloaded events should come in the filter  */
			/* check for failed PDL item */
			stat = XCATALOG_GetPropBool(
								cat_handle, 
								prog_handle, 
								E_XCATALOG_PROP_IS_FAILED, 
								&is_failed);
			if ((stat == XSTATUS_OK) && (is_failed == XTRUE))
			{
				return XFALSE;
			}
		}
		else
		{
			/* not fully downloaded .so excluded*/
			return XFALSE;	
		}	
	}

	/* if not IP Vod item, check for recorded item 'as usual'	*/
	if(isIpvod == XFALSE && stat == XSTATUS_OK)	
	{
		stat = XCATALOG_GetPropBool (
									cat_handle, prog_handle,
									E_XCATALOG_PROP_CONFLICT_MARKED_DELETED,
									&is_marked_deleted);/*is program marked as deleted*/
		XDEBUG_HIGH_REPORT_1(0u,"is_marked_deleted = %d",is_marked_deleted);		
		if(is_marked_deleted == XTRUE)
		{
			return XFALSE;
		}	
		stat = XCATALOG_GetPropBool(
							cat_handle, 
							prog_handle, 
							E_XCATALOG_PROP_IS_TO_BE_REMOVED, 
							&marked_deleted );
		if ( (stat == XSTATUS_OK) && ( marked_deleted == XTRUE ) )
		{
			return XFALSE;
		}
		
		stat = XCATALOG_GetPropBool(
							cat_handle, 
							prog_handle, 
							E_XCATALOG_PROP_IS_DELETED, 
							&marked_deleted );

		if ( (stat == XSTATUS_OK) && ( marked_deleted == XTRUE ) )
		{
			return XFALSE;
		}

		/*we don't check hidden programs*/
		stat = CATALOG_IsHiddenItem (cat_handle, prog_handle, &is_hidden);
		XDEBUG_HIGH_REPORT_1(0u,"is_hidden = %d",is_hidden);		
		
		if ((stat == XSTATUS_OK) && (is_hidden == XTRUE)) 
		{
			return XFALSE;
		}
		/*we don't check deleted programs*/
		if (stat == XSTATUS_OK)
		{
			stat = CATALOG_IsDeletedItem (cat_handle,
									prog_handle, &is_deleted);
		}	
		XDEBUG_HIGH_REPORT_1(0u,"is_deleted = %d",is_deleted);		
		
		if ((stat == XSTATUS_OK) && (is_deleted == XTRUE)) 
		{
			return XFALSE;
		}	

		/* we don't check history-only events */
		if (stat == XSTATUS_OK)
		{
			stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
					E_XCATALOG_PROP_HISTORY_STATE, (XULONG *) &history_state);
			XDEBUG_HIGH_REPORT_1(0u,"history_state = %d",history_state);		

			if ((stat == XSTATUS_OK) &&
				((history_state == E_XHISTORY_STATE_SAVED) ||
				 (history_state == E_XHISTORY_STATE_SAVING)))
			{
				return XFALSE;
			}
		}

		stat = XCATALOG_GetPropNumber (cat_handle,prog_handle, 
										E_XCATALOG_PROP_PPVMAN_ID, &ppv_id);
		if((stat == X_OK) && (ppv_id != XPROGRAM_ID_ILLEGAL) )
		{
			return XFALSE;
		}

		/*is program marked as Impulse Pay Per View*/
		stat = XCATALOG_GetPropBool (cat_handle, prog_handle,
						E_XCATALOG_PROP_IPPV,&isSortofPPV);

		if ( ( stat == X_OK) && (XTRUE == isSortofPPV) )
		{
		 	return XFALSE;
		}
		/*is program marked as Ordered Pay Per View*/
		stat = XCATALOG_GetPropBool (cat_handle, prog_handle,
						E_XCATALOG_PROP_OPPV,&isSortofPPV);

		if ( ( stat == X_OK) && (XTRUE == isSortofPPV) )
		{
		 	return XFALSE;
		}

		if (stat == X_OK)
		{
			stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, 
										E_XCATALOG_PROP_BOOKING_TYPE, (XULONG *) &booking_type);
		}
	
		/* Push, Pull & promo events should be filtered out*/
		if (stat == X_OK)  
		{
		  	if ( ( booking_type & F_XBOOKING_TYPE_PUSH ) ||\
				  ( booking_type & F_XBOOKING_TYPE_PULL )||\
				  ( booking_type & F_XBOOKING_TYPE_PROMO ) ) 
		  	{
				return XFALSE;
		  	}	
		}
		stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_FAILED,&is_failed);
		if ((stat == XSTATUS_OK) && (is_failed == XTRUE))
		{
			return XFALSE;
		}

		/* check event status */
		stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
						E_XCATALOG_PROP_EVENT_STATUS, (XULONG *)&event_status);

		XDEBUG_HIGH_REPORT_1(0u,"event_status = %d",event_status); 	

		if (stat == XSTATUS_OK)
		{
			switch ( event_status )
			{
				/* Fully & paritally recorded event MUST be transfered*/
				case E_XEVENT_STAT_RECORDED:
				case E_XEVENT_STAT_PARTIAL_RECORDED:
				break;

				/*Filter out Others*/
				default:
				return XFALSE;			
			}
		}

		bIsRbEvent = CATALOG_IsReviewBuffer(cat_handle,prog_handle);
		XDEBUG_HIGH_REPORT_1(0u,"bIsRbEvent = %d",bIsRbEvent);
		
		if ( bIsRbEvent == XTRUE )
		{
			return XFALSE;
		}
	}

	stat = XCATALOG_GetPropBool(
						cat_handle,
						prog_handle,
						E_XCATALOG_PROP_PLAYING,
						&bIsPlaying );
	XDEBUG_HIGH_REPORT_1(0u,"bIsPlaying = %d",bIsPlaying); 	
	if ((stat == XSTATUS_OK)&& (bIsPlaying == XTRUE))
	{
		return XFALSE;
	}

			return XTRUE;
		}

PRVFUNC XLONG eHDDMGR_SortByTime ( 	XCATHANDLE cat_handle,
									XPROGHANDLE progHandle1,
									XPROGHANDLE progHandle2 )
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_SortByTime)

	XSTATUS stat = XSTATUS_OK;
	XPROGRAM_ID progId1 = XPROGRAM_ID_ILLEGAL;
	XPROGRAM_ID progId2 = XPROGRAM_ID_ILLEGAL;
	XTIME recordTime1 = XTIME_NULL;
	XTIME recordTime2 = XTIME_NULL;
	XULONG recordTimeCompResult = 0; 

	/* compare by E_XCATALOG_PROP_RECORD_TIME value */
	stat = XCATALOG_GetPropNumber(cat_handle, progHandle1,
								E_XCATALOG_PROP_RECORD_TIME, &(recordTime1.time));
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if (stat != XSTATUS_OK) return 0;

	stat = XCATALOG_GetPropNumber(cat_handle, progHandle2,
								E_XCATALOG_PROP_RECORD_TIME, &(recordTime2.time));
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if (stat != XSTATUS_OK) return 0;

	recordTime1 = TDATE_Add(recordTime1,end_guard_time);
	recordTime2 = TDATE_Add(recordTime2,end_guard_time);
	
	recordTimeCompResult = TDATE_Compare(recordTime1, recordTime2);

	if (recordTimeCompResult != 0)
		return (recordTimeCompResult);

	/* compare by prog_id */
	stat = XCATALOG_GetPropNumber(cat_handle, progHandle1,
								E_XCATALOG_PROP_PROGRAM_ID, &progId1);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if (stat != XSTATUS_OK) return 0;

	stat = XCATALOG_GetPropNumber(cat_handle, progHandle2,
								E_XCATALOG_PROP_PROGRAM_ID, &progId2);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if (stat != XSTATUS_OK) return 0;

	if (progId1 != progId2)
        return ((progId1 < progId2) ? 1 : -1);
	return 0;
}

PRVFUNC XSTATUS eHDDMGR_UpdateAvailableProp ( XUCHAR*diskUniqueID, XBOOL isAvailable )
{	
	XDEBUG_DEFINE_FUNC(eHDDMGR_UpdateAvailableProp)
	XULONG	numEvents = 0,eventCounter;
	XSTATUS stat = XSTATUS_OK, cat_lock_stat = XSTATUS_OK, handle_stat;
	XPROGHANDLE progHandle = XPROGHANDLE_ILLEGAL;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XUCHAR	diskID [ XDEVMAN_MAX_UNIQUE_DISK_ID_LEN ] = { 0 };

	stat = CATALOG_GetHandle (&cat_handle);
	XDEBUG_HIGH_REPORT_1(0u,"CATALOG_GetHandle = %d",cat_handle);	
	if (stat == XSTATUS_OK)
	{
		cat_lock_stat = XCATALOG_Lock (cat_handle);
	}	

	if ((cat_lock_stat != XSTATUS_OK) && (stat == XSTATUS_OK))
	{
		stat = cat_lock_stat;
	}

	if(stat == X_OK)
	{
		stat = XCATALOG_GetNumItems(cat_handle, &numEvents );
	}	
	XERR_OK_GO(stat);
	XDEBUG_HIGH_REPORT_1(0u,"XCATALOG_GetNumItems = %d",numEvents);

	/*search for all programs*/
	for (eventCounter = 0;eventCounter < numEvents && stat == XSTATUS_OK ;eventCounter++)
	{
		handle_stat = XCATALOG_GetItem (cat_handle, &progHandle, eventCounter);

		if ( handle_stat != XSTATUS_OK  )
		{
			stat = handle_stat;
		}
		XERR_OK_GO(stat); 
		XDEBUG_HIGH_REPORT_1(0u,"XCATALOG_GetItem progHandle[%d]= ",progHandle);
		
		stat = XCATALOG_GetPropString(
								cat_handle, 
								progHandle, 
								E_XCATALOG_PROP_UNIQUE_DISK_ID, 
								diskID );
		XERR_OK_GO(stat);
		XDEBUG_HIGH_REPORT_2(0u,"diskID = %s::diskUniqueID=%s",
													diskID,diskUniqueID);
		if ( strcmp ( (char*)diskID, (char*)diskUniqueID ) == 0 ) 
		{
			/* Here we assume that when unique ID is set, content transfer is complete. 
			 * So setting it implicitly in "activation" sync up to avoid transfer again
			 */
			if ( isAvailable == XTRUE ) 
			{
				stat = XCATALOG_SetPropNumber(
							cat_handle,
							progHandle,
							E_XCATALOG_PROP_CONTENT_MOVE_STATE,
							E_XCATALOG_CONTENT_MOVE_STATE_COMPLETE );
			}	
			if (stat == XSTATUS_OK)
			{
				stat = XCATALOG_SetPropBool(
									cat_handle,
									progHandle,
									E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,
									isAvailable ); 
			}
		}
		/*free program handle*/
		if (handle_stat == XSTATUS_OK)
		{
			handle_stat = XCATALOG_FreeProgramHandle (cat_handle, progHandle);
		}
		if ((handle_stat != XSTATUS_OK) && (stat == XSTATUS_OK))
		{
			stat = handle_stat;
		}	
	}

	XDEBUG_EXIT_POINT;
	if (cat_lock_stat == XSTATUS_OK)
	{
		cat_lock_stat = XCATALOG_Unlock (cat_handle);
	}	
	if ((cat_lock_stat != XSTATUS_OK) && (stat == XSTATUS_OK))
	{
		stat = cat_lock_stat;
	}
	XDEBUG_EAPIEXIT_1(0u, "eHDDMGR_UpdateAvailableProp return status = %d", stat);
	return stat;
}

PRVFUNC XSTATUS eHDDMGR_GhostCleanup( XDEVMAN_LOGICAL_DEVICE_HANDLE deviceHandle, XBOOL bIsStart)
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_GhostCleanup)  
	XSTATUS stat = XSTATUS_OK;
	XDATA value;
	XCHAR driveLetter[XDEVMAN_MAX_DRIVE_LETTER_LENGTH];	

	if ( bIsStart )
	{
		value.data = (XUCHAR*)driveLetter;
		value.length = XDEVMAN_MAX_DRIVE_LETTER_LENGTH;
		
		stat = XDEVMAN_GetLogicalDeviceProp(
						deviceHandle,
						XDEVMAN_LOGICAL_DEVICE_PROP_DRIVE_LETTER,
						&value );
		XERR_OK_GO(stat);
		stat = XUTILS_DeleteGhostFile((XUCHAR*)driveLetter);
	}		
	else
	{
		stat = XUTIL_DiskStopGhostCleanup ( );
	}

	XDEBUG_EXIT_POINT;
	XDEBUG_EAPIEXIT_1(0u, "XUTIL_DISK_RunGhostFilesCleanup return status = %d", stat);

	return stat;
}

PRVFUNC XSTATUS eHDDMGR_Activate_eHDD ( XDEVMAN_LOGICAL_DEVICE_HANDLE deviceHandle, eHDDMGR_DISK_ACTIVATION_TYPE action )
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_Activate_eHDD)
	XSTATUS stat = XSTATUS_OK;
	XNOTIFY_PAYLOAD msg;
	XCLIENT_NOTIFY_FILTER_DATA filter_data;
	XUCHAR*  eHDDMgrCatName = (XUCHAR*)"eHDDMGR_CATALOG";
	
	XDEBUG_EAPIENTER_0(0u,"eHDDMGR_eHDD_Active");
	filter_data.type = XCLIENT_NOTIFY_FILTER_TYPE_UNDEF;

	XERR_CHECK_RAISE((deviceHandle != XDEVMAN_ILLEGAL_HANDLE),stat,XSTATUS_INVALID_PARAMS );

	switch ( action )
	{
		case eHDDMGR_DISK_ACTIVATION_PREPARE:
		{
			stat = XDEVMAN_SetPowerSaveMode(
							deviceHandle,
							E_XDEVMAN_POWER_SAVE_MODE_ON );

			XDEBUG_HIGH_REPORT_1(0u,"XDEVMAN_SetPowerSaveMode return stat = %d", stat);
			XERR_OK_GO(stat);		
			
			stat = eHDDMGR_DevicePowerNeed(XTRUE);
			XDEBUG_HIGH_REPORT_1(0u,"eHDDMGR_DevicePowerNeed return stat = %d", stat);
			XERR_OK_GO(stat);		

			msg.result.unsigned_short_val[0] = eHDD_ACTIVITY_GHOST_CLEANUP_START;
			stat = XCLIENT_SendNotification(
									eHDDMgrClientID,XCLIENT_ILLEGAL_ID,
									E_eHDDMGR_NOTIFY_eHDD_ACTIVITY, deviceHandle, 
									msg.result.unsigned_val, &filter_data );
			XERR_OK_GO(stat);		

			stat = eHDDMGR_GhostCleanup ( deviceHandle,XTRUE );
			XDEBUG_HIGH_REPORT_1(0u,"eHDDMGR_GhostCleanup return stat = %d", stat);
			XERR_OK_GO(stat);		

			return stat;
		}	
		break;

		case eHDDMGR_DISK_ACTIVATION_EXECUTE:
		{
			XDEVMAN_LOGICAL_DEVICE_HANDLE existingDisks[XDEVMAN_MAX_DEVICES] = { 0 };
			XUSHORT existingDiskCount = 0;
			XUSHORT hddCount;

			msg.result.unsigned_short_val[0] = eHDD_ACTIVITY_CATALOG_SYNC_START;
			stat = XCLIENT_SendNotification(
									eHDDMgrClientID,XCLIENT_ILLEGAL_ID,
									E_eHDDMGR_NOTIFY_eHDD_ACTIVITY, deviceHandle, 
									msg.result.unsigned_val, &filter_data );
			XERR_OK_GO(stat);

			stat = eHDDMGR_CatalogSyncUp( deviceHandle,XTRUE );
			XERR_OK_GO(stat);

			if ( txMode ==  eHDDMGR_TRANSFER_MODE_AUTO )
			{
				if ( txViewcatHandle == XCATHANDLE_ILLEGAL )
				{
					stat = XCATALOG_Open( &txViewcatHandle, eHDDMgrCatName); 
					XERR_OK_AB(stat);	

					stat = CATALOG_FilterSort(
										txViewcatHandle,
										(filterFUNC)eHDDMGR_FilterRecordedFullyDownloaded,
										(sortFUNC)eHDDMGR_SortByTime );

					XERR_OK_GO(stat);
				}
			}
			else
			{
				XERR_CHECK_RAISE(0,stat,XSTATUS_NOT_SUPPORTED);
			}

			/*
			* Store both the device handles while activating the external disk
			* Not a fair solution & need to be changed for generic implementation
			*/
			stat = XDEVMAN_GetConnectedDevices ( 
									E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL, 
									existingDisks, 
									&existingDiskCount );	
			if (stat == XSTATUS_OK) 
			{
				XDEVMAN_LOGICAL_DEVICE_INFO logDeviceInfo =  { 0 };

				for ( hddCount = 0; hddCount < existingDiskCount; hddCount++ ) 
				{
					stat = XDEVMAN_GetDeviceInfo( existingDisks[hddCount],&logDeviceInfo );
					XERR_OK_GO(stat);
					if ( logDeviceInfo.nCapabilitiesFlags & XDEVMAN_LD_CAPABILITY_PVR )
					{
						srcDevLDHandle = existingDisks[hddCount];
						XDEBUG_LOW_REPORT_1(0u,"srcDevLDHandle = %d", srcDevLDHandle);
						break;
					}			
				}
			}

			stat = XQUOTA_SetDeviceActiveState(deviceHandle, XTRUE);
			XERR_OK_GO(stat);
			
			stat =  XQUOTA_RegisterClient ( 
									eHDDMGR_CLIENT_NAME,
									XNULL,
									eHDDMGR_QuotaCallback,
									&eHDDMGR_QuotaClientHndl);
			XERR_OK_GO(stat);

			/*Hard Disk Power is not needed now.Will be enabled if tx is to happen*/	
			stat = eHDDMGR_DevicePowerNeed(XFALSE);
			XDEBUG_HIGH_REPORT_1(0u,"eHDDMGR_DevicePowerNeed return stat = %d", stat);
			XERR_OK_GO(stat);

			stat = eHDDMGR_MonitorQuotaForTransfer(srcDevLDHandle,XTRUE);
			XERR_OK_GO(stat);
			
			iseHDDDisconnection = XFALSE;
		}	
		break;

		default:
		break;	
	}
	
	XDEBUG_EXIT_POINT;
	if ( stat == XSTATUS_OK )
	{
		destDevLDHandle = deviceHandle;
		msg.result.unsigned_short_val[0] =	eHDD_ACTIVITY_ACTIVATION_COMPLETE;	
		XDEBUG_LOW_REPORT_1(0u,"destDevLDHandle = %d", destDevLDHandle);
	}
	else
	{
		msg.result.unsigned_short_val[0] = eHDD_ACTIVITY_ACTIVATION_ERROR;
	}

	stat |= XCLIENT_SendNotification(
								eHDDMgrClientID,XCLIENT_ILLEGAL_ID,
								E_eHDDMGR_NOTIFY_eHDD_ACTIVITY, deviceHandle, 
								msg.result.unsigned_val, &filter_data );
	XDEBUG_EAPIEXIT_1(0u, "eHDDMGR_eHDD_Active return status = %d", stat);
	
	return stat;
}

PRVFUNC XSTATUS eHDDMGR_Deactivate_eHDD ( XDEVMAN_LOGICAL_DEVICE_HANDLE deviceHandle )
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_Deactivate_eHDD)
	XCLIENT_NOTIFY_FILTER_DATA filter_data;
	XNOTIFY_PAYLOAD msg;
	XSTATUS stat = XSTATUS_ERROR;
	XUSHORT noOfActiveSessions = 0;

	XDEBUG_EAPIENTER_0(0u,"eHDDMGR_Deactivate_eHDD");

	filter_data.type = XCLIENT_NOTIFY_FILTER_TYPE_UNDEF;

	stat = eHDDMGR_MonitorQuotaForTransfer ( srcDevLDHandle,XFALSE );
	XERR_OK_GO(stat);		

	stat = eHDDMGR_GetActiveSessionCount(&noOfActiveSessions);
	XDEBUG_HIGH_REPORT_2(0u,"Active Sessions = %d,stat=%d",noOfActiveSessions,stat);

	XERR_OK_GO(stat);		

	/* Stop On-going transfers */
	if ( noOfActiveSessions )
	{
		stat = eHDDMGR_StopActiveSessions();
		XERR_OK_GO(stat);		
	}	
	iseHDDDisconnection = XTRUE;
	msg.result.unsigned_short_val[0] = eHDD_ACTIVITY_CATALOG_UNSYNC_START;
	stat = XCLIENT_SendNotification(
								eHDDMgrClientID,XCLIENT_ILLEGAL_ID,
								E_eHDDMGR_NOTIFY_eHDD_ACTIVITY, deviceHandle, 
								msg.result.unsigned_val, &filter_data );
	XERR_OK_GO(stat);
	
	stat = XQUOTA_UnregisterClient ( eHDDMGR_QuotaClientHndl );
	XERR_OK_GO(stat);		
	eHDDMGR_QuotaClientHndl = XQUOTA_ILLEGAL_HANDLE;

	stat = eHDDMGR_CatalogSyncUp( deviceHandle,XFALSE );
	XERR_OK_GO(stat);

	stat = XQUOTA_SetDeviceActiveState(deviceHandle, XFALSE);
	XERR_OK_GO(stat);

	destDevLDHandle = XDEVMAN_ILLEGAL_HANDLE;
	
	stat = XCATALOG_Close( txViewcatHandle ); 
	XERR_OK_AB(stat);	
	txViewcatHandle = XCATHANDLE_ILLEGAL;
	
	XDEBUG_EXIT_POINT;
	if ( eHDDMGR_xinit_cb_func != XNULL )
	{
		eHDDMGR_xinit_cb_func(eHDDMGR_xinit_DevHandle, stat, xinit_eHDDMGR_comp_tag );
	}		

	msg.result.unsigned_short_val[0] = ( stat == XSTATUS_OK )?\
													eHDD_ACTIVITY_DEACTIVATION_COMPLETE:\
													eHDD_ACTIVITY_DEACTIVATION_ERROR;

	stat |= XCLIENT_SendNotification(
								eHDDMgrClientID, 
								XCLIENT_ILLEGAL_ID,
								E_eHDDMGR_NOTIFY_eHDD_ACTIVITY, 
								deviceHandle, msg.result.unsigned_val, &filter_data );
	XDEBUG_EAPIEXIT_1(0u, "eHDDMGR_Deactivate_eHDD return status = %d", stat);
	
	iseHDDDisconnection = XTRUE;
	return stat;
	
}

PUBFUNC XSTATUS eHDDMGR_RegisterClient( 
								_in_ XUCHAR* eHDDMgrClientName, 
								_in_out_ eHDDMGR_CLIENT_ID * xferID )
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_RegisterClient)
	XUSHORT clientCounter;
	eHDDMGR_CLIENT_ID tempClientID = eHDDMGR_ILLEGAL_ID;
	XSTATUS stat = XSTATUS_OK;
	
	XERR_CHECK_RAISE(((eHDDMgrClientName != XNULL) || (xferID != XNULL) ), stat,\
						XSTATUS_INVALID_PARAMS);

	/*search in whole list*/
	for ( clientCounter = 0; clientCounter < eHDDMGR_MAX_CLIENTS;clientCounter++) 
	{
		if (!strncmp(	
					(char *)eHDDMgrClientName,
					(char *)eHDDMgrClientsList[clientCounter].clientName, 
					eHDDMGR_MAX_NAME_LEN ) )
		{
			tempClientID = clientCounter;	
			stat = XSTATUS_ALREADY_EXIST;
			XERR_GO(0);			
		}

		if ( tempClientID == eHDDMGR_ILLEGAL_ID )
		{
			if ( eHDDMgrClientsList[clientCounter].isUsed == XFALSE )
			{
				tempClientID = clientCounter;			
			}	
		}		
	}	

	if ( tempClientID == eHDDMGR_ILLEGAL_ID) 
	{
		/*No free slots */
		stat = XSTATUS_ERROR;
	}
	
	/* create new one */
	if (stat == XSTATUS_OK ) 
	{
		strncpy( 
			(char*)eHDDMgrClientsList[tempClientID].clientName,
			(char*)eHDDMgrClientName,
			eHDDMGR_MAX_NAME_LEN - 1);
		eHDDMgrClientsList[tempClientID].clientName[eHDDMGR_MAX_NAME_LEN - 1] = '0';
	}

	XDEBUG_EXIT_POINT;
	if ( stat == XSTATUS_OK )
	{
		*xferID = tempClientID;
		XDEBUG_HIGH_REPORT_2(0u, "ClientId[%u] for Client Name = %s", *xferID,eHDDMgrClientName );
	}	
	XDEBUG_EAPIEXIT_1(0u, "Returning from eHDDMGR_RegisterClient with status = %d", stat );	
	return stat;
}

PUBFUNC XSTATUS eHDDMGR_RegisterNativeClient( 
								_in_ XUCHAR* eHDDMgrClientName, 
								_in_ eHDDMGR_NOTIFY_CALLBACK cbkNotify,
								_in_out_ eHDDMGR_CLIENT_ID * xferID )
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_RegisterNativeClient)
	XSTATUS stat = XSTATUS_OK;
	
	XERR_CHECK_RAISE(((eHDDMgrClientName != XNULL) || (cbkNotify != XNULL)\
						|| (xferID != XNULL) ), stat,\
						XSTATUS_INVALID_PARAMS);

	stat = eHDDMGR_RegisterClient ( eHDDMgrClientName,xferID );
	XERR_OK_GO(stat);
	eHDDMgrClientsList[*xferID].notifyFunc = cbkNotify;

	XDEBUG_EXIT_POINT;
	XDEBUG_EAPIEXIT_1(0u, "Returning from eHDDMGR_RegisterInternalClient with status = %d", stat );	
	return stat;
}


	
PUBFUNC XSTATUS eHDDMGR_UnregisterClient( _in_ eHDDMGR_CLIENT_ID xferID )
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_UnregisterClient)
	XSTATUS stat = XSTATUS_INVALID_HANDLE;

	if ( xferID >= eHDDMGR_MAX_CLIENTS )
	{
		stat = XSTATUS_INVALID_PARAMS;
		XERR_GO(0);
	}
	
	if ( eHDDMgrClientsList[xferID].isUsed == XTRUE )
	{
		eHDDMgrClientsList[xferID].notifyFunc = XNULL;
		eHDDMgrClientsList[xferID].clientData = XNULL;
		eHDDMgrClientsList[xferID].isUsed = XFALSE;
		eHDDMgrClientsList[xferID].clientName[0] = '0';
		stat = XSTATUS_OK;
	}

	XDEBUG_EXIT_POINT;
	XDEBUG_APIEXIT_1(0u, "eHDDMGR_UnregisterClient finished with status = %d", stat);
	
	return stat;
}

PUBFUNC XSTATUS eHDDMGR_GetActiveSessionCount ( _out_ XUSHORT* noOfSessions)
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_GetActiveSessionCount)
	XSTATUS stat = XSTATUS_OK;
	XUSHORT	activeSessnCnt = 0;

	XERR_CHECK_RAISE((noOfSessions!= XNULL),stat,XSTATUS_INVALID_PARAMS);

	if ( txSessionHandle != eHDDMGR_INVALID_SESSION_HANDLE )
	{
		++activeSessnCnt;
	}

	*noOfSessions = activeSessnCnt;
	
	XDEBUG_EXIT_POINT;
	XDEBUG_EAPIEXIT_1(0u, "eHDDMGR_GetActiveSessionCount Status = %d", stat);
	return stat;
}

PUBFUNC XSTATUS eHDDMGR_StopActiveSessions ( void )
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_StopActiveSessions)
	XSTATUS stat = XSTATUS_OK;
	XSTATUS cat_lock_stat = XSTATUS_OK;
	XULONG	numOfEntries = 0;
	XMSG   	msg2Send = { 0 };

	XDEBUG_HIGH_REPORT_1(0u,"bWaitForTx2Complete =%d",bWaitForTx2Complete);

	if ( XCATHANDLE_ILLEGAL != txViewcatHandle )
	{
		cat_lock_stat = XCATALOG_Lock (txViewcatHandle);
		XERR_OK_GO(cat_lock_stat);
		
		stat = XCATALOG_GetNumItems(txViewcatHandle,&numOfEntries);
		XERR_OK_GO(stat);
		/*Transfer Q is not empty*/
		if ( 0 != numOfEntries )
		{
			/*Stop Ongoing transfer */
			stat = eHDDMGR_StopTransfer(txSessionHandle);
			XDEBUG_LOW_REPORT_1(0u,"StopTransfer stat =%d",stat);	

			/* Wait for transfer to complte*/
			while ( bWaitForTx2Complete )
			{
				X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec());
			}
			bWaitForTx2Complete = XTRUE;
		}	
		XDEBUG_EXIT_POINT;
		if (cat_lock_stat == XSTATUS_OK)
		{
			cat_lock_stat = XCATALOG_Unlock (txViewcatHandle);
		}	
		if ((cat_lock_stat != XSTATUS_OK) && (stat == XSTATUS_OK))
		{
			stat = cat_lock_stat;
		}
	}	
	
	msg2Send.XCLASS = eHDDMGR_POST2PSCTASK; 
	msg2Send.XTYPE = E_eHDDMGR_MSG_TYPE_TX_ABORTED;
	msg2Send.info.l[0] = txSessionHandle;
	stat = eHDDMGR_PostMsg2Task(&msg2Send);
	
	XDEBUG_EAPIEXIT_1(0u, "eHDDMGR_StopActiveSessions finished with status = %d", stat);
	return stat;
}

PRVFUNC XSTATUS eHDDMGR_DevicePowerNeed ( XBOOL bIsDeviceNeeded )
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_DevicePowerNeed)
	XSTATUS stat = XSTATUS_ERROR;
	XDEVMAN_LOGICAL_DEVICE_HANDLE existingDisks[XDEVMAN_MAX_DEVICES] = { 0 };
	XUSHORT existingDiskCount = 0;
	XDEVMAN_DEVICE_NEED deviceNeed = bIsDeviceNeeded ? XDEVMAN_DEVICE_NEED_SHARE : XDEVMAN_DEVICE_NEED_NONE;
	XUSHORT hddCount;

	if (eHDDMGR_XdevmanHndl != XDEVMAN_ILLEGAL_HANDLE) 
	{
		stat = XDEVMAN_GetConnectedDevices ( 
									E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL, 
									existingDisks, 
									&existingDiskCount );	
		if (stat == XSTATUS_OK) 
		{
			for ( hddCount = 0; hddCount < existingDiskCount; hddCount++ ) 
			{
				stat = XDEVMAN_SetDeviceNeed(
										eHDDMGR_XdevmanHndl, 
										existingDisks[hddCount],
										deviceNeed );
				if ( stat == XSTATUS_OK )
				{
					if ( bIsDeviceNeeded )
					{
						stat = XDEVMAN_WaitForDeviceIsReadyForUser (
									eHDDMGR_XdevmanHndl, 
									existingDisks[hddCount], 
									eHDDMGR_MAX_DEVICE_WAIT_TIME );
						if(stat != XSTATUS_OK)
						{
							XDEBUG_WARNING_3(0u,"XDEVMAN_WaitForDeviceIsReadyForUser fail client:%d, device_handle:%d, status:%d", eHDDMGR_XdevmanHndl,existingDisks[hddCount],stat);
							break;
						}
					}
				}
			}
		}
	}

	XDEBUG_EAPIEXIT_1(0u, "eHDDMGR_DevicePowerNeed finished with status = %d", stat);
	return stat;
}

PRVFUNC XSTATUS eHDDMGR_CatalogSyncUp ( XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, XBOOL isDiskActivation )
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_CatalogSyncUp)
	XSTATUS stat = XSTATUS_ERROR;
	XDEVMAN_LOGICAL_DEVICE_INFO DeviceInfo;
	XUCHAR  diskUniqueID [ XDEVMAN_MAX_UNIQUE_DISK_ID_LEN ] = { 0 };
	XDATA	uniqueIdData;	

	stat = XDEVMAN_GetDeviceInfo( hLDevice,&DeviceInfo);
	XERR_OK_GO(stat);
	XDEBUG_HIGH_REPORT_2(0u,"hLDevice = %d::nCapabilitiesFlags = %d", 
											hLDevice, DeviceInfo.nCapabilitiesFlags);
	if ( DeviceInfo.nCapabilitiesFlags == XDEVMAN_LD_CAPABILITY_STREAMING_CONTENT_STORAGE )
	{
		/* Get Unique Id */
		uniqueIdData.data = diskUniqueID;
		uniqueIdData.length = XDEVMAN_MAX_UNIQUE_DISK_ID_LEN;
		stat = XDEVMAN_GetLogicalDeviceProp (
										hLDevice,
										XDEVMAN_LOGICAL_DEVICE_PROP_DISK_UNIQUE_ID,
										&uniqueIdData );
		XERR_OK_GO(stat);
		XDEBUG_HIGH_REPORT_1(0u,"diskUniqueID = %s",diskUniqueID);		
		/* Update catalog property */
		stat = eHDDMGR_UpdateAvailableProp( uniqueIdData.data,isDiskActivation);
	}

	XDEBUG_EXIT_POINT;
	XDEBUG_APIEXIT_1(0u, "eHDDMGR_CatalogSyncUp finished with status = %d", stat);
	return stat;
}

PRVFUNC void eHDDMGR_TransferCallback ( 
								eHDDMGR_SESSION_HANDLE txSessnHdnl, 
								eHDDMGR_TRANSFER_STATE txType, 
								XULONG kbytesTxfered )
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_TransferCallback)
	XSTATUS stat = XSTATUS_ERROR;
	XMSG	msg2Send = { 0 };
	E_eHDDMGR_MSG_TYPE msgType[E_eHDDMGR_FILE_TRANSFER_LAST] = { 
										E_eHDDMGR_MSG_TYPE_TX_STARTED,
										E_eHDDMGR_MSG_TYPE_TX_IN_PROGRESS,
										E_eHDDMGR_MSG_TYPE_TX_COMPLETED,
										E_eHDDMGR_MSG_TYPE_TX_ERROR_OCCURED,
										E_eHDDMGR_MSG_TYPE_TX_ABORTED };
	XUSHORT clientIdCounter;											
	XCLIENT_NOTIFY_FILTER_DATA filter_data;
	XNOTIFY_PAYLOAD msg;


	XDEBUG_HIGH_REPORT_4(0u,"eHDDMGR_TransferCallback=%d,Tx Type=%d,KBTxfered=%u,msgtype=%d",
											txSessnHdnl,
											txType,
											kbytesTxfered,
											msgType[txType]);
	if ( ( txType == E_eHDDMGR_FILE_TRANSFER_NONE) || 
		 ( txType == E_eHDDMGR_FILE_TRANSFER_LAST) )
	{
		XDEBUG_LOW_REPORT_1(0u,"Invalid Transfer State = %d", txType );
		return;
	}
	
	for ( clientIdCounter = 0; clientIdCounter < eHDDMGR_MAX_CLIENTS; ++clientIdCounter )
	{
		if ( eHDDMgrClientsList[clientIdCounter].notifyFunc != XNULL )
		{
			(eHDDMgrClientsList[clientIdCounter].notifyFunc) ( clientIdCounter,msgType[txType],
																&kbytesTxfered,
																eHDDMgrClientsList[clientIdCounter].clientData );
		}	
		else
		{

			filter_data.type = XCLIENT_NOTIFY_FILTER_TYPE_UNDEF;
			msg.result.unsigned_short_val[0] = msgType[txType];			
			stat = XCLIENT_SendNotification(	
											eHDDMgrClientID,
											eHDDMgrClientsList[clientIdCounter].clientID,
											E_eHDDMGR_NOTIFY_eHDD_ACTIVITY, 
											0, 
											msgType[txType],
											&filter_data );
			if ( XSTATUS_OK != stat )
			{
				XDEBUG_LOW_REPORT_1(0u,"Unable to post TX CB, Stat=%d",stat);
				return;
			}
		}
	}

	if ( msgType[txType] != E_eHDDMGR_MSG_TYPE_TX_IN_PROGRESS) 
	{
		msg2Send.XCLASS = eHDDMGR_POST2PSCTASK;	
		msg2Send.XTYPE = msgType[txType];
		msg2Send.info.l[0] = txSessnHdnl;
		msg2Send.info.l[1] = kbytesTxfered;		
		eHDDMGR_PostMsg2Task ( &msg2Send );
	}
}

PRVFUNC XSTATUS eHDDMGR_DoPostProcessing ( XCHAR*srcFolderPath,XPROGHANDLE progHandle  )
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_DoPostProcessing)
	XSTATUS stat = XSTATUS_ERROR;
	XUCHAR	diskUniqueID [ XDEVMAN_MAX_UNIQUE_DISK_ID_LEN ] = { 0 };
	XCDATA	uniqueIdData;	
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;

	stat = CATALOG_GetHandle (&cat_handle);
	XERR_OK_GO(stat);

	stat = XCATALOG_SetPropNumber(
						cat_handle,
						progHandle,
						E_XCATALOG_PROP_CONTENT_MOVE_STATE,
						E_XCATALOG_CONTENT_MOVE_STATE_POST_PROCESSING );

	XERR_OK_GO(stat);
	XDEBUG_LOW_REPORT_1(0u,"Post Processing for proghandle = %d", progHandle );

	XERR_GO( destDevLDHandle != XDEVMAN_ILLEGAL_HANDLE );
	uniqueIdData.data = diskUniqueID;
	uniqueIdData.length = XDEVMAN_MAX_UNIQUE_DISK_ID_LEN;
	stat = XDEVMAN_GetLogicalDeviceProp (
					destDevLDHandle,
					XDEVMAN_LOGICAL_DEVICE_PROP_DISK_UNIQUE_ID,
	(XDATA*)&uniqueIdData );
	XERR_OK_GO(stat);
	
	stat =  eHDDMGR_SAMIF_RemoveDir(srcFolderPath);
	XDEBUG_LOW_REPORT_1(0u,"Directory Removed..Stat = %d", stat );
	/*Ignore the error status as it will be removed on Ghost Cleanup*/
//	XERR_OK_GO(stat);

	XDEBUG_LOW_REPORT_1(0u,"Unique Id Data= %s",uniqueIdData.data );
	stat = XCATALOG_SetPropString(
						cat_handle, 
					progHandle, 
					E_XCATALOG_PROP_UNIQUE_DISK_ID, 
							diskUniqueID );
	XERR_OK_GO(stat);
	
	/*
	 * Transfer is completed. So update the catalog property and
	 * proceed with the transfer of next event from the tx queue
	 */
	stat = XCATALOG_SetPropNumber(
					cat_handle,
					progHandle,
					E_XCATALOG_PROP_CONTENT_MOVE_STATE,
					E_XCATALOG_CONTENT_MOVE_STATE_COMPLETE );

	XDEBUG_LOW_REPORT_2(0u, "+++++++Transfer of Event[%s] Completed... End Time[%lu]\n\n", srcFolderPath, X_NDS_OS_Get_Time_In_Ticks());

	XDEBUG_EXIT_POINT;
	XDEBUG_APIEXIT_1(0u, "Returning from eHDDMGR_DoPostProcessing with status = %d", stat);
	return stat;
}

static XPROGHANDLE ignoredEvtsList [ XCATALOG_MAX_SIZE ];
static XUSHORT noOfIgnoredEvts;

PRVFUNC XBOOL eHDDMGR_IsIgnoredEvt ( XPROGHANDLE progHandle )
{
	XUSHORT eventIndex = 0;
	XBOOL	isIgnored = XFALSE;
		
	while ( eventIndex < noOfIgnoredEvts )
	{
		if ( ignoredEvtsList[eventIndex] == progHandle)
		{
			isIgnored = XTRUE;
			break;
		}
		++eventIndex;	
	}
	return isIgnored;
}

PRVFUNC void eHDDMGR_AddToIgnoreEvtsQ ( XPROGHANDLE progHandle )
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_AddToIgnoreEvtsQ)

	if ( eHDDMGR_IsIgnoredEvt ( progHandle ) == XFALSE )
	{
		ignoredEvtsList[noOfIgnoredEvts] = progHandle;
		++noOfIgnoredEvts;	
		XDEBUG_LOW_REPORT_2(0u, "eHDDMGR_AddToIgnoreEvtsQ progHandle=%d,noOfIgnoredEvts=%d\n",\
																		progHandle, noOfIgnoredEvts );		
	}
}

PRVFUNC	XSTATUS eHDDMGR_GetAnItemFromTxQ ( 
									eHDDMGR_TRANSFER_MODE transferMode, 
									XPROGHANDLE *topItemprogHandle,
									XUSHORT numOfEvents,
									XUSHORT	itemIndex )
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_GetAnItemFromTxQ)
	XSTATUS stat = XSTATUS_ERROR;
	XTIME currentTime=XTIME_NULL,evtStartTime=XTIME_NULL, evtEndTime=XTIME_NULL;
	XDURATION evtDuration = XDURATION_NULL;
	XPROGHANDLE progHandle = XPROGHANDLE_ILLEGAL;	
	XBOOL isIpvod = XFALSE;
		
	switch ( transferMode )
	{
		case eHDDMGR_TRANSFER_MODE_AUTO:
		{

			XUSHORT evtIndex = itemIndex;

			while ( evtIndex < numOfEvents ) 
			{
				stat = XCATALOG_GetItem(txViewcatHandle,topItemprogHandle,evtIndex );
				XERR_OK_GO(stat);
				progHandle = *topItemprogHandle;

				if ( eHDDMGR_IsIgnoredEvt ( progHandle ) == XFALSE )
				{
					break;
				}
				else
				{
					XDEBUG_LOW_REPORT_3(0u, "Ignored evt=%d,evtIndex=%d,stat=%d",progHandle,evtIndex,stat);				
					++evtIndex;
					stat = XCATALOG_FreeProgramHandle (txViewcatHandle,progHandle); 
					XERR_OK_GO(stat);
				}
			} 	

			if ( evtIndex >= numOfEvents )
			{
				*topItemprogHandle = XPROGHANDLE_ILLEGAL;
				stat = XSTATUS_NOT_AVAILABLE;
			}

			/* check for  IPVOD assets */
			stat = XCATALOG_GetPropBool(txViewcatHandle,progHandle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIpvod);

			XDEBUG_HIGH_REPORT_1(0u,"isIpvod = %d",isIpvod);
			if((isIpvod == XTRUE) && (stat == XSTATUS_OK))
			{
				return XSTATUS_OK;
			}
			/* 
			 * For full/parital recorded events check if the current time is past 
			 * that the event's end duration + EGT. If past then start the transfer
			 */
			stat = TDATE_GetCurrent(&currentTime);
			if (stat == XSTATUS_OK) 
			{
				evtStartTime.milli = 0;
				stat = XCATALOG_GetPropNumber (
									txViewcatHandle, 
									progHandle, 
									E_XCATALOG_PROP_START_TIME_EXTENDED, 
									(XULONG*) &(evtStartTime.time) );
			}
			if (stat == XSTATUS_OK)
			{
				stat = XCATALOG_GetPropNumber (
									txViewcatHandle, 
									progHandle, 
									E_XCATALOG_PROP_DURATION_EXTENDED, 
									(XULONG *)&evtDuration);
			}

			if (stat == XSTATUS_OK)
			{
				evtEndTime = TDATE_Add(evtStartTime,evtDuration);
				evtEndTime = TDATE_Add(evtEndTime,end_guard_time);
				XDEBUG_HIGH_REPORT_2(0u,"time_sec = %d, time_mili = %d \n", 
														evtEndTime.time, evtEndTime.milli);
				XDEBUG_HIGH_REPORT_1(0u,"duration = %d \n", evtDuration);
				XDEBUG_HIGH_REPORT_2(0u,"current time sec = %d, current time mili = %d \n", 
														currentTime.time, currentTime.milli);
				
				if (TDATE_Diff (evtEndTime, currentTime) <= 0)
				{
					stat = XSTATUS_OK;
				}
				else
				{
					stat = XCATALOG_FreeProgramHandle (txViewcatHandle,progHandle);	
					stat = XSTATUS_NOT_AVAILABLE;
				}
			}			
		}
		break;
		
		case eHDDMGR_TRANSFER_MODE_MANUAL:
		{
			/*TBD*/
		}
		break;
		
		default:
		break;	
	}

	XDEBUG_EXIT_POINT;
	XDEBUG_APIEXIT_1(0u, "Returning from eHDDMGR_GetAnItemFromTxQ with status = %d", stat);
	return stat;	
}

PUBFUNC XSTATUS eHDDMGR_ProcessMsg ( 
								_in_ XULONG msg_Id, 
								_in_ XMESSAGE_INFO* msgRecv )
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_ProcessMsg)
	XSTATUS stat = XSTATUS_ERROR;
	XSTATUS cat_lock_stat = XSTATUS_ERROR;
	XSTATUS monitorStat = XSTATUS_OK;
	XSTATUS deviceNeedStat = XSTATUS_OK;
	XCHAR 	srcFullFilePath [ eHDDMGR_MAX_PATH_SIZE ] = { 0 };
	XCHAR 	destFullFilePath [ eHDDMGR_MAX_PATH_SIZE ]= { 0 };	
	static XCHAR	src_folder_path[XFILE_FULL_PATH_NAME_MAX_LEN] = { 0 };
	static XCHAR	dest_folder_path[XFILE_FULL_PATH_NAME_MAX_LEN] = { 0 };
	static XPROGHANDLE txViewTopItemprogHandle = XPROGHANDLE_ILLEGAL;
	static XBOOL isTxngEvtDeleted = XFALSE;
	XBOOL	bIsPlaying = XFALSE;
	XULONG actualProgSize = 0;
	XSTATUS handle_stat = XSTATUS_NOT_INITIALIZED;
	//XBOOL bIsValid = XTRUE;

	XDEBUG_LOW_REPORT_3(0u,"msg_Id=%d::Msg[0]=%d::Msg[1]=%d",
											msg_Id,msgRecv->l[0],msgRecv->l[1] );

	switch ( msg_Id )
	{
		case XTV_INIT_eHDDMGR_ACTIVATION:
		{
			if ( msgRecv->l[0] == XTRUE )
			{
				stat = eHDDMGR_Activate_eHDD( (XDEVMAN_LOGICAL_DEVICE_HANDLE)msgRecv->l[1],eHDDMGR_DISK_ACTIVATION_PREPARE );
			}
			else if ( msgRecv->l[0] == XFALSE )
			{
				stat = eHDDMGR_Deactivate_eHDD( (XDEVMAN_LOGICAL_DEVICE_HANDLE)msgRecv->l[1]);			
			}
			/*Return from here since the exit point has things that will be
			 *done only for transfer
			 */		
			return stat;	
		}
		break;

		case XTV_INIT_EXTERNAL_GHOST_CLEAN_COMPLETED:
		{
			XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice;
			XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO deviceSearchInfo = { 0 };				

			deviceSearchInfo.key = E_XDEVMAN_LOGICAL_DEVICE_SEARCH_KEY_TYPE_DRIVE_LETTER; 
			strcpy ( (char*)deviceSearchInfo.value.driveLetter,(char*)msgRecv->c);
			stat = XDEVMAN_FindLogicalDeviceHandle( &deviceSearchInfo,&hLDevice );
			
			if (stat == XSTATUS_OK )
			{
			stat = eHDDMGR_Activate_eHDD( hLDevice,eHDDMGR_DISK_ACTIVATION_EXECUTE );
			}	
			/*Return from here since the exit point has things that will be
			 *done only for transfer
			 */		
			return stat;	
		}
		break;
		
		case E_eHDDMGR_MSG_TYPE_TX_EVT_PLAY_STOPPED:
		{
			XCHAR	playback_folder_path[XFILE_FULL_PATH_NAME_MAX_LEN] = { 0 };
			XPROGHANDLE playbackprogHandle = XPROGHANDLE_ILLEGAL;
			XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
			XCATALOG_CONTENT_MOVE_STATE	moveState;
			XSTATUS retStat = XSTATUS_OK;
			
			playbackprogHandle = msgRecv->l[1];
			retStat = CATALOG_GetHandle (&cat_handle);

			if ( retStat == XSTATUS_OK )
			{
				retStat = XCATALOG_GetPropNumber(
								cat_handle,
								playbackprogHandle,
								E_XCATALOG_PROP_CONTENT_MOVE_STATE,
								(XULONG*)&moveState );

				if ( moveState == E_XCATALOG_CONTENT_MOVE_STATE_WAIT_FOR_PLAYBACK_END )
				{
					retStat = XCATALOG_GetPropString(
										cat_handle,
										playbackprogHandle,
										E_XCATALOG_PROP_FULL_FILE_PATH,
										(XUCHAR*)playback_folder_path );
					if ( retStat == XSTATUS_OK )
					{
						retStat = eHDDMGR_DoPostProcessing(
											playback_folder_path,
											playbackprogHandle );

					}
				}
			}	
			return retStat;			
		}
		break;
			
		case E_eHDDMGR_MSG_TYPE_TX_PREPARE:
		{
			XCHAR		fileName[XFILE_FULL_PATH_NAME_MAX_LEN+1] = { 0 };
			XDEVMAN_LOGICAL_DEVICE_INFO DeviceInfo =  { 0 };
			XQUOTA_PART_HANDLE	srcDiskquotaPartHandle = XQUOTA_PART_ILLEGAL;
			XQUOTA_PART_HANDLE	destDiskquotaPartHandle = XQUOTA_PART_ILLEGAL;			
			XPROGRAM_ID prog_Id = XPROGRAM_ID_ILLEGAL;			
			XULONG  numOfEntries = 0;
			eHDDMGR_CONFLICT_HANDLER_PARAMS dscconflictHandler = { 0 }; 
			XDURATION  remDurationInSecs = XDURATION_NULL;
			XULONG		freeSizeInKB = 0;	
			XPROGHANDLE progHandle = XPROGHANDLE_ILLEGAL;
			//stat = eHDDMGR_ValidateTxCriteria(&bIsValid);

		   /*
			* If entitlement is disabled, don't do transfer. But start Quota
			* monitoring again.So setting montior & device need status as IN_USE 
			*/
			if ( bIseHddEntitled == XFALSE )
			{
				eHDDMGR_SET_STAT_IN_USE;
				XERR_CHECK_RAISE(0,stat, XSTATUS_EHDD_NOT_ENABLED);
			}

			stat = XCATALOG_GetNumItems(txViewcatHandle,&numOfEntries);
			XERR_OK_GO(stat);
			XDEBUG_LOW_REPORT_1(0u,"XCATALOG_GetNumItems = %d",numOfEntries);

		   /*
			* Current tx Q is complete.Since quota monitoring was disabled, 
			* start Quota monitoring again.So setting montior & device need 
			* status as IN_USE 
			*/
			if (numOfEntries==0) 
			{
				if (msgRecv->l[0] == XQUOTA_PART_ILLEGAL)
				{
					eHDDMGR_SET_STAT_IN_USE;
					XERR_CHECK_RAISE(0,stat,XSTATUS_NOT_AVAILABLE);
				}
				else
				{
					/*No items in TxQ. So return from here*/
					return stat;
				}	
			}

			progHandle = txViewTopItemprogHandle;

			/*Get the top most item from the content transfer queue*/
			handle_stat = eHDDMGR_GetAnItemFromTxQ(
									txMode,
									&txViewTopItemprogHandle,
									numOfEntries,
									eHDDMGR_TOP_MOST_ITEM );
			if ( handle_stat != XSTATUS_OK )
			{
				/*
				 * If prepare notification is for next event in Q for transfer & 
				 * there is no event ready for transfer, enable quota monitoring
				 */
				if (msgRecv->l[0] == XQUOTA_PART_ILLEGAL)
				{
					eHDDMGR_SET_STAT_IN_USE;
				}	
				stat = handle_stat;
			}
			XERR_OK_GO(stat);
			/*
			 * When PB is started for an event being xfered, on transfer completion no PP 
			 * will take place. In this case if next event also starts to transfer and PB 
			 * is triggered then previous PB will be stopped and PP will happen. After
			 * PP completes,prepare notification is posted ( normal process). Ignore the 
			 * msg, if the same event is been transfered
			 */
			XERR_CHECK_RAISE((progHandle!=txViewTopItemprogHandle),stat,XSTATUS_OK);

			monitorStat = eHDDMGR_MonitorQuotaForTransfer(srcDevLDHandle,XFALSE);
			XDEBUG_HIGH_REPORT_1(0u,"monitorStat = %d",monitorStat);					
			XERR_OK_GO(monitorStat);
			monitorStat = XSTATUS_IN_USE; 

			deviceNeedStat = eHDDMGR_DevicePowerNeed(XTRUE);
			XDEBUG_HIGH_REPORT_1(0u,"deviceNeedStat = %d",deviceNeedStat);
			XERR_OK_GO(deviceNeedStat);
			deviceNeedStat = XSTATUS_IN_USE;

			if ( txSessionHandle == eHDDMGR_INVALID_SESSION_HANDLE )
			{
				stat = eHDDMGR_SessionCreate ( 
									E_eHDDMGR_CONTENT_TYPE_HDD2HDD_FILE_COPY,
									&txSessionHandle );
				XDEBUG_HIGH_REPORT_2(0u,"eHDDMGR_SessionCreate stat = %d:txSessionHandle=%d",stat,txSessionHandle);
				XERR_OK_GO(stat);

				stat = eHDDMGR_SetSessionParams ( 
										txSessionHandle,
										0,
										eHDDMGR_TransferCallback,
										( E_eHDDMGR_CALLBACK_TRANSFER_STATE | \
										E_eHDDMGR_CALLBACK_TRANSFER_PROGRESS ) );
				XDEBUG_HIGH_REPORT_1(0u,"eHDDMGR_SetSessionParams stat = %d",stat);				
				XERR_OK_GO(stat);			
			}
			if ( msgRecv->l[0] != XQUOTA_PART_ILLEGAL )
			{
				srcDiskquotaPartHandle = msgRecv->l[0];
			}	
			else
			{
				stat = XQUOTA_GetPartHandle ( srcDevLDHandle,XQUOTA_ID_USER,&srcDiskquotaPartHandle );
				XERR_OK_GO(stat);
			}

			XDEBUG_LOW_REPORT_1(0u,"txViewTopItemprogHandle = %d",txViewTopItemprogHandle);

			stat = XCATALOG_GetPropString(
								txViewcatHandle,
								txViewTopItemprogHandle,
								E_XCATALOG_PROP_FULL_FILE_PATH,
								(XUCHAR*)src_folder_path );
			XERR_OK_GO(stat);						
			XDEBUG_LOW_REPORT_1(0u,"src_folder_path=%s",src_folder_path);

			strcpy ( (char*)dest_folder_path, (char*)src_folder_path);

			stat = XCATALOG_GetProgramId(
								txViewcatHandle,
								txViewTopItemprogHandle,
								&prog_Id );
			XERR_OK_GO(stat);
			XDEBUG_HIGH_REPORT_1(0u,"prog_Id=%d",prog_Id);			

			stat = XCATALOG_GetPropLong(
								txViewcatHandle,
								txViewTopItemprogHandle,
								E_XCATALOG_PROP_PROGRAM_SIZE_KB,
								&actualProgSize );
			XERR_OK_GO(stat);	
			
			stat = XQUOTA_GetPartHandle( destDevLDHandle,XQUOTA_ID_USER,&destDiskquotaPartHandle );
			XERR_OK_GO(stat);						
			
			stat = XQUOTA_GetFreeSizeInKB(destDiskquotaPartHandle,&freeSizeInKB);
			XERR_OK_GO(stat);

			XDEBUG_LOW_REPORT_2(0u, "actualProgSizeinKB = %d,freeSizeInKB = %d",
															actualProgSize,freeSizeInKB );

			if ( freeSizeInKB >= actualProgSize ) 
			{
				XCHAR*	separator = XNULL;
				
				stat = XDEVMAN_GetDeviceInfo ( destDevLDHandle,&DeviceInfo );
				XERR_OK_GO(stat);

				stat = XCATALOG_SetPropNumber(
						   txViewcatHandle,
						   txViewTopItemprogHandle,
						   E_XCATALOG_PROP_CONTENT_MOVE_STATE,
						   E_XCATALOG_CONTENT_MOVE_STATE_PREPARING );
				
				XERR_OK_GO(stat);

				/*Set the transfer State & Disk ID */
				dest_folder_path[0] = DeviceInfo.deviceSpec.diskInfo.driveLetter[0];
				XDEBUG_LOW_REPORT_1(0u,"dest_folder_path=%s",dest_folder_path);

				stat = eHDDMGR_SAMIF_CreateDir(dest_folder_path);
				XDEBUG_HIGH_REPORT_1(0u,"CreateDir=%d",stat);

				stat =	eHDDMGR_SAMIF_RetrieveFirstFileName(src_folder_path,fileName);
				XDEBUG_LOW_REPORT_1(0u,"First FileName=%s",fileName );
				if ( ( stat != XSTATUS_OK ) && (fileName[0] == '\0') ) 
				{
					eHDDMGR_SAMIF_RetrieveDone();
					XERR_GO(0);
				}
				while ( ( strcmp((char*)fileName,".") == 0 ) ||\
						( strcmp((char*)fileName,"..")== 0 ) ||\
						(fileName[0] == '\0') )
				{
					stat =	eHDDMGR_SAMIF_RetrieveNextFileName(src_folder_path,fileName);
					XDEBUG_LOW_REPORT_1(0u,"fileName=%s",fileName);

					separator = (XCHAR*) strchr( (char*)fileName,'.');
					XERR_CHECK_RAISE_S((separator!=XNULL),stat,XSTATUS_INVALID_PARAMS);
					XDEBUG_HIGH_REPORT_1(0u,"Extension=%s",separator+1);

					if ( ( strcmp ( (char*)separator+1,"ext") == 0 )||\
						 ( strcmp ( (char*)separator+1,"EXT") == 0))
					{
						stat =	eHDDMGR_SAMIF_RetrieveNextFileName(src_folder_path,fileName);
						XDEBUG_HIGH_REPORT_1(0u,"ext file so. next fileName=%s",fileName);
					}

					if ( ( stat != XSTATUS_OK ) && (fileName[0] == '\0') ) 
					{
						eHDDMGR_SAMIF_RetrieveDone();
						XERR_GO(0);
				       }
				}
	
				sprintf ( (char*)srcFullFilePath,"%s\\%s", src_folder_path, fileName );
				sprintf ( (char*)destFullFilePath,"%s\\%s", dest_folder_path, fileName );

				XDEBUG_LOW_REPORT_2(0u,"Src Path = %s, Dest Path = %s",
														srcFullFilePath,
														destFullFilePath);
				stat = eHDDMGR_SetTransferParams ( 
										txSessionHandle,
										srcFullFilePath,
										destFullFilePath );
				XERR_OK_GO(stat);				
				
				stat = eHDDMGR_StartTransfer ( txSessionHandle );
				XDEBUG_LOW_REPORT_1(0u,"eHDDMGR_StartTransfer stat = %d",stat);			
				XERR_OK_GO(stat);	

				stat = XCATALOG_SetPropNumber(
							txViewcatHandle,
							txViewTopItemprogHandle,
							E_XCATALOG_PROP_CONTENT_MOVE_STATE,
							E_XCATALOG_CONTENT_MOVE_STATE_COPY_IN_PROGRESS );
				XDEBUG_HIGH_REPORT_1(0u,"CONTENT_MOVE_STATE set prop stat = %d",stat);
				XDEBUG_LOW_REPORT_2(0u, "+++++++Transfer of Event[%s] Started...Start Time[%lu]",
															src_folder_path,X_NDS_OS_Get_Time_In_Ticks());
				bWaitForTx2Complete = XTRUE;
			}
			else
			{
				stat = XQUOTA_GetFreeSizeInSeconds(srcDiskquotaPartHandle,&remDurationInSecs);
				XERR_OK_GO(stat);
				
				if ( remDurationInSecs <= eHDDMGR_DSC_THRESHOLD_DURATION )
				{
					dscconflictHandler.action = eHDDMGR_CONFLICT_HANDLER_RESOLVE_DSC;
					dscconflictHandler.quotaPartHndl = destDiskquotaPartHandle;
					dscconflictHandler.progId = prog_Id;
					stat = XSETUP_GetDeletionMode(&dscconflictHandler.deletionMode);
					if ( stat == XSTATUS_OK) 
					{
						stat = eHDDMGR_InvokeConflictHandler(&dscconflictHandler);
					}
				}	
				stat = XSTATUS_DISK_FULL;
			}	
		}
		break;

		case E_eHDDMGR_MSG_TYPE_TX_COMPLETED:
		{
			XCHAR	fileName[XFILE_FULL_PATH_NAME_MAX_LEN+1] = { 0 };
			XCHAR* separator= XNULL;
			XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;			
			XDEBUG_LOW_REPORT_1(0u,"Transfer of a File Completed...Tx KBytes[%lu]", msgRecv->l[1]);

			//stat = eHDDMGR_ValidateTxCriteria(&bIsValid);
			if ( bIseHddEntitled == XFALSE )
			{
				stat = eHDDMGR_SAMIF_RetrieveDone( );
				eHDDMGR_SET_STAT_IN_USE;
				XERR_CHECK_RAISE(0,stat, XSTATUS_EHDD_NOT_ENABLED);
			}
			
			stat =	eHDDMGR_SAMIF_RetrieveNextFileName(src_folder_path,fileName);
			if ( stat == XSTATUS_OK	 )
			{
				separator = (XCHAR*)strchr( (char*)fileName,'.');
				XERR_CHECK_RAISE_S((separator!=XNULL),stat,XSTATUS_INVALID_PARAMS);
				XDEBUG_HIGH_REPORT_1(0u,"Extension=%s",separator+1);
				if ( ( strcmp ( (char*)separator+1,"ext") == 0 )||\
					 ( strcmp ( (char*)separator+1,"EXT") == 0))
				{
					stat =	eHDDMGR_SAMIF_RetrieveNextFileName(src_folder_path,fileName);
					XDEBUG_HIGH_REPORT_1(0u,"ext file so. next fileName=%s",fileName);
				}
				XDEBUG_LOW_REPORT_2(0u,"src_folder_path =%s::fileName=%s",src_folder_path,fileName);
			}	
			if ( ( stat != XSTATUS_OK ) && ( fileName[0] == '\0' ) )
			{
				stat = eHDDMGR_SAMIF_RetrieveDone();

				XERR_OK_GO(stat);	

				cat_lock_stat = XCATALOG_Lock (txViewcatHandle);
				if ((cat_lock_stat != XSTATUS_OK) && (stat == XSTATUS_OK))
				{
					stat = cat_lock_stat;
				}

				stat = CATALOG_GetHandle (&cat_handle);
				if ( stat == XSTATUS_OK )
				{
				stat = XCATALOG_GetPropBool(
									cat_handle,
									txViewTopItemprogHandle,
									E_XCATALOG_PROP_PLAYING,
									&bIsPlaying );
				}			
 				XDEBUG_LOW_REPORT_1(0u,"bIsPlaying=%d",bIsPlaying);
				if ( bIsPlaying == XFALSE )
				{
					stat = eHDDMGR_DoPostProcessing(src_folder_path,txViewTopItemprogHandle);
					XERR_CHECK_RAISE_S((stat==XSTATUS_OK),stat,XSTATUS_NOT_AVAILABLE);
				} 
				else
				{
					eHDDMGR_SET_STAT_IN_USE;
					stat = XSTATUS_NOT_AVAILABLE;
				}
			}
			else
			{
				sprintf ( (char*)srcFullFilePath,"%s\\%s", src_folder_path, fileName );
				sprintf ( (char*)destFullFilePath,"%s\\%s", dest_folder_path, fileName );
				XDEBUG_LOW_REPORT_2(0u,"Src Path = %s, Dest Path = %s",
														srcFullFilePath,
														destFullFilePath);

				stat = eHDDMGR_SetTransferParams ( 
										txSessionHandle,
										srcFullFilePath,
										destFullFilePath );
				XERR_OK_GO(stat);				

				stat = eHDDMGR_StartTransfer ( txSessionHandle );
				XDEBUG_LOW_REPORT_1(0u,"eHDDMGR_StartTransfer stat = %d",stat);			
				XERR_OK_GO(stat);	

				bWaitForTx2Complete = XTRUE;
			}
		}
		break;

		case E_eHDDMGR_MSG_TYPE_TX_STOP:
		{
			XERR_CHECK_RAISE((txSessionHandle == msgRecv->l[0]),stat,XSTATUS_INVALID_HANDLE);
			XDEBUG_LOW_REPORT_2(0u,"TopItemprogHandle=%d,RecvHandle=%d",
														txViewTopItemprogHandle,msgRecv->l[1]);
			if ( txViewTopItemprogHandle != msgRecv->l[1] )
			{
				return XSTATUS_OK;
			}
			stat = eHDDMGR_StopTransfer(txSessionHandle);
			XERR_OK_GO(stat);
			isTxngEvtDeleted = XTRUE;
		}
		break;

		case E_eHDDMGR_MSG_TYPE_TX_ERROR_OCCURED:
		{
			XDEBUG_LOW_REPORT_1(0U," Check if eHDD Disconnected = %d",iseHDDDisconnection);
			if ( iseHDDDisconnection == XFALSE )
			{
				/* Disk Read/Write/Seek Error Occured. Ignore the event for further transfer */
				eHDDMGR_AddToIgnoreEvtsQ(txViewTopItemprogHandle);
				eHDDMGR_SET_STAT_IN_USE;
				stat = XSTATUS_NOT_AVAILABLE;
				break;
			}
		}

		case E_eHDDMGR_MSG_TYPE_TX_ABORTED:
		{
			if ( eHDDMGR_INVALID_SESSION_HANDLE != txSessionHandle )
			{
				XERR_CHECK_RAISE(txSessionHandle == msgRecv->l[0],stat,XSTATUS_INVALID_HANDLE);

				stat = eHDDMGR_SessionDestroy(msgRecv->l[0]);
				XDEBUG_LOW_REPORT_1(0u,"SesnDestroy stat=%d",stat);
				XERR_OK_GO(stat);
				
				bWaitForTx2Complete = XFALSE;
				txSessionHandle = eHDDMGR_INVALID_SESSION_HANDLE;
				XDEBUG_LOW_REPORT_2(0u,"bWaitForTx2Complete =%d,txSessionHandle=%d",
														bWaitForTx2Complete,txSessionHandle);
				txViewTopItemprogHandle = XPROGHANDLE_ILLEGAL;
				if ( isTxngEvtDeleted == XTRUE )
				{
					eHDDMGR_SET_STAT_IN_USE;
					stat = XSTATUS_NOT_AVAILABLE;
					isTxngEvtDeleted = XFALSE;
				}	
			}	
		}
		break;
		
		case E_eHDDMGR_MSG_TYPE_TX_STARTED:
		case E_eHDDMGR_MSG_TYPE_TX_IN_PROGRESS:
		{
			/* If Needed Notify Accordingly */
			return XSTATUS_OK;
		}
		break;

		default:
		XDEBUG_LOW_REPORT_1(0u,"UnExpected Msg!!!!msg_Id=%d",msg_Id);
		return XSTATUS_OK;
	}
	
	XDEBUG_EXIT_POINT;
	/*free program handle*/
	if (handle_stat == XSTATUS_OK)
	{
		handle_stat = XCATALOG_FreeProgramHandle (
									txViewcatHandle, 
									txViewTopItemprogHandle);
	}
	if ( stat != XSTATUS_OK )
	{
		bWaitForTx2Complete = XFALSE;

		if ( (stat == XSTATUS_NOT_AVAILABLE) || ( stat == XSTATUS_EHDD_NOT_ENABLED) )
		{
			txViewTopItemprogHandle = XPROGHANDLE_ILLEGAL;
		}
		if ( (monitorStat == XSTATUS_IN_USE) && (XDEVMAN_ILLEGAL_HANDLE != srcDevLDHandle))
		{
			stat = eHDDMGR_MonitorQuotaForTransfer(srcDevLDHandle,XTRUE); 
		}
		if ( deviceNeedStat == XSTATUS_IN_USE )
		{
			stat |= eHDDMGR_DevicePowerNeed(XFALSE);
		}
	}		
	if (cat_lock_stat == XSTATUS_OK)
	{
		cat_lock_stat = XCATALOG_Unlock (txViewcatHandle);
		if (cat_lock_stat != XSTATUS_OK)		
		{
			stat = cat_lock_stat;
		}
	}	
	XDEBUG_EAPIEXIT_1(0u, "Returning from eHDDMGR_ProcessMsg with status = %d", stat );	
	return stat;	
}

PRVFUNC XSTATUS eHDDMGR_PostMsg2Task( XMSG* recvMsg )
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_PostMsg2Task)
	XSTATUS stat = XSTATUS_ERROR;

	switch ( recvMsg->XCLASS )
	{
		case eHDDMGR_POST2XINITBGTASK:
		{
			XMESSAGE_INFO	msg_info;

			msg_info = recvMsg->info;
			stat = XInitChangeToBgContext(XTV_INIT_eHDDMGR_ACTIVATION, msg_info);
		}
		break;

		case eHDDMGR_POST2PSCTASK:
		{
			recvMsg->XCLASS = XTVSER_MSG_CLASS; 
			stat = XTV_SendMessage(recvMsg);
		}
		break;
		
		default:
		stat = XSTATUS_ERROR;	
		break;	
	}

	XDEBUG_APIEXIT_1(0u, "eHDDMGR_PostMsg2Task finished with status = %d", stat);
	return stat;
}

#if 0
/*test API. To be removed*/

void TriggerTransfer ( void );

void TriggerTransfer ( void )
{
	XDEBUG_DEFINE_FUNC(TriggerTransfer);
	XQUOTA_PART_HANDLE	quotaPartHandle = XQUOTA_PART_ILLEGAL;

	XQUOTA_GetPartHandle(0,XQUOTA_ID_USER,&quotaPartHandle);
	XDEBUG_HIGH_REPORT_0(0u,"~~~~~~~~~~~~~~~~~File Transfer Triggered~~~~~~~~~~~~\n\n");
	eHDDMGR_QuotaCallback(
			quotaPartHandle,
			XQUOTA_MONITOR_EVENT_USED_SIZE_PCT,XNULL,XNULL );
}

void EnableDisableEntitlement ( void )
{
	static XBOOL setReset = XTRUE;
	static XUCHAR test;
	XSTATUS stat;

	++test;
	if ( test & 1 )
	{
		stat = XSETUP_SetEntitlement(XSETUP_FEATURE_EHDD_ENTITLEMENT,setReset);
		setReset = !setReset;
	}	
}
#endif

