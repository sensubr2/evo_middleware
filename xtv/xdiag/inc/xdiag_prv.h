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
*  Project Name        :
*  Task/Module Name    : XDIAG
*  File Name           : xdiag_prv.h
*  Author              : PrabhuS
*  Creation Date       :
*
*  Description         : Private header files for xdiag.c
*
******************************************************************************/
#ifndef __XDIAG_PRV_H__
#define __XDIAG_PRV_H__

/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include <stdio.h> 
 
#include "xtvtypes.h"
#include "xdiag_version.h" 
#include "xdiag.h" 
#include "xdiag_utils.h"
#include "xdebug_ng.h" 
#include "xtvser_common.h" 
#include "x37_xdevman.h" 
#include "xdevman_xtv.h"
#include "x37_ctlg.h" 
#include "x37_setup.h" 
#include "xsetup.h"
#include "xstring.h"
#include "xutils.h" 
#include "x37_psched.h" 
#include "pscser_common.h" 
#include "xmalloc.h"  
#include "xtvfsapi.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define XDIAG_MAX_READ_PARAMS    				(40)
#define XDIAG_MAX_WRITE_PARAMS   				(0)
#define XDIAG_MAX_ACTION_TYPES   				(0)
#define XDIAG_SINGLE_INSTANCE    				(0)
#define XDIAG_FIRST_INDEX_VALUE  				(1)
#define XDIAG_ZERO_DIMENSION                               (0)
#define DISK_MODES 				 				(3)
#define DISK_MODE_SIZE           					(12)
#define DISK_MODE_AUTO			 				"AUTOMATIC"
#define DISK_MODE_WARNING	     					"WARNING"
#define DISK_MODE_MANUAL						"MANUAL"
#define XDIAG_MAX_ASSET_ID_LENGTH			(256)
#define XDIAG_PARAMS			 				(1) 
#define XDIAG_ITEMS				 				(9)
#define XDIAG_MAX_DEVICES  						(2)
#define XDIAG_ILLEGAL_LISTID					(-1)
#define XDIAG_NUM_OF_MILLISEC_IN_A_SEC		(1000)
#define XDIAG_NUM_OF_MILLISEC_IN_A_MIN		(60000)
#define XDIAG_NUM_OF_BYTES_IN_A_KB			(1024)



typedef enum _XDIAG_PARAMS_E
{
   
   PARAM_U_HDD_i_AVAILABLE_USER_QUOTA               			= PAN_PARAM_U_HDD_i_AVAILABLE_USER_QUOTA,
   PARAM_U_HDD_i_USER_QUOTA_SIZE                    				= PAN_PARAM_U_HDD_i_USER_QUOTA_SIZE,
   PARAM_U_HDD_i_AVAILABLE_NETWORK_QUOTA            		= PAN_PARAM_U_HDD_i_AVAILABLE_NETWORK_QUOTA,
   PARAM_U_HDD_i_NETWORK_QUOTA_SIZE                			= PAN_PARAM_U_HDD_i_NETWORK_QUOTA_SIZE,
   PARAM_U_HDD_i_AVAILABLE_DATA_PARTITION				= PAN_PARAM_U_HDD_i_AVAILABLE_DATA_PARTITION, 
   PARAM_U_HDD_i_DATA_PARTITION_SIZE 					= PAN_PARAM_U_HDD_i_DATA_PARTITION_SIZE,
   PARAM_U_PVR_SETTINGS_RECORD_SGT                				= PAN_PARAM_U_PVR_SETTINGS_RECORD_SGT,
   PARAM_U_PVR_SETTINGS_RECORD_EGT                				= PAN_PARAM_U_PVR_SETTINGS_RECORD_EGT,
   /*PARAM_PVR_SETTINGS_RECORD_AUTO_SGT          				= COREDIAG_API_PARAM_B_PVR_SETTINGS_RECORD_AUTO_SGT,
   PARAM_PVR_SETTINGS_RECORD_AUTO_EGT           				= COREDIAG_API_PARAM_B_PVR_SETTINGS_RECORD_AUTO_EGT,*/
   PARAM_S_PVR_SETTINGS_DISK_MANAGEMENT            			= PAN_PARAM_S_PVR_SETTINGS_DISK_MANAGEMENT,
   PARAM_U_PVR_NUM_USER_RECORDING                  			= PAN_PARAM_U_PVR_NUM_USER_RECORDING,
   PARAM_U_PDL_DOWNLOAD_NUMBER_OF_ENTRIES                  	= PAN_PARAM_U_PDL_DOWNLOAD_NUMBER_OF_ENTRIES,
   PARAM_U_RECORDED_EVENT_NUMBER_OF_ENTRIES                  	= PAN_PARAM_U_RECORDED_EVENT_NUMBER_OF_ENTRIES,
   PARAM_U_HARD_DISK_NUMBER_OF_ENTRIES                  			= PAN_PARAM_U_HARD_DISK_NUMBER_OF_ENTRIES,
   PARAM_U_PVR_SETTINGS_RB_DEPTH                  				= PAN_PARAM_U_PVR_SETTINGS_RB_DEPTH,
   PARAM_D_RECORDED_i_ACTUAL_START_TIME                    		= PAN_PARAM_D_RECORDED_i_ACTUAL_START_TIME,
   PARAM_S_RECORDED_i_EVENT_NAME                    				= PAN_PARAM_S_RECORDED_i_EVENT_NAME,
   PARAM_S_RECORDED_i_CHANNEL_NAME                  			= PAN_PARAM_S_RECORDED_i_CHANNEL_NAME,
   PARAM_S_RECORDED_i_EVENT_TYPE                    				= PAN_PARAM_S_RECORDED_i_EVENT_TYPE,
   PARAM_S_RECORDED_i_CHANNEL_NUMBER                			= PAN_PARAM_S_RECORDED_i_CHANNEL_NUMBER,
   PARAM_U_RECORDED_i_FILE_SIZE                     			 	= PAN_PARAM_U_RECORDED_i_FILE_SIZE,
   PARAM_U_RECORDED_i_DURATION                      				= PAN_PARAM_U_RECORDED_i_DURATION,
   PARAM_D_RECORDED_i_SCHEDULED_START_TIME                    	= PAN_PARAM_D_RECORDED_i_SCHEDULED_START_TIME,
   PARAM_S_RECORDED_i_QUOTA                      					= PAN_PARAM_S_RECORDED_i_QUOTA,
   PARAM_S_RECORDED_i_REASON                        				= PAN_PARAM_S_RECORDED_i_REASON,
   /*PARAM_FAILED_RECORDING_CHANNEL_NAME          				= COREDIAG_API_PARAM_S_FAILED_RECORDING_i_CHANNEL_NAME,
   PARAM_FAILED_RECORDING_EVENT_NAME                            		= COREDIAG_API_PARAM_S_FAILED_RECORDING_i_EVENT_NAME,
   PARAM_FAILED_RECORDING_SCHED_RECORDING_TIME  			= COREDIAG_API_PARAM_D_RECORDED_i_SCHEDULED_START_TIME,
   PARAM_FAILED_RECORDING_REASON                					= COREDIAG_API_PARAM_S_FAILED_RECORDING_i_REASON,*/
   PARAM_S_PDLD_i_ASSET_ID 								=PAN_PARAM_S_PDLD_i_ASSET_ID,
   PARAM_S_PDLD_i_ASSET_NAME                        				= PAN_PARAM_S_PDLD_i_ASSET_NAME,					
   PARAM_U_PDLD_i_DOWNLOAD_TIME                     				= PAN_PARAM_U_PDLD_i_DOWNLOAD_TIME,
   PARAM_D_PDLD_i_DOWNLOAD_START_TIME                    		= PAN_PARAM_D_PDLD_i_DOWNLOAD_START_TIME,
   PARAM_U_PDLD_i_ASSET_SIZE                     					= PAN_PARAM_U_PDLD_i_ASSET_SIZE,
   PARAM_S_PDLD_i_STATUS 									= PAN_PARAM_S_PDLD_i_STATUS,
   PARAM_U_PDLD_i_EXPECTED_FILE_SIZE						= PAN_PARAM_U_PDLD_i_EXPECTED_FILE_SIZE,
   PARAM_I_HDD_i_TEMPERATURE								= PAN_PARAM_I_HDD_i_TEMPERATURE,

/* Note: In case of updations ensure "XDIAG_MAX_READ_PARAMS" is updated accordingly */
   
} XDIAG_PARAMS_E;

typedef XSTATUS (*XDIAG_Get_Item)(COREDIAG_API_PARAM param, XPROGHANDLE progHandle, XUSHORT index, XBOOL isIPAsset, COREDIAG_API_ABSTRACT_DATA_STORAGE* pValue);
typedef XSTATUS (*XDIAG_Get_Param) (COREDIAG_API_PARAM param, COREDIAG_API_ABSTRACT_DATA_STORAGE* pValue);


/* Get the number of "read" parameters supported by the Component */
PRVFUNC COREDIAG_API_STATUS          XDIAG_INTL_GetNumberofReadParameters(int32_t * num_of_items);

/* Get the list of "read" parameters supported by the Component */
PRVFUNC COREDIAG_API_STATUS          XDIAG_INTL_GetReadParameterList(int32_t * num_of_items, COREDIAG_API_PARAM* pparam_list);

/*Get the number of instances of a parameter - placeholder */ 
PRVFUNC COREDIAG_API_STATUS          XDIAG_INTL_GetNumberofInstancesCB(COREDIAG_API_PARAM param, int32_t dimension, int32_t *numOfInst);

/* "Read" parameter API */
PRVFUNC COREDIAG_API_STATUS          XDIAG_INTL_GetParameter(COREDIAG_API_REQ_H reqH, COREDIAG_API_PARAM param, const COREDIAG_PARAM_IVECTOR_t iVec, COREDIAG_API_ABSTRACT_DATA_STORAGE *pValue);

/* Prepare for List access*/
PRVFUNC COREDIAG_API_STATUS          XDIAG_INTL_CreateList(COREDIAG_API_REQ_H reqH, const COREDIAG_API_PARAM *params, uint32_t numParams);

/*Get the instance range*/
PRVFUNC COREDIAG_API_STATUS  		 XDIAG_INTL_GetInstanceRangeCB(COREDIAG_API_PARAM param, int32_t dimension, uint32_t *pFirstIndex, uint32_t *pNumInstances);


/*Destroy list created*/
PRVFUNC COREDIAG_API_STATUS          XDIAG_INTL_DestroyList(COREDIAG_API_REQ_H reqH);

/*Get Item in List */
PRVFUNC XSTATUS                      XDIAG_INTL_GetItemInList(COREDIAG_API_PARAM  param,XUSHORT listIndex,COREDIAG_API_ABSTRACT_DATA_STORAGE * pValue);

/*PRVFUNC void         XDIAG_CbkIntlNotify (XDEVMAN_LOGICAL_DEVICE_HANDLE devintlhandle, XDEVMAN_STATE_TYPE stateType,	XUSHORT oldState, XUSHORT newState, XULONG nData);*/


PRVFUNC XSTATUS XDIAG_GetEventName(COREDIAG_API_PARAM param, XPROGHANDLE pProgHandle, XUSHORT listIndex, XBOOL isIPAsset, COREDIAG_API_ABSTRACT_DATA_STORAGE * pValue);
PRVFUNC XSTATUS XDIAG_GetChannelName(COREDIAG_API_PARAM param, XPROGHANDLE pProgHandle, XUSHORT listIndex,XBOOL isIPAsset,COREDIAG_API_ABSTRACT_DATA_STORAGE * pValue);
PRVFUNC XSTATUS XDIAG_GetChannelNumber(COREDIAG_API_PARAM param, XPROGHANDLE pProgHandle, XUSHORT listIndex,XBOOL isIPAsset,COREDIAG_API_ABSTRACT_DATA_STORAGE * pValue);
PRVFUNC XSTATUS XDIAG_GetEventType(COREDIAG_API_PARAM param, XPROGHANDLE pProgHandle, XUSHORT listIndex,XBOOL isIPAsset,COREDIAG_API_ABSTRACT_DATA_STORAGE * pValue);
PRVFUNC XSTATUS XDIAG_GetFileSize(COREDIAG_API_PARAM param, XPROGHANDLE pProgHandle, XUSHORT listIndex,XBOOL isIPAsset,COREDIAG_API_ABSTRACT_DATA_STORAGE * pValue);
PRVFUNC XSTATUS XDIAG_GetDuration(COREDIAG_API_PARAM param, XPROGHANDLE pProgHandle, XUSHORT listIndex,XBOOL isIPAsset,COREDIAG_API_ABSTRACT_DATA_STORAGE * pValue);
PRVFUNC XSTATUS XDIAG_GetStartTime(COREDIAG_API_PARAM param, XPROGHANDLE pProgHandle, XUSHORT listIndex,XBOOL isIPAsset,COREDIAG_API_ABSTRACT_DATA_STORAGE * pValue);
PRVFUNC XSTATUS XDIAG_GetReason(COREDIAG_API_PARAM param, XPROGHANDLE pProgHandle, XUSHORT listIndex,XBOOL isIPAsset,COREDIAG_API_ABSTRACT_DATA_STORAGE * pValue);
PRVFUNC XSTATUS XDIAG_GetQuota(COREDIAG_API_PARAM param, XPROGHANDLE pProgHandle, XUSHORT listIndex, XBOOL isIPAsset, COREDIAG_API_ABSTRACT_DATA_STORAGE* pValue);

PRVFUNC XSTATUS XDIAG_GetQuotaSize(COREDIAG_API_PARAM param, XUSHORT listIndex, COREDIAG_API_ABSTRACT_DATA_STORAGE* pValue);
PRVFUNC XSTATUS XDIAG_GetPartitionSize(COREDIAG_API_PARAM param, XUSHORT listIndex, COREDIAG_API_ABSTRACT_DATA_STORAGE* pValue);
PRVFUNC XSTATUS XDIAG_GetGuardTime(COREDIAG_API_PARAM param, COREDIAG_API_ABSTRACT_DATA_STORAGE* pValue);

#ifdef XDIAG_EARLY_INIT
PRVFUNC COREDIAG_API_STATUS XDIAG_Early_INTL_GetParameter(COREDIAG_API_REQ_H reqH,
                                                            COREDIAG_API_PARAM param,
                                                            const COREDIAG_PARAM_IVECTOR_t iVec,
                                                            COREDIAG_API_ABSTRACT_DATA_STORAGE *pValue);
PRVFUNC COREDIAG_API_STATUS  XDIAG_Early_INTL_GetInstanceRangeCB(COREDIAG_API_PARAM param, int32_t dimension, uint32_t *pFirstIndex, uint32_t *pNumInstances);

PRVFUNC COREDIAG_API_STATUS XDIAG_Early_INTL_GetNumberofInstancesCB(COREDIAG_API_PARAM param, int32_t dimension, int32_t *numOfInst);
PRVFUNC COREDIAG_API_STATUS XDIAG_Early_INTL_GetNumberofReadParameters(int32_t* num_of_items);

#endif

#endif /*__XDIAG_PRV_H__*/
