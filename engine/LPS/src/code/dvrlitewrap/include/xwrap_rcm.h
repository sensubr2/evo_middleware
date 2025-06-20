/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 *******************************************************************************/

/*! \file xwrap_rcm.h
 *  \brief XWRAP recource conflict module.
 *
 *  Wrapper Interfaces to XTV resource conflict module
 *
 *  $$Author: pranayj $
 *  $Revision:   1.0  $$Date:   Aug 13 2009 16:01:58  $
 *
 */

#ifndef _XWRAP_RCM_H_
#define _XWRAP_RCM_H_

/*******************************************************************************
 *                               Includes                                       *
 *******************************************************************************/

/*******************************************************************************
 *                               Defines                                       *
 *******************************************************************************/
#if ((defined FEATURE_USB_XTVLITE) && (defined FEATURE_BOOKED_PROGRAMS_IN_NVRAM))
#define XWRAP_RCM_RegisterResolver DVR_RCM_RegisterResolver
#define XWRAP_RCM_DeRegisterResolver DVR_RCM_DeRegisterResolver
#define XWRAP_RCM_GetTuneOptions DVR_RCM_GetTuneOptions
#define XWRAP_RCM_GetCatalogItemProgId DVR_RCM_GetCatalogItemProgId
#define XWRAP_RCM_GetRecordJobByProgId DVR_RCM_GetRecordJobByProgId
#define XWRAP_RCM_CreateConflictParams DVR_RCM_CreateConflictParams
#define XWRAP_RCM_ReleaseConflictParams DVR_RCM_ReleaseConflictParams
#define XWRAP_RCM_SetConflictType DVR_RCM_SetConflictType
#define XWRAP_RCM_SetConflictStrategy DVR_RCM_SetConflictStrategy
#define XWRAP_RCM_SetProgramId DVR_RCM_SetProgramId
#define XWRAP_RCM_SetLiveSource DVR_RCM_SetLiveSource
#define XWRAP_RCM_SetLiveDestination DVR_RCM_SetLiveDestination
#define XWRAP_RCM_SetLiveStrategy DVR_RCM_SetLiveStrategy
#define XWRAP_RCM_SetLivePriority DVR_RCM_SetLivePriority
#define XWRAP_RCM_SetSpecificTuner DVR_RCM_SetSpecificTuner
#define XWRAP_RCM_SetTargetQuota DVR_RCM_SetTargetQuota
#define XWRAP_RCM_GetConflictHandle DVR_RCM_GetConflictHandle
#define XWRAP_RCM_GetConflictType DVR_RCM_GetConflictType
#define XWRAP_RCM_GetDiskConflictMode DVR_RCM_GetDiskConflictMode
#define XWRAP_RCM_ReleaseConflictHandle DVR_RCM_ReleaseConflictHandle
#define XWRAP_RCM_IsResolved DVR_RCM_IsResolved
#define XWRAP_RCM_BeginConflictSession DVR_RCM_BeginConflictSession
#define XWRAP_RCM_EndConflictSession DVR_RCM_EndConflictSession
#define XWRAP_RCM_OpenQuery DVR_RCM_OpenQuery
#define XWRAP_RCM_OpenQueryWithParams DVR_RCM_OpenQueryWithParams
#define XWRAP_RCM_CloseQuery DVR_RCM_CloseQuery
#define XWRAP_RCM_QueryGetNextJobs DVR_RCM_QueryGetNextJobs
#define XWRAP_RCM_QueryGetNextSets DVR_RCM_QueryGetNextSets
#define XWRAP_RCM_QueryGetPrevJobs DVR_RCM_QueryGetPrevJobs
#define XWRAP_RCM_QueryGetPrevSets DVR_RCM_QueryGetPrevSets
#define XWRAP_RCM_QueryGetNumSets DVR_RCM_QueryGetNumSets
#define XWRAP_RCM_QueryGetNumJobs DVR_RCM_QueryGetNumJobs
#define XWRAP_RCM_AddJobToResolution DVR_RCM_AddJobToResolution
#define XWRAP_RCM_RemoveJobFromResolution DVR_RCM_RemoveJobFromResolution
#define XWRAP_RCM_ResetResolution DVR_RCM_ResetResolution
#define XWRAP_RCM_CommitResolution DVR_RCM_CommitResolution
#define XWRAP_RCM_TestResolution DVR_RCM_TestResolution
#define XWRAP_RCM_ResolutionIsJobCancelled DVR_RCM_ResolutionIsJobCancelled
#define XWRAP_RCM_GetJobPropValue DVR_RCM_GetJobPropValue

#else

#define XWRAP_RCM_RegisterResolver XRCM_RegisterResolver
#define XWRAP_RCM_DeRegisterResolver XRCM_DeRegisterResolver
#define XWRAP_RCM_GetTuneOptions XRCM_GetTuneOptions
#define XWRAP_RCM_GetCatalogItemProgId XRCM_GetCatalogItemProgId
#define XWRAP_RCM_GetRecordJobByProgId XRCM_GetRecordJobByProgId
#define XWRAP_RCM_CreateConflictParams XRCM_CreateConflictParams
#define XWRAP_RCM_ReleaseConflictParams XRCM_ReleaseConflictParams
#define XWRAP_RCM_SetConflictType XRCM_SetConflictType
#define XWRAP_RCM_SetConflictStrategy XRCM_SetConflictStrategy
#define XWRAP_RCM_SetProgramId XRCM_SetProgramId
#define XWRAP_RCM_SetLiveSource XRCM_SetLiveSource
#define XWRAP_RCM_SetLiveDestination XRCM_SetLiveDestination
#define XWRAP_RCM_SetLiveStrategy XRCM_SetLiveStrategy
#define XWRAP_RCM_SetLivePriority XRCM_SetLivePriority
#define XWRAP_RCM_SetSpecificTuner XRCM_SetSpecificTuner
#define XWRAP_RCM_SetTargetQuota XRCM_SetTargetQuota
#define XWRAP_RCM_GetConflictHandle XRCM_GetConflictHandle
#define XWRAP_RCM_GetConflictType XRCM_GetConflictType
#define XWRAP_RCM_GetDiskConflictMode XRCM_GetDiskConflictMode
#define XWRAP_RCM_ReleaseConflictHandle XRCM_ReleaseConflictHandle
#define XWRAP_RCM_IsResolved XRCM_IsResolved
#define XWRAP_RCM_BeginConflictSession XRCM_BeginConflictSession
#define XWRAP_RCM_EndConflictSession XRCM_EndConflictSession
#define XWRAP_RCM_OpenQuery XRCM_OpenQuery
#define XWRAP_RCM_OpenQueryWithParams XRCM_OpenQueryWithParams
#define XWRAP_RCM_CloseQuery XRCM_CloseQuery
#define XWRAP_RCM_QueryGetNextJobs XRCM_QueryGetNextJobs
#define XWRAP_RCM_QueryGetNextSets XRCM_QueryGetNextSets
#define XWRAP_RCM_QueryGetPrevJobs XRCM_QueryGetPrevJobs
#define XWRAP_RCM_QueryGetPrevSets XRCM_QueryGetPrevSets
#define XWRAP_RCM_QueryGetNumSets XRCM_QueryGetNumSets
#define XWRAP_RCM_QueryGetNumJobs XRCM_QueryGetNumJobs
#define XWRAP_RCM_AddJobToResolution XRCM_AddJobToResolution
#define XWRAP_RCM_RemoveJobFromResolution XRCM_RemoveJobFromResolution
#define XWRAP_RCM_ResetResolution XRCM_ResetResolution
#define XWRAP_RCM_CommitResolution XRCM_CommitResolution
#define XWRAP_RCM_TestResolution XRCM_TestResolution
#define XWRAP_RCM_ResolutionIsJobCancelled XRCM_ResolutionIsJobCancelled
#define XWRAP_RCM_GetJobPropValue XRCM_GetJobPropValue


#endif

/*******************************************************************************
 *                            Typedefs                                         *
 ***************************************************************************** */

/*******************************************************************************
 *                            Typedef enumerations                             *
 ***************************************************************************** */

 /*******************************************************************************
 *                            Typedef Structures                               *
 ***************************************************************************** */

/*******************************************************************************
 *                          Public Function Prototypes                         *
 ***************************************************************************** */



#endif /* _XWRAP_RCM_H_ */

