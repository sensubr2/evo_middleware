/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 *******************************************************************************/

/*! \file xwrap_ctlg.h
 *  \brief XWRAP catalog.
 *
 *  Wrapper Interfaces to XTV catalog
 *
 *  $$Author: pranayj $
 *  $Revision:   1.0  $$Date:   Aug 13 2009 16:01:58  $
 *
 */

#ifndef _XWRAP_CTLG_H_
#define _XWRAP_CTLG_H_

/*******************************************************************************
 *                               Includes                                       *
 *******************************************************************************/

/*******************************************************************************
 *                               Defines                                       *
 *******************************************************************************/
#if ((defined FEATURE_USB_XTVLITE) && (defined FEATURE_BOOKED_PROGRAMS_IN_NVRAM)) || (defined FEATURE_DAI_ZAPPER)
#define XWRAP_CATALOG_Open DVR_CATALOG_Open
#define XWRAP_CATALOG_Close DVR_CATALOG_Close
#define XWRAP_CATALOG_SetClient DVR_CATALOG_SetClient
#define XWRAP_CATALOG_GetClient DVR_CATALOG_GetClient
#define XWRAP_CATALOG_Lock DVR_CATALOG_Lock
#define XWRAP_CATALOG_Unlock DVR_CATALOG_Unlock
#define XWRAP_CATALOG_GetNumItems DVR_CATALOG_GetNumItems
#define XWRAP_CATALOG_GetItem DVR_CATALOG_GetItem
#define XWRAP_CATALOG_GetIndex DVR_CATALOG_GetIndex
#define XWRAP_CATALOG_AddItem DVR_CATALOG_AddItem
#define XWRAP_CATALOG_AddTranscodeItem DVR_CATALOG_AddTranscodeItem
#define XWRAP_CATALOG_AddManualItem DVR_CATALOG_AddManualItem
#define XWRAP_CATALOG_AddItemFromRB DVR_CATALOG_AddItemFromRB
#define XWRAP_CATALOG_AddIpProgramItem DVR_CATALOG_AddIpProgramItem
#define XWRAP_CATALOG_StartProcess DVR_CATALOG_StartProcess
#define XWRAP_CATALOG_FinishProcess DVR_CATALOG_FinishProcess
#define XWRAP_CATALOG_FinishProcessAll DVR_CATALOG_FinishProcessAll
#define XWRAP_CATALOG_FreeProgramHandle DVR_CATALOG_FreeProgramHandle
#define XWRAP_CATALOG_FilterSortType DVR_CATALOG_FilterSortType
#define XWRAP_CATALOG_FindFirstType DVR_CATALOG_FindFirstType
#define XWRAP_CATALOG_FindNextType DVR_CATALOG_FindNextType
#define XWRAP_CATALOG_FindPrevType DVR_CATALOG_FindPrevType
#define XWRAP_CATALOG_SetFilterData DVR_CATALOG_SetFilterData
#define XWRAP_CATALOG_GetFilterData DVR_CATALOG_GetFilterData
#define XWRAP_CATALOG_VIEW_AddFilterParamString DVR_CATALOG_VIEW_AddFilterParamString
#define XWRAP_CATALOG_VIEW_AddFilterParamUlong DVR_CATALOG_VIEW_AddFilterParamUlong
#define XWRAP_CATALOG_VIEW_AddFilterParamBool DVR_CATALOG_VIEW_AddFilterParamBool
#define XWRAP_CATALOG_VIEW_RemoveFilterParam DVR_CATALOG_VIEW_RemoveFilterParam
#define XWRAP_CATALOG_FindById DVR_CATALOG_FindById
#define XWRAP_CATALOG_FindByRef DVR_CATALOG_FindByRef
#define XWRAP_CATALOG_FindByRefAll DVR_CATALOG_FindByRefAll
#define XWRAP_CATALOG_FindByIpProgramLoc DVR_CATALOG_FindByIpProgramLoc
#define XWRAP_CATALOG_FindByPropSubstring DVR_CATALOG_FindByPropSubstring
#define XWRAP_CATALOG_FindByPropMatchString DVR_CATALOG_FindByPropMatchString
#define XWRAP_CATALOG_FindRecordingByDest DVR_CATALOG_FindRecordingByDest
#define XWRAP_CATALOG_FindByFileNameAll DVR_CATALOG_FindByFileNameAll
#define XWRAP_CATALOG_GetPropertyInfo DVR_CATALOG_GetPropertyInfo
#define XWRAP_CATALOG_SetPropData DVR_CATALOG_SetPropData
#define XWRAP_CATALOG_SetPropString DVR_CATALOG_SetPropString
#define XWRAP_CATALOG_SetPropNumber DVR_CATALOG_SetPropNumber
#define XWRAP_CATALOG_SetPropBool DVR_CATALOG_SetPropBool
#define XWRAP_CATALOG_SetPropChar DVR_CATALOG_SetPropChar
#define XWRAP_CATALOG_SetPropShort DVR_CATALOG_SetPropShort
#define XWRAP_CATALOG_SetPropLong DVR_CATALOG_SetPropLong
#define XWRAP_CATALOG_SetPropXI64 DVR_CATALOG_SetPropXI64
#define XWRAP_CATALOG_GetPropData DVR_CATALOG_GetPropData
#define XWRAP_CATALOG_GetPropString DVR_CATALOG_GetPropString
#define XWRAP_CATALOG_GetPropNumber DVR_CATALOG_GetPropNumber
#define XWRAP_CATALOG_GetPropBool DVR_CATALOG_GetPropBool
#define XWRAP_CATALOG_GetPropChar DVR_CATALOG_GetPropChar
#define XWRAP_CATALOG_GetPropShort DVR_CATALOG_GetPropShort
#define XWRAP_CATALOG_GetPropLong DVR_CATALOG_GetPropLong
#define XWRAP_CATALOG_GetPropXI64 DVR_CATALOG_GetPropXI64
#define XWRAP_CATALOG_IsPropInitialized DVR_CATALOG_IsPropInitialized
#define XWRAP_CATALOG_CopyProperties DVR_CATALOG_CopyProperties
#define XWRAP_CATALOG_CommitDeleteItem DVR_CATALOG_CommitDeleteItem
#define XWRAP_CATALOG_DeleteAll DVR_CATALOG_DeleteAll
#define XWRAP_CATALOG_RegisterConfirmDeletion DVR_CATALOG_RegisterConfirmDeletion
#define XWRAP_CATALOG_UnregisterConfirmDeletion DVR_CATALOG_UnregisterConfirmDeletion
#define XWRAP_CATALOG_ContinueDeletion DVR_CATALOG_ContinueDeletion
#define XWRAP_CATALOG_GetProgramSizeInPercentage DVR_CATALOG_GetProgramSizeInPercentage
#define XWRAP_CATALOG_GetProgramSize DVR_CATALOG_GetProgramSize
#define XWRAP_CATALOG_GetRealDuration DVR_CATALOG_GetRealDuration
#define XWRAP_CATALOG_GetNumSamePPVItems DVR_CATALOG_GetNumSamePPVItems
#define XWRAP_CATALOG_SetMultiEventPPV DVR_CATALOG_SetMultiEventPPV
#define XWRAP_CATALOG_GetGuardTimeState DVR_CATALOG_GetGuardTimeState
#define XWRAP_CATALOG_GetSubtotalSizeinKB DVR_CATALOG_GetSubtotalSizeinKB
#define XWRAP_CATALOG_ApproxedFreeDisk DVR_CATALOG_ApproxedFreeDisk
#define XWRAP_CATALOG_GetLastCopyIndex DVR_CATALOG_GetLastCopyIndex
#define XWRAP_CATALOG_CreateTestRecordings DVR_CATALOG_CreateTestRecordings
#define XWRAP_CATALOG_SkipPointGetNum DVR_CATALOG_SkipPointGetNum
#define XWRAP_CATALOG_SkipPointGet DVR_CATALOG_SkipPointGet
#define XWRAP_CATALOG_SkipPointRemove DVR_CATALOG_SkipPointRemove
#define XWRAP_CATALOG_SkipPointAdd DVR_CATALOG_SkipPointAdd
#define XWRAP_CATALOG_SkipPointGetNext DVR_CATALOG_SkipPointGetNext
#define XWRAP_CATALOG_SkipPointGetPrevious DVR_CATALOG_SkipPointGetPrevious
#define XWRAP_CATALOG_IsCACompatible DVR_CATALOG_IsCACompatible
#define XWRAP_CATALOG_FindAllTranscodeBookings DVR_CATALOG_FindAllTranscodeBookings

#else

#define XWRAP_CATALOG_Open XCATALOG_Open
#define XWRAP_CATALOG_Close XCATALOG_Close
#define XWRAP_CATALOG_SetClient XCATALOG_SetClient
#define XWRAP_CATALOG_GetClient XCATALOG_GetClient
#define XWRAP_CATALOG_Lock XCATALOG_Lock
#define XWRAP_CATALOG_Unlock XCATALOG_Unlock
#define XWRAP_CATALOG_GetNumItems XCATALOG_GetNumItems
#define XWRAP_CATALOG_GetItem XCATALOG_GetItem
#define XWRAP_CATALOG_GetIndex XCATALOG_GetIndex
#define XWRAP_CATALOG_AddItem XCATALOG_AddItem
#define XWRAP_CATALOG_AddTranscodeItem XCATALOG_AddTranscodeItem
#define XWRAP_CATALOG_AddManualItem XCATALOG_AddManualItem
#define XWRAP_CATALOG_AddItemFromRB XCATALOG_AddItemFromRB
#define XWRAP_CATALOG_AddIpProgramItem XCATALOG_AddIpProgramItem
#define XWRAP_CATALOG_StartProcess XCATALOG_StartProcess
#define XWRAP_CATALOG_FinishProcess XCATALOG_FinishProcess
#define XWRAP_CATALOG_FinishProcessAll XCATALOG_FinishProcessAll
#define XWRAP_CATALOG_FreeProgramHandle XCATALOG_FreeProgramHandle
#define XWRAP_CATALOG_FilterSortType XCATALOG_FilterSortType
#define XWRAP_CATALOG_FindFirstType XCATALOG_FindFirstType
#define XWRAP_CATALOG_FindNextType XCATALOG_FindNextType
#define XWRAP_CATALOG_FindPrevType XCATALOG_FindPrevType
#define XWRAP_CATALOG_SetFilterData XCATALOG_SetFilterData
#define XWRAP_CATALOG_GetFilterData XCATALOG_GetFilterData
#define XWRAP_CATALOG_VIEW_AddFilterParamString XCATALOG_VIEW_AddFilterParamString
#define XWRAP_CATALOG_VIEW_AddFilterParamUlong XCATALOG_VIEW_AddFilterParamUlong
#define XWRAP_CATALOG_VIEW_AddFilterParamBool XCATALOG_VIEW_AddFilterParamBool
#define XWRAP_CATALOG_VIEW_RemoveFilterParam XCATALOG_VIEW_RemoveFilterParam
#define XWRAP_CATALOG_FindById XCATALOG_FindById
#define XWRAP_CATALOG_FindByRef XCATALOG_FindByRef
#define XWRAP_CATALOG_FindByRefAll XCATALOG_FindByRefAll
#define XWRAP_CATALOG_FindByIpProgramLoc XCATALOG_FindByIpProgramLoc
#define XWRAP_CATALOG_FindByPropSubstring XCATALOG_FindByPropSubstring
#define XWRAP_CATALOG_FindByPropMatchString XCATALOG_FindByPropMatchString
#define XWRAP_CATALOG_FindRecordingByDest XCATALOG_FindRecordingByDest
#define XWRAP_CATALOG_FindByFileNameAll XCATALOG_FindByFileNameAll
#define XWRAP_CATALOG_GetPropertyInfo XCATALOG_GetPropertyInfo
#define XWRAP_CATALOG_SetPropData XCATALOG_SetPropData
#define XWRAP_CATALOG_SetPropString XCATALOG_SetPropString
#define XWRAP_CATALOG_SetPropNumber XCATALOG_SetPropNumber
#define XWRAP_CATALOG_SetPropBool XCATALOG_SetPropBool
#define XWRAP_CATALOG_SetPropChar XCATALOG_SetPropChar
#define XWRAP_CATALOG_SetPropShort XCATALOG_SetPropShort
#define XWRAP_CATALOG_SetPropLong XCATALOG_SetPropLong
#define XWRAP_CATALOG_SetPropXI64 XCATALOG_SetPropXI64
#define XWRAP_CATALOG_GetPropData XCATALOG_GetPropData
#define XWRAP_CATALOG_GetPropString XCATALOG_GetPropString
#define XWRAP_CATALOG_GetPropNumber XCATALOG_GetPropNumber
#define XWRAP_CATALOG_GetPropBool XCATALOG_GetPropBool
#define XWRAP_CATALOG_GetPropChar XCATALOG_GetPropChar
#define XWRAP_CATALOG_GetPropShort XCATALOG_GetPropShort
#define XWRAP_CATALOG_GetPropLong XCATALOG_GetPropLong
#define XWRAP_CATALOG_GetPropXI64 XCATALOG_GetPropXI64
#define XWRAP_CATALOG_IsPropInitialized XCATALOG_IsPropInitialized
#define XWRAP_CATALOG_CopyProperties XCATALOG_CopyProperties
#define XWRAP_CATALOG_CommitDeleteItem XCATALOG_CommitDeleteItem
#define XWRAP_CATALOG_DeleteAll XCATALOG_DeleteAll
#define XWRAP_CATALOG_RegisterConfirmDeletion XCATALOG_RegisterConfirmDeletion
#define XWRAP_CATALOG_UnregisterConfirmDeletion XCATALOG_UnregisterConfirmDeletion
#define XWRAP_CATALOG_ContinueDeletion XCATALOG_ContinueDeletion
#define XWRAP_CATALOG_GetProgramSizeInPercentage XCATALOG_GetProgramSizeInPercentage
#define XWRAP_CATALOG_GetProgramSize XCATALOG_GetProgramSize
#define XWRAP_CATALOG_GetRealDuration XCATALOG_GetRealDuration
#define XWRAP_CATALOG_GetNumSamePPVItems XCATALOG_GetNumSamePPVItems
#define XWRAP_CATALOG_SetMultiEventPPV XCATALOG_SetMultiEventPPV
#define XWRAP_CATALOG_GetGuardTimeState XCATALOG_GetGuardTimeState
#define XWRAP_CATALOG_GetSubtotalSizeinKB XCATALOG_GetSubtotalSizeinKB
#define XWRAP_CATALOG_ApproxedFreeDisk XCATALOG_ApproxedFreeDisk
#define XWRAP_CATALOG_GetLastCopyIndex XCATALOG_GetLastCopyIndex
#define XWRAP_CATALOG_CreateTestRecordings XCATALOG_CreateTestRecordings
#define XWRAP_CATALOG_SkipPointGetNum XCATALOG_SkipPointGetNum
#define XWRAP_CATALOG_SkipPointGet XCATALOG_SkipPointGet
#define XWRAP_CATALOG_SkipPointRemove XCATALOG_SkipPointRemove
#define XWRAP_CATALOG_SkipPointAdd XCATALOG_SkipPointAdd
#define XWRAP_CATALOG_SkipPointGetNext XCATALOG_SkipPointGetNext
#define XWRAP_CATALOG_SkipPointGetPrevious XCATALOG_SkipPointGetPrevious
#define XWRAP_CATALOG_IsCACompatible XCATALOG_IsCACompatible
#define XWRAP_CATALOG_FindAllTranscodeBookings XCATALOG_FindAllTranscodeBookings
#define XWRAP_CATALOG_GetEventRef  XCATALOG_GetEventLoc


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



#endif /* _XWRAP_CTLG_H_ */

