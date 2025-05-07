/****************************************************************************
*           Copyright (c) 2009       : NDS - News Digital Systems             					*
*                                                                             								*
*            P R O P R I E T A R Y       C O N F I D E N T I A L              						*
*****************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       				*
* without whose prior written permission its contents must not be published,  				*
* adapted or reproduced in any form or disclosed or issued to any third party.			*
*****************************************************************************
*                                                                             								*
*  Project Name        :  PCDB                                           						*
*  Task/Module Name    :  							                        				*
*  File Name           :  pwrap_ctlg.h                                            						*
*  Author              :  Sahana Vadwa                                       							*
*  Originated          :                                                      								*
*                                                                             								*
*  Description         :  								                  					*
*                      :                                                      								*
****************************************************************************/

#ifndef _PWRAP_CTLG_H_
#define _PWRAP_CTLG_H_

#include "xtvtypes.h"

/* XTV Catalog name's */
#define XTV_SIM_CATALOG_GENERAL             "GENERAL"
#define XTV_SIM_CATALOG_FILTER              "FILTER"
#define XTV_SIM_CATALOG_REVIEW_BUFFER       "REVIEW BUFFER"
#define XTV_SIM_CATALOG_BOOKED_PROGRAMS		"BOOKED PROGRAMS"
#define XTV_SIM_CATALOG_HIDDEN				"HIDDEN"
#define XTV_SIM_CATALOG_RECORDED			"RECORDED"
#define PCDB_NV_NUM_ALLOWED_BOOKINGS        10
#define INVALID_NVRAM_SLOT_NUMBER        (0xFF)  /* slot not in use*/


#define INVALID_PROGRAM_ID 0xFFFFFFFF

void PCDB_InitXCatalogModule(void);

extern XSTATUS (*PCDB_WRAP_CATALOG_Lock) ( _in_ XCATHANDLE cat_handle);
extern XSTATUS (*PCDB_WRAP_CATALOG_GetNumItems)( _in_  XCATHANDLE cat_handle,_out_ XULONG     *p_num_entries );
extern XSTATUS (*PCDB_WRAP_CATALOG_FindFirstType) (_in_  XCATHANDLE       cat_handle,_in_  XSORT_FUNC_TYPE sort_type,_out_ XPROGHANDLE   *p_prog_handle );
extern XSTATUS (*PCDB_WRAP_CATALOG_FindNextType) (_in_  XCATHANDLE cat_handle,_in_  XSORT_FUNC_TYPE sort_type,_in_  XPROGHANDLE   prog_old,_out_ XPROGHANDLE   *pProg_new);
extern XSTATUS (*PCDB_WRAP_CATALOG_FindPrevType) (XCATHANDLE cat_handle,XSORT_FUNC_TYPE sort_type,XPROGHANDLE prog_old,XPROGHANDLE *pProg_new /* \XRPC OUT */ );
extern XSTATUS (*PCDB_WRAP_CATALOG_FindById) ( _in_  XCATHANDLE     cat_handle,_out_ XPROGHANDLE *p_prog_handle,_in_  XPROGRAM_ID    id);
extern XSTATUS (*PCDB_WRAP_CATALOG_FindByRef) (_in_  XCATHANDLE cat_handle,_out_ XPROGHANDLE *p_prog_handle,_in_  XLOCATOR_EVENT *x_event_ref,_in_  XTIME *pTime);
extern XSTATUS (*PCDB_WRAP_CATALOG_FindByRefAll)(_in_  XCATHANDLE cat_handle,_in_  XLOCATOR_EVENT *x_event_ref,_in_  XTIME *pTime,_out_ int *pNum_items_found,_out_ XPROGHANDLE *p_prog_handle);
extern XSTATUS (*PCDB_WRAP_CATALOG_GetItem)( _in_  XCATHANDLE cat_handle,_out_ XPROGHANDLE *p_prog_handle, _in_  XULONG item_index);
extern XSTATUS (*PCDB_WRAP_CATALOG_GetIndex)( _in_  XCATHANDLE cat_handle,_in_  XPROGHANDLE prog_handle,_out_ XULONG *pIndex);
extern XSTATUS (*PCDB_WRAP_CATALOG_GetPropData)(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _in_  XCATALOG_PROP prop_num,
            _in_out_ XDATA          *pData);

extern XSTATUS (*PCDB_WRAP_CATALOG_GetPropString)(
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle,
            _in_ XCATALOG_PROP prop_num,
            _out_ XUCHAR         *str  );
			
extern XSTATUS (*PCDB_WRAP_CATALOG_GetPropNumber)(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _in_  XCATALOG_PROP prop_num,
            _out_ XULONG         *pVal);
			
extern XSTATUS (*PCDB_WRAP_CATALOG_GetPropBool) (
		_in_  XCATHANDLE     cat_handle,
		_in_  XPROGHANDLE prog_handle,
		_in_  XCATALOG_PROP prop_num,
		_out_ XBOOL          *pVal);
		
extern XSTATUS (*PCDB_WRAP_CATALOG_Unlock)(_in_ XCATHANDLE cat_handle);
extern XSTATUS (*PCDB_WRAP_CATALOG_SetClient)(_in_ XCATHANDLE catHandle, _in_ XCLIENT_ID clientId);
extern XSTATUS (*PCDB_WRAP_CATALOG_GetClient)(_in_ XCATHANDLE catHandle ,_out_ XCLIENT_ID *pClientId);
extern XSTATUS (*PCDB_WRAP_CATALOG_AddManualItem) (_in_  XCATHANDLE        cat_handle,
                _out_ XPROGHANDLE    *p_prog_handle ,
                _in_  XLOCATOR_EVENT    *x_event_ref ,
                _in_  XTIME *pTime ,
                _in_  XDURATION duration,
                _in_  XBOOKING_STRATEGY strategy,
                _in_  XRECORD_MAN_FREQUENCY Frequency);

extern XSTATUS (*PCDB_WRAP_CATALOG_AddItemFromRB) (_in_ XCATHANDLE cat_handle,
                _in_ XPROGHANDLE prog_handle,  
                _out_ XPROGHANDLE *pNew_prog_handle);

extern XSTATUS (*PCDB_WRAP_CATALOG_AddIpProgramItem) (_in_  XCATHANDLE	cat_handle
                ,_out_ XPROGHANDLE      *p_prog_handle,
                _in_  XLOCATOR_IP_PROGRAM    *pIp_program,
                _in_  XIP_PROGRAM_BOOKING_PARAMS *pBooking_params );

extern XSTATUS (*PCDB_WRAP_CATALOG_StartProcess) ( _in_ XCATHANDLE     cat_handle,_in_ XPROGHANDLE prog_handle);
extern XSTATUS (*PCDB_WRAP_CATALOG_FinishProcessAll) (_in_ XCATHANDLE cat_handle, _in_ XBOOL do_commit);
extern XSTATUS (*PCDB_WRAP_CATALOG_FreeProgramHandle) (_in_ XCATHANDLE     cat_handle,_in_ XPROGHANDLE prog_handle );
extern XSTATUS (*PCDB_WRAP_CATALOG_SetFilterData) ( _in_ XCATHANDLE cat_handle,_in_ XULONG data);
extern XSTATUS (*PCDB_WRAP_CATALOG_GetFilterData) ( _in_  XCATHANDLE  cat_handle,_out_ XULONG *pData);
extern XSTATUS (*PCDB_WRAP_CATALOG_VIEW_AddFilterParamString)( _in_ XCATHANDLE cat_handle,
		_in_ XCATALOG_FILTER_PARAM filter_param,
		_in_ const XUCHAR*  filter_param_str ,
		_in_ XBOOL is_last);

extern XSTATUS (*PCDB_WRAP_CATALOG_VIEW_AddFilterParamUlong)(	_in_ XCATHANDLE cat_handle,
		_in_ XCATALOG_FILTER_PARAM filter_param,
		_in_ XULONG  filter_param_ulong,
		_in_ XBOOL is_last);
		
extern XSTATUS (*PCDB_WRAP_CATALOG_VIEW_AddFilterParamBool)(	_in_ XCATHANDLE cat_handle,
		_in_ XCATALOG_FILTER_PARAM filter_param,
		_in_ XBOOL filter_param_bool,
		_in_ XBOOL is_last);
		
extern XSTATUS (*PCDB_WRAP_CATALOG_VIEW_RemoveFilterParam)(_in_ XCATHANDLE cat_handle,
		_in_ XCATALOG_FILTER_PARAM filter_param,
		_in_ XBOOL is_last);
		
extern XSTATUS (*PCDB_WRAP_CATALOG_FindByIpProgramLoc)(_in_  XCATHANDLE cat_handle,
		_in_  XLOCATOR_IP_PROGRAM	*pIp_program,
		_out_ int *pNum_items_found,
		_out_ XPROGHANDLE *p_prog_handle);
		
extern XSTATUS (*PCDB_WRAP_CATALOG_FindByPropSubstring)(_in_ XCATHANDLE		cat_handle,
		_out_ XPROGHANDLE	*p_prog_handle,
		_in_ XCATALOG_PROP	prop_num,
		_in_ XUCHAR			*pSub_string,
		_in_ XPROGHANDLE	prev_prog_handle,
		_in_ XCATALOG_SUBSTRING_SEARCH_FLAGS	flags);
		
extern XSTATUS (*PCDB_WRAP_CATALOG_FindByPropMatchString)(_in_ XCATHANDLE		cat_handle,
		_out_ XPROGHANDLE	*p_prog_handle,
		_out_ XCATALOG_STRING_SEARCH_RESULT *match ,
		_in_ XCATALOG_PROP	prop_num,
		_in_ XUCHAR			*pMatch_string,
		_in_ XPROGHANDLE	prev_prog_handle,
		_in_ XCATALOG_SUBSTRING_SEARCH_FLAGS	flags);
		
extern XSTATUS (*PCDB_WRAP_CATALOG_FindRecordingByDest)(
        _in_  XCATHANDLE     cat_handle,
        _in_  XLOCATOR 		 *pDest,
        _out_ int            *pNum_items_found,
        _out_ XPROGHANDLE    *p_prog_handle);
		
extern XSTATUS (*PCDB_WRAP_CATALOG_FindByFileNameAll)(
        _in_  XCATHANDLE     cat_handle,
        _in_  XUCHAR*        pFileName,
        _out_ XULONG         *pNum_items_found,
        _out_ XPROGHANDLE    *pProg_handle);
			
extern XSTATUS (*PCDB_WRAP_CATALOG_GetPropertyInfo) (
		_in_  XCATHANDLE             cat_handle,
		_in_ XCATALOG_PROP prop_num,
		_out_ XUSHORT *pNum_items,
		_out_ XPROP_TYPE *pProp_type);
		
extern XSTATUS (*PCDB_WRAP_CATALOG_SetPropChar)(_in_ XCATHANDLE     cat_handle,
		_in_ XPROGHANDLE prog_handle,
		_in_ XCATALOG_PROP prop_num,
		_in_ XUCHAR         val);
		
extern XSTATUS (*PCDB_WRAP_CATALOG_SetPropShort)(_in_ XCATHANDLE     cat_handle,
		_in_ XPROGHANDLE prog_handle,
		_in_ XCATALOG_PROP prop_num,
		_in_ XUSHORT         val);

extern XSTATUS (*PCDB_WRAP_CATALOG_SetPropLong)(_in_ XCATHANDLE     cat_handle,
		_in_ XPROGHANDLE prog_handle,
		_in_ XCATALOG_PROP prop_num,
		_in_ XULONG         val);
		
extern XSTATUS (*PCDB_WRAP_CATALOG_SetPropXI64)(_in_ XCATHANDLE     cat_handle,
		_in_ XPROGHANDLE prog_handle,
		_in_ XCATALOG_PROP  prop_num,
		_in_ XI64* pVal);
		
extern XSTATUS (*PCDB_WRAP_CATALOG_GetPropChar)(_in_  XCATHANDLE     cat_handle,
		_in_  XPROGHANDLE prog_handle,
		_in_  XCATALOG_PROP prop_num,
		_out_ XUCHAR         *pVal);

extern XSTATUS (*PCDB_WRAP_CATALOG_GetPropShort)(_in_  XCATHANDLE     cat_handle,
		_in_  XPROGHANDLE prog_handle,
		_in_  XCATALOG_PROP prop_num,
		_out_ XUSHORT         *pVal);
		
extern XSTATUS (*PCDB_WRAP_CATALOG_GetPropLong)(_in_  XCATHANDLE		cat_handle,
		_in_  XPROGHANDLE		prog_handle,
		_in_  XCATALOG_PROP	prop_num,
		_out_ XULONG			*pVal);
		
extern XSTATUS (*PCDB_WRAP_CATALOG_GetPropXI64)(_in_ XCATHANDLE     cat_handle,
		_in_ XPROGHANDLE prog_handle,
		_in_ XCATALOG_PROP  prop_num,
		_in_ XI64* pVal);		

extern XSTATUS (*PCDB_WRAP_CATALOG_IsPropInitialized)(
		_in_  XCATHANDLE     cat_handle,
		_in_  XPROGHANDLE prog_handle,
		_in_  XCATALOG_PROP prop_num,
		_out_ XBOOL          *pVal);

extern XSTATUS (*PCDB_WRAP_CATALOG_CopyProperties)(XCATHANDLE cat_handle,
		XPROGHANDLE from_prog_handle,
		XPROGHANDLE to_prog_handle,
		XCATALOG_COPY_PROP_OPTIONS options);

extern XSTATUS (*PCDB_WRAP_CATALOG_RegisterConfirmDeletion)(
		_in_ XCATALOG_CONFIRM_DELETION_FUNCTION  callback,
		_in_ const XUCHAR * cb_name  , 
		_out_ DELETE_CONFIRMATION_CB_HANDLE * cb_handle);
		
extern XSTATUS (*PCDB_WRAP_CATALOG_UnregisterConfirmDeletion)(_in_ DELETE_CONFIRMATION_CB_HANDLE cb_handle);
extern XSTATUS (*PCDB_WRAP_CATALOG_ContinueDeletion)(_in_ XCATHANDLE  cat_handle, _in_ XPROGHANDLE prog_handle);
extern XSTATUS (*PCDB_WRAP_CATALOG_GetProgramSizeInPercentage) (
		_in_  XCATHANDLE     cat_handle,
		_in_  XPROGHANDLE prog_handle,
		_out_ XUCHAR         *pSize);
		
extern XSTATUS (*PCDB_WRAP_CATALOG_GetProgramSize) (
		_in_  XCATHANDLE     cat_handle,
		_in_  XPROGHANDLE prog_handle,
		_out_ XULONG         *pSize);
		
extern XSTATUS (*PCDB_WRAP_CATALOG_GetRealDuration)(
		_in_  XCATHANDLE     cat_handle,
		_in_  XPROGHANDLE prog_handle,
		_out_ XDURATION      *pReal_duration);
		
extern XSTATUS (*PCDB_WRAP_CATALOG_GetNumSamePPVItems) (
		_in_ 	XCATHANDLE cat_handle,
		_in_ 	XPROGHANDLE prog_handle,
		_out_ 	XULONG *pNum_items);
					
extern XSTATUS (*PCDB_WRAP_CATALOG_SetMultiEventPPV) (
		XCATHANDLE cat_handle _in_,
		XPROGHANDLE prog_handle _in_,
		XDURATION corrected_grace_period _in_);

extern XSTATUS (*PCDB_WRAP_CATALOG_GetGuardTimeState) (
		_in_ XCATHANDLE cat_handle,
		_in_ XPROGHANDLE prog_handle,
		_out_ XCATALOG_GUARD_TIME *pProgram_guard_time);
		
extern XSTATUS (*PCDB_WRAP_CATALOG_GetSubtotalSizeinKB) (
		_in_ XCATHANDLE     cat_handle,
		_in_ XPROGHANDLE prog_handle,
		_out_ XULONG        *pAggregate_capacity);
		
extern XSTATUS (*PCDB_WRAP_CATALOG_ApproxedFreeDisk) (
		_in_  XCATHANDLE cat_handle,
		_in_  XBOOL      addDeleted,
		_in_  XBOOL      removeBooked,
		_out_ XULONG     *pSize);
		
extern XSTATUS (*PCDB_WRAP_CATALOG_GetLastCopyIndex) (
		_in_  XCATHANDLE cat_handle,
		_out_ XUCHAR     *pLastIndex);
		
extern XSTATUS (*PCDB_WRAP_CATALOG_CreateTestRecordings)(
		XCATHANDLE cat_handle,
		XUCHAR *event_prefix ,
		XUCHAR *file_prefix  ,
		XULONG *num_records  ,
		XULONG *recording_size,
		XULONG quota_type,
		XULONG file_type,
		XEVENT_STATUS event_status);
					
extern XSTATUS (*PCDB_WRAP_CATALOG_SkipPointGetNum)(
		_in_  XCATHANDLE     cat_handle,
		_in_  XPROGHANDLE prog_handle,
		_out_ XULONG         *pNumPoints);
		
extern XSTATUS (*PCDB_WRAP_CATALOG_SkipPointGet)(
		_in_ XCATHANDLE     cat_handle,
		_in_ XPROGHANDLE prog_handle,
		_in_ XULONG         item_index,
		_out_ XDURATION     *pDuration );
		
extern XSTATUS (*PCDB_WRAP_CATALOG_SkipPointRemove)(_in_ XCATHANDLE     cat_handle,
		_in_ XPROGHANDLE prog_handle,
		_in_ XULONG         item_index);
		
extern XSTATUS (*PCDB_WRAP_CATALOG_SkipPointAdd)(
		_in_ XCATHANDLE     cat_handle,
		_in_ XPROGHANDLE prog_handle,
		_in_ XDURATION      current);
		
extern XSTATUS (*PCDB_WRAP_CATALOG_SkipPointGetNext)(
        _in_ XCATHANDLE      cat_handle,
        _in_  XPROGHANDLE prog_handle,
        _in_  XDURATION      current,
        _out_ XDURATION      *pOffset ,
        _out_ XLONG          *pPoint_index );
		
extern XSTATUS (*PCDB_WRAP_CATALOG_SkipPointGetPrevious)(
		_in_  XCATHANDLE     cat_handle,
		_in_  XPROGHANDLE prog_handle,
		_in_  XDURATION      current,
		_out_ XDURATION      *pOffset,
		_out_ XLONG          *pPoint_index);
		
extern XSTATUS (*PCDB_WRAP_CATALOG_IsCACompatible)(
		_in_  XCATHANDLE     cat_handle,
		_in_  XPROGHANDLE prog_handle,
		_out_ XBOOL          *is_compatible );
		
		
#ifdef XTVSER_FEATURE_LIVE_DB_SUPPORT
/****************************************** DVR CATALOG ******************************************/
		
XSTATUS PCDB_WRAP_CATALOG_Open( _in_out_ XCATHANDLE *pCat_handle,_in_ const XUCHAR *cat_name);
XSTATUS PCDB_WRAP_CATALOG_Close ( _in_ XCATHANDLE cat_handle);
XSTATUS PCDB_WRAP_CATALOG_FilterSortType(_in_ XCATHANDLE cat_handle, _in_ XFILTER_FUNC_TYPE filter_type,_in_ XSORT_FUNC_TYPE   sort_type);
XSTATUS PCDB_WRAP_CATALOG_AddItem(_in_ XCATHANDLE cat_handle, 
		_out_ XPROGHANDLE* p_prog_handle, 
		_in_ XLOCATOR_EVENT* x_event_ref, 
		_in_ XTIME* pTime, 
		_in_  XDURATION duration,
		_in_ XBOOKING_STRATEGY strategy,
		_in_ XUCHAR ppv_nvram_slot_num);
		
XSTATUS PCDB_WRAP_CATALOG_FinishProcess (_in_ XCATHANDLE cat_handle,_in_ XPROGHANDLE prog_handle,_in_ XBOOL do_commit);
XSTATUS PCDB_WRAP_CATALOG_CommitDeleteItem(_in_ XCATHANDLE     cat_handle,_in_ XPROGHANDLE prog_handle);
XSTATUS PCDB_WRAP_CATALOG_DeleteAll (_in_ XCATHANDLE cat_handle);
XSTATUS PCDB_WRAP_CATALOG_SetPropData(_in_ XCATHANDLE     cat_handle,
		_in_ XPROGHANDLE prog_handle,
		_in_ XCATALOG_PROP prop_num,
		_in_out_ XCDATA *pData);
		
XSTATUS PCDB_WRAP_CATALOG_SetPropString( _in_ XCATHANDLE cat_handle,
		_in_ XPROGHANDLE prog_handle,
		_in_ XCATALOG_PROP  prop_num,
		_in_ XUCHAR *str);
		
XSTATUS PCDB_WRAP_CATALOG_SetPropNumber( _in_ XCATHANDLE cat_handle,
		_in_ XPROGHANDLE prog_handle,
		_in_ XCATALOG_PROP  prop_num,
		_in_ XULONG val);
		
XSTATUS PCDB_WRAP_CATALOG_SetPropBool( _in_ XCATHANDLE cat_handle,
		_in_ XPROGHANDLE prog_handle,
		_in_ XCATALOG_PROP  prop_num,
		_in_ XBOOL val);

#define PWRAP_CATALOG_Open PCDB_WRAP_CATALOG_Open
#define PWRAP_CATALOG_Close PCDB_WRAP_CATALOG_Close
#define PWRAP_CATALOG_AddItem PCDB_WRAP_CATALOG_AddItem
#define PWRAP_CATALOG_FinishProcess PCDB_WRAP_CATALOG_FinishProcess
#define PWRAP_CATALOG_FilterSortType PCDB_WRAP_CATALOG_FilterSortType
#define PWRAP_CATALOG_SetPropData PCDB_WRAP_CATALOG_SetPropData
#define PWRAP_CATALOG_SetPropString PCDB_WRAP_CATALOG_SetPropString
#define PWRAP_CATALOG_SetPropNumber PCDB_WRAP_CATALOG_SetPropNumber
#define PWRAP_CATALOG_SetPropBool PCDB_WRAP_CATALOG_SetPropBool
#define PWRAP_CATALOG_CommitDeleteItem PCDB_WRAP_CATALOG_CommitDeleteItem
#define PWRAP_CATALOG_DeleteAll PCDB_WRAP_CATALOG_DeleteAll

#else

#define PWRAP_CATALOG_Open XCATALOG_Open
#define PWRAP_CATALOG_Close XCATALOG_Close
#define PWRAP_CATALOG_AddItem XCATALOG_AddItem
#define PWRAP_CATALOG_FinishProcess XCATALOG_FinishProcess
#define PWRAP_CATALOG_FilterSortType XCATALOG_FilterSortType
#define PWRAP_CATALOG_SetPropData XCATALOG_SetPropData
#define PWRAP_CATALOG_SetPropString XCATALOG_SetPropString
#define PWRAP_CATALOG_SetPropNumber XCATALOG_SetPropNumber
#define PWRAP_CATALOG_SetPropBool XCATALOG_SetPropBool
#define PWRAP_CATALOG_CommitDeleteItem XCATALOG_CommitDeleteItem
#define PWRAP_CATALOG_DeleteAll XCATALOG_DeleteAll

#endif
#endif
