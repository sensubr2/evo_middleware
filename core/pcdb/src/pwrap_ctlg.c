/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  PCDB                                                *
*  Task/Module Name    :  Booking module wrapper for DVRLite Box  & Zapper    *
*  File Name           :  pwrap_ctlg.c                                        *
*  Author              :  Sahana Vadwa                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :   This Module defines the DVRLite wrapper Catalog interface exposed to xtv                *
*                      :                                                      *
*                                                                             *
******************************************************************************/

#include <string.h>

/* XTV specific headers */
#include "xtv1_037.h"
#include "xtvtypes.h"
#include "x37_ctlg.h"
#include "xdebug_ng.h"
#ifdef FEATURE_MR_DVR_SERVER
#include "ara_server.h"
#endif

#include "type.h"
#include "pcdb.h"
#include "pwrap_ctlg.h"
#include "pcatalog.h"
#include "p37_ctlg.h"

XDEBUG_DEFINE_FILE("pwrap_ctlg.c", PCDB);

#ifdef XTVSER_FEATURE_LIVE_DB_SUPPORT
/* The below list is a map of Nvram slot numbers and corresponding XTV Prog IDs of the booked events.
Here index of this array corresponds to the NVRAM Slot Number and the value stored at that index is the XTV Prog ID*/
	
static XCATHANDLE f_psc_general_catalog_handle = XCATHANDLE_ILLEGAL;

static XCATHANDLE f_xtv_general_catalog_handle = XCATHANDLE_ILLEGAL;
#endif

typedef enum
_COPY_DIRECTION
	{
	COPY_FROM_XTV_TO_PSCLITE,
	COPY_FROM_PSCLITE_TO_XTV
} COPY_DIRECTION;


#if 0
static void GetPSCProgHandlefromXTVProgID(XULONG xtv_prog_id, XUSHORT* psc_prog_handle);
static void AddEventToXTVProgIDList(XUSHORT psc_prog_handle, XULONG xtv_prog_id);
static void DeleteEventFromXTVProgIDList(XUSHORT psc_prog_handle, XULONG xtv_prog_id);
static void InitialiseXTVProgIDList(void);
#endif
	
/************************************************************************************************/
#ifdef XTVSER_FEATURE_LIVE_DB_SUPPORT

void PCDB_InitPCatalogModule(void)
	{
	XDEBUG_DEFINE_FUNC(PCDB_InitPCatalogModule)

	PCDB_WRAP_CATALOG_SetClient								= PCATALOG_SetClient;
	/*PCDB_WRAP_CATALOG_GetClient							= PCATALOG_GetClient;*/
	PCDB_WRAP_CATALOG_Lock									= PCATALOG_Lock;
	PCDB_WRAP_CATALOG_Unlock                                = PCATALOG_Unlock;
	/*PCDB_WRAP_CATALOG_GetNumItems 						= PCATALOG_GetNumItems;
	PCDB_WRAP_CATALOG_GetItem								= PCATALOG_GetItem;
	PCDB_WRAP_CATALOG_GetIndex 								= PCATALOG_GetIndex;
	PCDB_WRAP_CATALOG_AddManualItem							= PCATALOG_AddManualItem;
	PCDB_WRAP_CATALOG_AddItemFromRB							= PCATALOG_AddItemFromRB;
	PCDB_WRAP_CATALOG_AddIpProgramItem						= PCATALOG_AddIpProgramItem;
	PCDB_WRAP_CATALOG_StartProcess							= PCATALOG_StartProcess;
	PCDB_WRAP_CATALOG_FinishProcessAll						= PCATALOG_FinishProcessAll;
	PCDB_WRAP_CATALOG_FreeProgramHandle						= PCATALOG_FreeProgramHandle;*/
	PCDB_WRAP_CATALOG_FindFirstType							= PCATALOG_FindFirstType;
	PCDB_WRAP_CATALOG_FindNextType							= PCATALOG_FindNextType;
	/*PCDB_WRAP_CATALOG_FindPrevType						= PCATALOG_FindPrevType;
	PCDB_WRAP_CATALOG_SetFilterData    						= PCATALOG_SetFilterData;
	PCDB_WRAP_CATALOG_GetFilterData							= PCATALOG_GetFilterData;
	PCDB_WRAP_CATALOG_VIEW_AddFilterParamString				= PCATALOG_VIEW_AddFilterParamString;
	PCDB_WRAP_CATALOG_VIEW_AddFilterParamUlong				= PCATALOG_VIEW_AddFilterParamUlong;
	PCDB_WRAP_CATALOG_VIEW_AddFilterParamBool				= PCATALOG_VIEW_AddFilterParamBool;
	PCDB_WRAP_CATALOG_VIEW_RemoveFilterParam				= PCATALOG_VIEW_RemoveFilterParam;*/
	PCDB_WRAP_CATALOG_FindById								= PCATALOG_FindById;
	/*PCDB_WRAP_CATALOG_FindByRef							= PCATALOG_FindByRef;
	PCDB_WRAP_CATALOG_FindByRefAll							= PCATALOG_FindByRefAll;
	PCDB_WRAP_CATALOG_FindByIpProgramLoc					= PCATALOG_FindByIpProgramLoc;
	PCDB_WRAP_CATALOG_FindByPropSubstring					= PCATALOG_FindByPropSubstring;
	PCDB_WRAP_CATALOG_FindByPropMatchString					= PCATALOG_FindByPropMatchString;
	PCDB_WRAP_CATALOG_FindRecordingByDest					= PCATALOG_FindRecordingByDest;
	PCDB_WRAP_CATALOG_FindByFileNameAll						= PCATALOG_FindByFileNameAll;
	PCDB_WRAP_CATALOG_GetPropertyInfo						= PCATALOG_GetPropertyInfo;
	PCDB_WRAP_CATALOG_SetPropChar							= PCATALOG_SetPropChar;
	PCDB_WRAP_CATALOG_SetPropShort							= PCATALOG_SetPropShort;
	PCDB_WRAP_CATALOG_SetPropLong							= PCATALOG_SetPropLong;
	PCDB_WRAP_CATALOG_SetPropXI64							= PCATALOG_SetPropXI64;*/
	PCDB_WRAP_CATALOG_GetPropData							= PCATALOG_GetPropData;
	PCDB_WRAP_CATALOG_GetPropString							= PCATALOG_GetPropString;
	PCDB_WRAP_CATALOG_GetPropNumber							= PCATALOG_GetPropNumber;
	PCDB_WRAP_CATALOG_GetPropBool							= PCATALOG_GetPropBool;
	PCDB_WRAP_CATALOG_GetPropChar							= PCATALOG_GetPropChar;
	PCDB_WRAP_CATALOG_GetPropShort							= PCATALOG_GetPropShort;
	PCDB_WRAP_CATALOG_GetPropLong							= PCATALOG_GetPropLong;
	PCDB_WRAP_CATALOG_GetPropXI64							= PCATALOG_GetPropXI64;
	/*PCDB_WRAP_CATALOG_IsPropInitialized					= PCATALOG_IsPropInitialized;
	PCDB_WRAP_CATALOG_CopyProperties						= PCATALOG_CopyProperties;
	PCDB_WRAP_CATALOG_RegisterConfirmDeletion				= PCATALOG_RegisterConfirmDeletion;
	PCDB_WRAP_CATALOG_UnregisterConfirmDeletion				= PCATALOG_UnregisterConfirmDeletion;
	PCDB_WRAP_CATALOG_ContinueDeletion						= PCATALOG_ContinueDeletion;
	PCDB_WRAP_CATALOG_GetProgramSizeInPercentage			= PCATALOG_GetProgramSizeInPercentage;
	PCDB_WRAP_CATALOG_GetProgramSize						= PCATALOG_GetProgramSize;
	PCDB_WRAP_CATALOG_GetRealDuration						= PCATALOG_GetRealDuration;
	PCDB_WRAP_CATALOG_GetNumSamePPVItems					= PCATALOG_GetNumSamePPVItems;
	PCDB_WRAP_CATALOG_SetMultiEventPPV						= PCATALOG_SetMultiEventPPV;
	PCDB_WRAP_CATALOG_GetGuardTimeState						= PCATALOG_GetGuardTimeState;
	PCDB_WRAP_CATALOG_GetSubtotalSizeinKB					= PCATALOG_GetSubtotalSizeinKB;
	PCDB_WRAP_CATALOG_ApproxedFreeDisk						= PCATALOG_ApproxedFreeDisk;
	PCDB_WRAP_CATALOG_GetLastCopyIndex						= PCATALOG_GetLastCopyIndex;
	PCDB_WRAP_CATALOG_CreateTestRecordings					= PCATALOG_CreateTestRecordings;
	PCDB_WRAP_CATALOG_SkipPointGetNum						= PCATALOG_SkipPointGetNum;
	PCDB_WRAP_CATALOG_SkipPointGet							= PCATALOG_SkipPointGet;			
	PCDB_WRAP_CATALOG_SkipPointRemove						= PCATALOG_SkipPointRemove;			
	PCDB_WRAP_CATALOG_SkipPointAdd							= PCATALOG_SkipPointAdd;
	PCDB_WRAP_CATALOG_SkipPointGetNext						= PCATALOG_SkipPointGetNext;
	PCDB_WRAP_CATALOG_SkipPointGetPrevious					= PCATALOG_SkipPointGetPrevious;		
	PCDB_WRAP_CATALOG_IsCACompatible						= PCATALOG_IsCACompatible;*/

}
#endif
/************************************************************************************************/

void PCDB_InitXCatalogModule(void)
	{
	XDEBUG_DEFINE_FUNC(PCDB_InitXCatalogModule)

	PCDB_WRAP_CATALOG_SetClient								= XCATALOG_SetClient;
	/*PCDB_WRAP_CATALOG_GetClient							= XCATALOG_GetClient;*/
	PCDB_WRAP_CATALOG_Lock									= XCATALOG_Lock;
	PCDB_WRAP_CATALOG_Unlock                                = XCATALOG_Unlock;
	/*PCDB_WRAP_CATALOG_GetNumItems 						= XCATALOG_GetNumItems;
	PCDB_WRAP_CATALOG_GetItem								= XCATALOG_GetItem;
	PCDB_WRAP_CATALOG_GetIndex 								= XCATALOG_GetIndex;
	PCDB_WRAP_CATALOG_AddManualItem							= XCATALOG_AddManualItem;
	PCDB_WRAP_CATALOG_AddItemFromRB							= XCATALOG_AddItemFromRB;
	PCDB_WRAP_CATALOG_AddIpProgramItem						= XCATALOG_AddIpProgramItem;
	PCDB_WRAP_CATALOG_StartProcess							= XCATALOG_StartProcess;
	PCDB_WRAP_CATALOG_FinishProcessAll						= XCATALOG_FinishProcessAll;
	PCDB_WRAP_CATALOG_FreeProgramHandle						= XCATALOG_FreeProgramHandle;*/
	PCDB_WRAP_CATALOG_FindFirstType							= XCATALOG_FindFirstType;
	PCDB_WRAP_CATALOG_FindNextType							= XCATALOG_FindNextType;
	/*PCDB_WRAP_CATALOG_FindPrevType						= XCATALOG_FindPrevType;
	PCDB_WRAP_CATALOG_SetFilterData    						= XCATALOG_SetFilterData;
	PCDB_WRAP_CATALOG_GetFilterData							= XCATALOG_GetFilterData;
	PCDB_WRAP_CATALOG_VIEW_AddFilterParamString				= XCATALOG_VIEW_AddFilterParamString;
	PCDB_WRAP_CATALOG_VIEW_AddFilterParamUlong				= XCATALOG_VIEW_AddFilterParamUlong;
	PCDB_WRAP_CATALOG_VIEW_AddFilterParamBool				= XCATALOG_VIEW_AddFilterParamBool;
	PCDB_WRAP_CATALOG_VIEW_RemoveFilterParam				= XCATALOG_VIEW_RemoveFilterParam;*/
	PCDB_WRAP_CATALOG_FindById								= XCATALOG_FindById;
	/*PCDB_WRAP_CATALOG_FindByRef							= XCATALOG_FindByRef;
	PCDB_WRAP_CATALOG_FindByRefAll							= XCATALOG_FindByRefAll;
	PCDB_WRAP_CATALOG_FindByIpProgramLoc					= XCATALOG_FindByIpProgramLoc;
	PCDB_WRAP_CATALOG_FindByPropSubstring					= XCATALOG_FindByPropSubstring;
	PCDB_WRAP_CATALOG_FindByPropMatchString					= XCATALOG_FindByPropMatchString;
	PCDB_WRAP_CATALOG_FindRecordingByDest					= XCATALOG_FindRecordingByDest;
	PCDB_WRAP_CATALOG_FindByFileNameAll						= XCATALOG_FindByFileNameAll;
	PCDB_WRAP_CATALOG_GetPropertyInfo						= XCATALOG_GetPropertyInfo;
	PCDB_WRAP_CATALOG_SetPropChar							= XCATALOG_SetPropChar;
	PCDB_WRAP_CATALOG_SetPropShort							= XCATALOG_SetPropShort;
	PCDB_WRAP_CATALOG_SetPropLong							= XCATALOG_SetPropLong;
	PCDB_WRAP_CATALOG_SetPropXI64							= XCATALOG_SetPropXI64;*/
	PCDB_WRAP_CATALOG_GetPropData							= XCATALOG_GetPropData;
	PCDB_WRAP_CATALOG_GetPropString							= XCATALOG_GetPropString;
	PCDB_WRAP_CATALOG_GetPropNumber							= XCATALOG_GetPropNumber;
	PCDB_WRAP_CATALOG_GetPropBool							= XCATALOG_GetPropBool;
	PCDB_WRAP_CATALOG_GetPropChar							= XCATALOG_GetPropChar;
	PCDB_WRAP_CATALOG_GetPropShort							= XCATALOG_GetPropShort;
	PCDB_WRAP_CATALOG_GetPropLong							= XCATALOG_GetPropLong;
	PCDB_WRAP_CATALOG_GetPropXI64							= XCATALOG_GetPropXI64;
	/*PCDB_WRAP_CATALOG_IsPropInitialized					= XCATALOG_IsPropInitialized;
	PCDB_WRAP_CATALOG_CopyProperties						= XCATALOG_CopyProperties;
	PCDB_WRAP_CATALOG_RegisterConfirmDeletion				= XCATALOG_RegisterConfirmDeletion;
	PCDB_WRAP_CATALOG_UnregisterConfirmDeletion				= XCATALOG_UnregisterConfirmDeletion;
	PCDB_WRAP_CATALOG_ContinueDeletion						= XCATALOG_ContinueDeletion;
	PCDB_WRAP_CATALOG_GetProgramSizeInPercentage			= XCATALOG_GetProgramSizeInPercentage;
	PCDB_WRAP_CATALOG_GetProgramSize						= XCATALOG_GetProgramSize;
	PCDB_WRAP_CATALOG_GetRealDuration						= XCATALOG_GetRealDuration;
	PCDB_WRAP_CATALOG_GetNumSamePPVItems					= XCATALOG_GetNumSamePPVItems;
	PCDB_WRAP_CATALOG_SetMultiEventPPV						= XCATALOG_SetMultiEventPPV;
	PCDB_WRAP_CATALOG_GetGuardTimeState						= XCATALOG_GetGuardTimeState;
	PCDB_WRAP_CATALOG_GetSubtotalSizeinKB					= XCATALOG_GetSubtotalSizeinKB;
	PCDB_WRAP_CATALOG_ApproxedFreeDisk						= XCATALOG_ApproxedFreeDisk;
	PCDB_WRAP_CATALOG_GetLastCopyIndex						= XCATALOG_GetLastCopyIndex;
	PCDB_WRAP_CATALOG_CreateTestRecordings					= XCATALOG_CreateTestRecordings;
	PCDB_WRAP_CATALOG_SkipPointGetNum						= XCATALOG_SkipPointGetNum;
	PCDB_WRAP_CATALOG_SkipPointGet							= XCATALOG_SkipPointGet;
	PCDB_WRAP_CATALOG_SkipPointRemove						= XCATALOG_SkipPointRemove;				
	PCDB_WRAP_CATALOG_SkipPointAdd							= XCATALOG_SkipPointAdd;
	PCDB_WRAP_CATALOG_SkipPointGetNext						= XCATALOG_SkipPointGetNext;
	PCDB_WRAP_CATALOG_SkipPointGetPrevious					= XCATALOG_SkipPointGetPrevious;			
	PCDB_WRAP_CATALOG_IsCACompatible						= XCATALOG_IsCACompatible;*/					

}

XSTATUS (*PCDB_WRAP_CATALOG_Lock) ( _in_ XCATHANDLE cat_handle);
XSTATUS (*PCDB_WRAP_CATALOG_GetNumItems)( _in_  XCATHANDLE cat_handle,_out_ XULONG     *p_num_entries );
XSTATUS (*PCDB_WRAP_CATALOG_FindFirstType) (_in_  XCATHANDLE       cat_handle,_in_  XSORT_FUNC_TYPE sort_type,_out_ XPROGHANDLE   *p_prog_handle );
XSTATUS (*PCDB_WRAP_CATALOG_FindNextType) (_in_  XCATHANDLE cat_handle,_in_  XSORT_FUNC_TYPE sort_type,_in_  XPROGHANDLE   prog_old,_out_ XPROGHANDLE   *pProg_new);
XSTATUS (*PCDB_WRAP_CATALOG_FindPrevType) (XCATHANDLE cat_handle,XSORT_FUNC_TYPE sort_type,XPROGHANDLE prog_old,XPROGHANDLE *pProg_new /* \XRPC OUT */ );
XSTATUS (*PCDB_WRAP_CATALOG_FindById) ( _in_  XCATHANDLE     cat_handle,_out_ XPROGHANDLE *p_prog_handle,_in_  XPROGRAM_ID    id);
XSTATUS (*PCDB_WRAP_CATALOG_FindByRef) (_in_  XCATHANDLE cat_handle,_out_ XPROGHANDLE *p_prog_handle,_in_  XLOCATOR_EVENT *x_event_ref,_in_  XTIME *pTime);
XSTATUS (*PCDB_WRAP_CATALOG_FindByRefAll)(_in_  XCATHANDLE cat_handle,_in_  XLOCATOR_EVENT *x_event_ref,_in_  XTIME *pTime,_out_ int *pNum_items_found,_out_ XPROGHANDLE *p_prog_handle);
XSTATUS (*PCDB_WRAP_CATALOG_GetItem)( _in_  XCATHANDLE cat_handle,_out_ XPROGHANDLE *p_prog_handle, _in_  XULONG item_index);
XSTATUS (*PCDB_WRAP_CATALOG_GetIndex)( _in_  XCATHANDLE cat_handle,_in_  XPROGHANDLE prog_handle,_out_ XULONG *pIndex);
XSTATUS (*PCDB_WRAP_CATALOG_GetPropData)(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _in_  XCATALOG_PROP prop_num,
            _in_out_ XDATA          *pData);

XSTATUS (*PCDB_WRAP_CATALOG_GetPropString)(
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle,
            _in_ XCATALOG_PROP prop_num,
            _out_ XUCHAR         *str  );
			
XSTATUS (*PCDB_WRAP_CATALOG_GetPropNumber)(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _in_  XCATALOG_PROP prop_num,
            _out_ XULONG         *pVal);
			
XSTATUS (*PCDB_WRAP_CATALOG_GetPropBool) (
		_in_  XCATHANDLE     cat_handle,
		_in_  XPROGHANDLE prog_handle,
		_in_  XCATALOG_PROP prop_num,
		_out_ XBOOL          *pVal);
		
XSTATUS (*PCDB_WRAP_CATALOG_Unlock)(_in_ XCATHANDLE cat_handle);
XSTATUS (*PCDB_WRAP_CATALOG_SetClient)(_in_ XCATHANDLE catHandle, _in_ XCLIENT_ID clientId);
XSTATUS (*PCDB_WRAP_CATALOG_GetClient)(_in_ XCATHANDLE catHandle ,_out_ XCLIENT_ID *pClientId);
XSTATUS (*PCDB_WRAP_CATALOG_AddManualItem) (_in_  XCATHANDLE        cat_handle,
                _out_ XPROGHANDLE    *p_prog_handle ,
                _in_  XLOCATOR_EVENT    *x_event_ref ,
                _in_  XTIME *pTime ,
                _in_  XDURATION duration,
                _in_  XBOOKING_STRATEGY strategy,
                _in_  XRECORD_MAN_FREQUENCY Frequency);

XSTATUS (*PCDB_WRAP_CATALOG_AddItemFromRB) (_in_ XCATHANDLE cat_handle,
                _in_ XPROGHANDLE prog_handle,  
                _out_ XPROGHANDLE *pNew_prog_handle);

XSTATUS (*PCDB_WRAP_CATALOG_AddIpProgramItem) (_in_  XCATHANDLE	cat_handle
                ,_out_ XPROGHANDLE      *p_prog_handle,
                _in_  XLOCATOR_IP_PROGRAM    *pIp_program,
                _in_  XIP_PROGRAM_BOOKING_PARAMS *pBooking_params );

XSTATUS (*PCDB_WRAP_CATALOG_StartProcess) ( _in_ XCATHANDLE     cat_handle,_in_ XPROGHANDLE prog_handle);
XSTATUS (*PCDB_WRAP_CATALOG_FinishProcessAll) (_in_ XCATHANDLE cat_handle, _in_ XBOOL do_commit);
XSTATUS (*PCDB_WRAP_CATALOG_FreeProgramHandle) (_in_ XCATHANDLE     cat_handle,_in_ XPROGHANDLE prog_handle );
XSTATUS (*PCDB_WRAP_CATALOG_SetFilterData) ( _in_ XCATHANDLE cat_handle,_in_ XULONG data);
XSTATUS (*PCDB_WRAP_CATALOG_GetFilterData) ( _in_  XCATHANDLE  cat_handle,_out_ XULONG *pData);
XSTATUS (*PCDB_WRAP_CATALOG_VIEW_AddFilterParamString)( _in_ XCATHANDLE cat_handle,
		_in_ XCATALOG_FILTER_PARAM filter_param,
		_in_ const XUCHAR*  filter_param_str ,
		_in_ XBOOL is_last);

XSTATUS (*PCDB_WRAP_CATALOG_VIEW_AddFilterParamUlong)(	_in_ XCATHANDLE cat_handle,
		_in_ XCATALOG_FILTER_PARAM filter_param,
		_in_ XULONG  filter_param_ulong,
		_in_ XBOOL is_last);
		
XSTATUS (*PCDB_WRAP_CATALOG_VIEW_AddFilterParamBool)(	_in_ XCATHANDLE cat_handle,
		_in_ XCATALOG_FILTER_PARAM filter_param,
		_in_ XBOOL filter_param_bool,
		_in_ XBOOL is_last);
		
XSTATUS (*PCDB_WRAP_CATALOG_VIEW_RemoveFilterParam)(_in_ XCATHANDLE cat_handle,
		_in_ XCATALOG_FILTER_PARAM filter_param,
		_in_ XBOOL is_last);
		
XSTATUS (*PCDB_WRAP_CATALOG_FindByIpProgramLoc)(_in_  XCATHANDLE cat_handle,
		_in_  XLOCATOR_IP_PROGRAM	*pIp_program,
		_out_ int *pNum_items_found,
		_out_ XPROGHANDLE *p_prog_handle);
		
XSTATUS (*PCDB_WRAP_CATALOG_FindByPropSubstring)(_in_ XCATHANDLE		cat_handle,
		_out_ XPROGHANDLE	*p_prog_handle,
		_in_ XCATALOG_PROP	prop_num,
		_in_ XUCHAR			*pSub_string,
		_in_ XPROGHANDLE	prev_prog_handle,
		_in_ XCATALOG_SUBSTRING_SEARCH_FLAGS	flags);
		
XSTATUS (*PCDB_WRAP_CATALOG_FindByPropMatchString)(_in_ XCATHANDLE		cat_handle,
		_out_ XPROGHANDLE	*p_prog_handle,
		_out_ XCATALOG_STRING_SEARCH_RESULT *match ,
		_in_ XCATALOG_PROP	prop_num,
		_in_ XUCHAR			*pMatch_string,
		_in_ XPROGHANDLE	prev_prog_handle,
		_in_ XCATALOG_SUBSTRING_SEARCH_FLAGS	flags);
		
XSTATUS (*PCDB_WRAP_CATALOG_FindRecordingByDest)(
        _in_  XCATHANDLE     cat_handle,
        _in_  XLOCATOR 		 *pDest,
        _out_ int            *pNum_items_found,
        _out_ XPROGHANDLE    *p_prog_handle);
		
XSTATUS (*PCDB_WRAP_CATALOG_FindByFileNameAll)(
        _in_  XCATHANDLE     cat_handle,
        _in_  XUCHAR*        pFileName,
        _out_ XULONG         *pNum_items_found,
        _out_ XPROGHANDLE    *pProg_handle);
			
XSTATUS (*PCDB_WRAP_CATALOG_GetPropertyInfo) (
		_in_  XCATHANDLE             cat_handle,
		_in_ XCATALOG_PROP prop_num,
		_out_ XUSHORT *pNum_items,
		_out_ XPROP_TYPE *pProp_type);
		
XSTATUS (*PCDB_WRAP_CATALOG_SetPropChar)(_in_ XCATHANDLE     cat_handle,
		_in_ XPROGHANDLE prog_handle,
		_in_ XCATALOG_PROP prop_num,
		_in_ XUCHAR         val);
		
XSTATUS (*PCDB_WRAP_CATALOG_SetPropShort)(_in_ XCATHANDLE     cat_handle,
		_in_ XPROGHANDLE prog_handle,
		_in_ XCATALOG_PROP prop_num,
		_in_ XUSHORT         val);

XSTATUS (*PCDB_WRAP_CATALOG_SetPropLong)(_in_ XCATHANDLE     cat_handle,
		_in_ XPROGHANDLE prog_handle,
		_in_ XCATALOG_PROP prop_num,
		_in_ XULONG         val);
		
XSTATUS (*PCDB_WRAP_CATALOG_SetPropXI64)(_in_ XCATHANDLE     cat_handle,
		_in_ XPROGHANDLE prog_handle,
		_in_ XCATALOG_PROP  prop_num,
		_in_ XI64* pVal);
		
XSTATUS (*PCDB_WRAP_CATALOG_GetPropChar)(_in_  XCATHANDLE     cat_handle,
		_in_  XPROGHANDLE prog_handle,
		_in_  XCATALOG_PROP prop_num,
		_out_ XUCHAR         *pVal);

XSTATUS (*PCDB_WRAP_CATALOG_GetPropShort)(_in_  XCATHANDLE     cat_handle,
		_in_  XPROGHANDLE prog_handle,
		_in_  XCATALOG_PROP prop_num,
		_out_ XUSHORT         *pVal);
		
XSTATUS (*PCDB_WRAP_CATALOG_GetPropLong)(_in_  XCATHANDLE		cat_handle,
		_in_  XPROGHANDLE		prog_handle,
		_in_  XCATALOG_PROP	prop_num,
		_out_ XULONG			*pVal);
		
XSTATUS (*PCDB_WRAP_CATALOG_GetPropXI64)(_in_ XCATHANDLE     cat_handle,
		_in_ XPROGHANDLE prog_handle,
		_in_ XCATALOG_PROP  prop_num,
		_in_ XI64* pVal);		

XSTATUS (*PCDB_WRAP_CATALOG_IsPropInitialized)(
		_in_  XCATHANDLE     cat_handle,
		_in_  XPROGHANDLE prog_handle,
		_in_  XCATALOG_PROP prop_num,
		_out_ XBOOL          *pVal);

XSTATUS (*PCDB_WRAP_CATALOG_CopyProperties)(XCATHANDLE cat_handle,
		XPROGHANDLE from_prog_handle,
		XPROGHANDLE to_prog_handle,
		XCATALOG_COPY_PROP_OPTIONS options);

XSTATUS (*PCDB_WRAP_CATALOG_RegisterConfirmDeletion)(
		_in_ XCATALOG_CONFIRM_DELETION_FUNCTION  callback,
		_in_ const XUCHAR * cb_name  , 
		_out_ DELETE_CONFIRMATION_CB_HANDLE * cb_handle);
		
XSTATUS (*PCDB_WRAP_CATALOG_UnregisterConfirmDeletion)(_in_ DELETE_CONFIRMATION_CB_HANDLE cb_handle);
XSTATUS (*PCDB_WRAP_CATALOG_ContinueDeletion)(_in_ XCATHANDLE  cat_handle, _in_ XPROGHANDLE prog_handle);
XSTATUS (*PCDB_WRAP_CATALOG_GetProgramSizeInPercentage) (
		_in_  XCATHANDLE     cat_handle,
		_in_  XPROGHANDLE prog_handle,
		_out_ XUCHAR         *pSize);
		
XSTATUS (*PCDB_WRAP_CATALOG_GetProgramSize) (
		_in_  XCATHANDLE     cat_handle,
		_in_  XPROGHANDLE prog_handle,
		_out_ XULONG         *pSize);
		
XSTATUS (*PCDB_WRAP_CATALOG_GetRealDuration)(
		_in_  XCATHANDLE     cat_handle,
		_in_  XPROGHANDLE prog_handle,
		_out_ XDURATION      *pReal_duration);
		
XSTATUS (*PCDB_WRAP_CATALOG_GetNumSamePPVItems) (
		_in_ 	XCATHANDLE cat_handle,
		_in_ 	XPROGHANDLE prog_handle,
		_out_ 	XULONG *pNum_items);
					
XSTATUS (*PCDB_WRAP_CATALOG_SetMultiEventPPV) (
		XCATHANDLE cat_handle _in_,
		XPROGHANDLE prog_handle _in_,
		XDURATION corrected_grace_period _in_);

XSTATUS (*PCDB_WRAP_CATALOG_GetGuardTimeState) (
		_in_ XCATHANDLE cat_handle,
		_in_ XPROGHANDLE prog_handle,
		_out_ XCATALOG_GUARD_TIME *pProgram_guard_time);
		
XSTATUS (*PCDB_WRAP_CATALOG_GetSubtotalSizeinKB) (
		_in_ XCATHANDLE     cat_handle,
		_in_ XPROGHANDLE prog_handle,
		_out_ XULONG        *pAggregate_capacity);
		
XSTATUS (*PCDB_WRAP_CATALOG_ApproxedFreeDisk) (
		_in_  XCATHANDLE cat_handle,
		_in_  XBOOL      addDeleted,
		_in_  XBOOL      removeBooked,
		_out_ XULONG     *pSize);
		
XSTATUS (*PCDB_WRAP_CATALOG_GetLastCopyIndex) (
		_in_  XCATHANDLE cat_handle,
		_out_ XUCHAR     *pLastIndex);
		
XSTATUS (*PCDB_WRAP_CATALOG_CreateTestRecordings)(
		XCATHANDLE cat_handle,
		XUCHAR *event_prefix ,
		XUCHAR *file_prefix  ,
		XULONG *num_records  ,
		XULONG *recording_size,
		XULONG quota_type,
		XULONG file_type,
		XEVENT_STATUS event_status);
					
XSTATUS (*PCDB_WRAP_CATALOG_SkipPointGetNum)(
		_in_  XCATHANDLE     cat_handle,
		_in_  XPROGHANDLE prog_handle,
		_out_ XULONG         *pNumPoints);
		
XSTATUS (*PCDB_WRAP_CATALOG_SkipPointGet)(
		_in_ XCATHANDLE     cat_handle,
		_in_ XPROGHANDLE prog_handle,
		_in_ XULONG         item_index,
		_out_ XDURATION     *pDuration );
		
XSTATUS (*PCDB_WRAP_CATALOG_SkipPointRemove)(_in_ XCATHANDLE     cat_handle,
		_in_ XPROGHANDLE prog_handle,
		_in_ XULONG         item_index);
		
XSTATUS (*PCDB_WRAP_CATALOG_SkipPointAdd)(
		_in_ XCATHANDLE     cat_handle,
		_in_ XPROGHANDLE prog_handle,
		_in_ XDURATION      current);
		
XSTATUS (*PCDB_WRAP_CATALOG_SkipPointGetNext)(
        _in_ XCATHANDLE      cat_handle,
        _in_  XPROGHANDLE prog_handle,
        _in_  XDURATION      current,
        _out_ XDURATION      *pOffset ,
        _out_ XLONG          *pPoint_index );
		
XSTATUS (*PCDB_WRAP_CATALOG_SkipPointGetPrevious)(
		_in_  XCATHANDLE     cat_handle,
		_in_  XPROGHANDLE prog_handle,
		_in_  XDURATION      current,
		_out_ XDURATION      *pOffset,
		_out_ XLONG          *pPoint_index);
		
XSTATUS (*PCDB_WRAP_CATALOG_IsCACompatible)(
		_in_  XCATHANDLE     cat_handle,
		_in_  XPROGHANDLE prog_handle,
		_out_ XBOOL          *is_compatible );


#ifdef XTVSER_FEATURE_LIVE_DB_SUPPORT
/************************************************************************************
*The following APIs will use both XTV as well as PSC Lite in PVR Mode but only PSC in LIVE mode
* @Start{
************************************************************************************/

/*********************************************************************/
/* Function: PCDB_WRAP_CATALOG_Open                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS PCDB_WRAP_CATALOG_Open( _in_out_ XCATHANDLE *pCat_handle,_in_ const XUCHAR *cat_name)
{
	XSTATUS status = XSTATUS_ERROR;
		XCATHANDLE psc_cat_handle = XCATHANDLE_ILLEGAL;

	XDEBUG_DEFINE_FUNC(PCDB_WRAP_CATALOG_Open)

	XDEBUG_EAPIENTER_0(0u," PCDB_WRAP_CATALOG_Open ");
	


	if(currentPcdbMode == PCDB_SYSTEM_MODE_LIVE)
	{
		status = PCATALOG_Open(pCat_handle,cat_name);
		if((status == XSTATUS_OK)&&(strcmp((char *)cat_name,(char *)XTV_SIM_CATALOG_GENERAL) == 0))
		{
			f_psc_general_catalog_handle = *pCat_handle;
		}
	}
	else
	if(currentPcdbMode == PCDB_SYSTEM_MODE_PVR)
	{
		status = XCATALOG_Open(pCat_handle,cat_name);
		if((status == XSTATUS_OK)&&(strcmp((char *)cat_name,(char *)XTV_SIM_CATALOG_GENERAL) == 0))
		{
			f_xtv_general_catalog_handle = *pCat_handle;
			/* The below code will be required for conventional PVR boxes if reminders have to be booked in NVRAM*/
			/* this is being used only for testing on PVR boxes*/
			if(f_psc_general_catalog_handle == XCATHANDLE_ILLEGAL)
			{
				if(XSTATUS_OK == PCATALOG_Open(&psc_cat_handle,cat_name))
				{
					f_psc_general_catalog_handle = psc_cat_handle;
				}
			}
		}
	}

	XDEBUG_EAPIEXIT_1(0u," PCDB_WRAP_CATALOG_Open : Return Status = %u",status);

	return status;
}


/*********************************************************************/
/* Function: PCDB_WRAP_CATALOG_Close                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS PCDB_WRAP_CATALOG_Close ( _in_ XCATHANDLE cat_handle)
{
	XSTATUS status = XSTATUS_ERROR;
	
	XDEBUG_DEFINE_FUNC(PCDB_WRAP_CATALOG_Close)

	XDEBUG_EAPIENTER_0(0u," PCDB_WRAP_CATALOG_Close ");
	


	if(currentPcdbMode == PCDB_SYSTEM_MODE_LIVE)
	{
		status = PCATALOG_Close (cat_handle);
		if((f_psc_general_catalog_handle == cat_handle)&&(status == XSTATUS_OK))
		{
			f_psc_general_catalog_handle = XCATHANDLE_ILLEGAL;
		}
	}
	else
	if(currentPcdbMode == PCDB_SYSTEM_MODE_PVR)
	{
		status = XCATALOG_Close (cat_handle);
		if((f_xtv_general_catalog_handle == cat_handle)&&(status == XSTATUS_OK))
		{
			f_xtv_general_catalog_handle = XCATHANDLE_ILLEGAL;
		}
	}

	XDEBUG_EAPIEXIT_1(0u," PCDB_WRAP_CATALOG_Close : Return Status = %u",status);

	return status;
}


/*********************************************************************/
/* Function: PCDB_WRAP_CATALOG_FilterSortType                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS PCDB_WRAP_CATALOG_FilterSortType(_in_ XCATHANDLE cat_handle, _in_ XFILTER_FUNC_TYPE filter_type,_in_ XSORT_FUNC_TYPE   sort_type)
{
	XSTATUS status = XSTATUS_ERROR;
	
	XDEBUG_DEFINE_FUNC(PCDB_WRAP_CATALOG_FilterSortType)

	XDEBUG_EAPIENTER_0(0u," PCDB_WRAP_CATALOG_FilterSortType ");
	


	if(currentPcdbMode == PCDB_SYSTEM_MODE_LIVE)
	{
		status = PCATALOG_FilterSortType(cat_handle,filter_type,sort_type);
	}
	else
	if(currentPcdbMode == PCDB_SYSTEM_MODE_PVR)
	{
		status = XCATALOG_FilterSortType(cat_handle,filter_type,sort_type);
		/* The below code will be required for conventional PVR boxes if reminders have to be booked in NVRAM*/
		/* this is being used only for testing on PVR boxes*/
		if((f_xtv_general_catalog_handle == cat_handle)&&(status == XSTATUS_OK)
			&&(f_psc_general_catalog_handle != XCATHANDLE_ILLEGAL))
		{
			PCATALOG_FilterSortType(f_psc_general_catalog_handle,filter_type,sort_type);;
		}
	}

	XDEBUG_EAPIEXIT_1(0u," PCDB_WRAP_CATALOG_FilterSortType : Return Status = %u",status);

	return status;
}

#if 0
/*********************************************************************/
/* Function: PCDB_WRAP_CATALOG_AddItem                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS PCDB_WRAP_CATALOG_AddItem(_in_ XCATHANDLE cat_handle, _out_ XPROGHANDLE* p_prog_handle, _in_ XLOCATOR_EVENT* x_event_ref, _in_ XTIME* pTime, _in_  XDURATION duration,_in_ XBOOKING_STRATEGY strategy,_in_ XUCHAR ppv_nvram_slot_num)
{
	XSTATUS status = XSTATUS_ERROR;
		XULONG xtv_prog_id = 0;
	XUSHORT psc_prog_handle = XPROGHANDLE_ILLEGAL;

	XDEBUG_DEFINE_FUNC(PCDB_WRAP_CATALOG_AddItem)

	XDEBUG_EAPIENTER_0(0u," PCDB_WRAP_CATALOG_AddItem ");
	


	if(currentPcdbMode == PCDB_SYSTEM_MODE_LIVE)
	{
		if(strategy == F_XBOOKING_STRATEGY_REMIND)
		{
			status = PCATALOG_AddItem(cat_handle,p_prog_handle,x_event_ref,pTime,duration,strategy,ppv_nvram_slot_num);
		}
	}
	else
	if(currentPcdbMode == PCDB_SYSTEM_MODE_PVR)
	{
		status = XCATALOG_AddItem(cat_handle,p_prog_handle,x_event_ref,pTime,duration,strategy);

		/* If the Event is added with XTV, add it with PSCLite as well */
		if((status == XSTATUS_OK)&&(strategy==F_XBOOKING_STRATEGY_REMIND))
		{
			XCATALOG_GetPropNumber(cat_handle,*p_prog_handle, E_XCATALOG_PROP_PROGRAM_ID, &xtv_prog_id);
			PCATALOG_AddItem(f_psc_general_catalog_handle,&psc_prog_handle,x_event_ref,pTime,duration,strategy,ppv_nvram_slot_num);
			if(psc_prog_handle > 0 && psc_prog_handle <= PCDB_NV_NUM_ALLOWED_BOOKINGS)
			{
				AddEventToXTVProgIDList(psc_prog_handle,xtv_prog_id);
			}
		}
	}

	XDEBUG_EXIT_POINT;
	XDEBUG_EAPIEXIT_1(0u," PCDB_WRAP_CATALOG_AddItem : Return Status = %u",status);

	return status;
}


/*********************************************************************/
/* Function: PCDB_WRAP_CATALOG_FinishProcess                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS PCDB_WRAP_CATALOG_FinishProcess (_in_ XCATHANDLE cat_handle,_in_ XPROGHANDLE prog_handle,_in_ XBOOL do_commit)
{
    XSTATUS status = XSTATUS_ERROR;
	    XULONG xtv_prog_id = 0;
    XPROGHANDLE psc_prog_handle = XPROGHANDLE_ILLEGAL;
    XLOCATOR_EVENT event_ref = {0};
    XDATA pdata = {0};
    XTIME start_time = {0};
    XBOOL is_remind = XFALSE;
    XUSHORT nvram_slot = INVALID_NVRAM_SLOT_NUMBER;

	XDEBUG_DEFINE_FUNC(PCDB_WRAP_CATALOG_FinishProcess)

	XDEBUG_EAPIENTER_2(0u," PCDB_WRAP_CATALOG_FinishProcess : prog_handle = %u, do_commit = %u", prog_handle, do_commit);
	


	if(currentPcdbMode == PCDB_SYSTEM_MODE_LIVE)
	{
		status =PCATALOG_FinishProcess(cat_handle,prog_handle,do_commit);
	}
	else
	if(currentPcdbMode == PCDB_SYSTEM_MODE_PVR)
	{
		status = XCATALOG_FinishProcess(cat_handle,prog_handle,do_commit);

		if(status == XSTATUS_OK)
		{
			XCATALOG_GetPropNumber(cat_handle,prog_handle, E_XCATALOG_PROP_PROGRAM_ID, &xtv_prog_id);
            XDEBUG_LOW_REPORT_1(0u, "PCDB_WRAP_CATALOG_FinishProcess: XCATALOG_GetPropNumber xtv_prog_id = %lu", xtv_prog_id);

			GetPSCProgHandlefromXTVProgID(xtv_prog_id,&psc_prog_handle);
            XDEBUG_LOW_REPORT_1(0u, "PCDB_WRAP_CATALOG_FinishProcess: GetPSCProgHandlefromXTVProgID psc_prog_handle = %u", psc_prog_handle);

			/*psc_prog handle found */
			if(psc_prog_handle != XPROGHANDLE_ILLEGAL)
			{
				/* This event was found in XTV ProgID List.
				This could only happen if a Remind Booking was done for this event */

				/*Check if it is still a Reminder Booking with XTV */
				status = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_REMIND, &is_remind);

                XDEBUG_LOW_REPORT_2(0u, "PCDB_WRAP_CATALOG_FinishProcess: XCATALOG_GetPropBool status = %u, is_remind = %u",status, is_remind);

				if(status == XSTATUS_OK)
				{
					if(is_remind == XTRUE)
					{
						/* NORMAL REMIND BOOKING */

						/*Commit it with PSCLite as well */
						PCATALOG_FinishProcess(f_psc_general_catalog_handle,psc_prog_handle,do_commit);
					}

					else
					{
						/* CHANGE STRATEGY : REMIND -> RECORD */
                        HandleBookingUpgrade(f_psc_general_catalog_handle, psc_prog_handle, xtv_prog_id);
					}
				}
			}
			else /*If psc_prog handle was not found this means that this event is only present in XTV*/
			{
			    XDEBUG_LOW_REPORT_0(0u, "PCDB_WRAP_CATALOG_FinishProcess: psc_prog handle was not found this means that this event is only present in XTV");

				/* Fetch event reference from XTV and search event in PSCLite */
				pdata.data = (XUCHAR*)(&event_ref);
				pdata.length = sizeof (XLOCATOR_EVENT);
				status = XCATALOG_GetPropData(cat_handle, prog_handle,E_XCATALOG_PROP_LOCATOR_EVENT, &pdata);
				status |= XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_START_TIME, &(start_time.time));

				if(status == XSTATUS_OK)
				{
					status = PCATALOG_FindByRef(f_psc_general_catalog_handle, &psc_prog_handle, &event_ref, &start_time);
                    XDEBUG_LOW_REPORT_2(0u, "PCDB_WRAP_CATALOG_FinishProcess: PCATALOG_FindByRef: status = %u, psc_prog_handle = %u",status, psc_prog_handle);

					if(psc_prog_handle!=XPROGHANDLE_ILLEGAL)
					{
						/* CHANGE STRATEGY : REMIND -> RECORD (XTVProgID Changed) */

						/* Event found in PSCLite.
						It could not be found in XTV Prog ID List because its XTV ProgID got changed while changing the startegy.
						Hence delete it from PSCLite as well as XTV ProgID List*/
                        HandleBookingUpgrade(f_psc_general_catalog_handle, psc_prog_handle, xtv_prog_id);
					}
					else if(status == XCATALOG_WARN_DIDNT_FIND_BY_REF)
					{

						/* This event was never added to PSCLite as well as XTV ProgID List.
						This could only happen if a Record Booking was done for this event */

						status = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_REMIND, &is_remind);
                        XDEBUG_LOW_REPORT_2(0u, "PCDB_WRAP_CATALOG_FinishProcess: XCATALOG_GetPropBool status = %u, is_remind = %u",status, is_remind);

						if(is_remind == XTRUE)
						{
							/* CHANGE STRATEGY : RECORD -> REMIND */
                            nvram_slot = GetHiddenBookingNVRAMSlotFromEventRef(&event_ref);
                            XDEBUG_LOW_REPORT_1(0u, "PCDB_WRAP_CATALOG_FinishProcess: GetHiddenBookingNVRAMSlotFromEventRef: nvram_slot = %u",nvram_slot);

							/* If valid nvram_slot is available update event at
							the same nvram slot else add it as a fresh entry to PSCLite*/
							CopyEvent(&psc_prog_handle, prog_handle, event_ref, start_time, COPY_FROM_XTV_TO_PSCLITE, nvram_slot);

							/* Add the event to XTV Program ID List */
							AddEventToXTVProgIDList(psc_prog_handle,xtv_prog_id);
						}
						else
						{
							/* NORMAL RECORD BOOKING */
                            XDEBUG_LOW_REPORT_0(0u, "PCDB_WRAP_CATALOG_FinishProcess: NORMAL RECORD BOOKING");
						}
					}
					status = XSTATUS_OK;
				}
			}
		}
	}

	XDEBUG_EXIT_POINT;
	XDEBUG_EAPIEXIT_1(0u," PCDB_WRAP_CATALOG_FinishProcess : Return Status = %u",status);

	return status;
}


/*********************************************************************/
/* Function: PCDB_WRAP_CATALOG_CommitDeleteItem                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS PCDB_WRAP_CATALOG_CommitDeleteItem(_in_ XCATHANDLE     cat_handle,_in_ XPROGHANDLE prog_handle)
{

	XDEBUG_DEFINE_FUNC(PCDB_WRAP_CATALOG_CommitDeleteItem)

	XSTATUS status = XSTATUS_ERROR;
		XULONG xtv_prog_id = 0;
	XUSHORT psc_prog_handle = XPROGHANDLE_ILLEGAL;

	XDEBUG_EAPIENTER_0(0u," PCDB_WRAP_CATALOG_CommitDeleteItem ");
	


	if(currentPcdbMode == PCDB_SYSTEM_MODE_LIVE)
	{
		status = PCATALOG_CommitDeleteItem(cat_handle,prog_handle);
	}
	else
	if(currentPcdbMode == PCDB_SYSTEM_MODE_PVR)
	{
		status = XCATALOG_CommitDeleteItem(cat_handle,prog_handle);

		/* If the Event is deleted from XTV, delete it from PSCLite as well */
		if(status == XSTATUS_OK)
		{
			XCATALOG_GetPropNumber(cat_handle,prog_handle, E_XCATALOG_PROP_PROGRAM_ID, &xtv_prog_id);
			GetPSCProgHandlefromXTVProgID(xtv_prog_id,&psc_prog_handle);
			PCATALOG_CommitDeleteItem(f_psc_general_catalog_handle,psc_prog_handle);
			DeleteEventFromXTVProgIDList(psc_prog_handle, xtv_prog_id);
		}
	}

	XDEBUG_EXIT_POINT;
	XDEBUG_EAPIEXIT_1(0u," PCDB_WRAP_CATALOG_CommitDeleteItem : Return Status = %u",status);

	return status;
}

/*********************************************************************/
/* Function: PCDB_WRAP_CATALOG_DeleteAll                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS PCDB_WRAP_CATALOG_DeleteAll (_in_ XCATHANDLE cat_handle)
{
	XSTATUS status = XSTATUS_ERROR;
		
	XDEBUG_DEFINE_FUNC(PCDB_WRAP_CATALOG_DeleteAll)
	
	XDEBUG_EAPIENTER_0(0u," PCDB_WRAP_CATALOG_DeleteAll ");
	


	if(currentPcdbMode == PCDB_SYSTEM_MODE_LIVE)
	{
		status = PCATALOG_DeleteAll(cat_handle);
	}
	else
	if(currentPcdbMode == PCDB_SYSTEM_MODE_PVR)
	{
		status = XCATALOG_DeleteAll(cat_handle);
		if(cat_handle == f_xtv_general_catalog_handle)
		{
			status |= PCATALOG_DeleteAll(f_psc_general_catalog_handle);
			InitialiseXTVProgIDList();
		}
	}

	XDEBUG_EXIT_POINT;
	XDEBUG_EAPIEXIT_1(0u," PCDB_WRAP_CATALOG_DeleteAll : Return Status = %u",status);

	return status;
}

/*********************************************************************/
/* Function: PCDB_WRAP_CATALOG_SetPropData                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS PCDB_WRAP_CATALOG_SetPropData(_in_ XCATHANDLE     cat_handle,_in_ XPROGHANDLE prog_handle,_in_ XCATALOG_PROP prop_num,_in_out_ XCDATA *pData)
{
	XSTATUS status = XSTATUS_ERROR;
		XULONG xtv_prog_id = 0;
	XUSHORT psc_prog_handle = XPROGHANDLE_ILLEGAL;

	XDEBUG_DEFINE_FUNC(PCDB_WRAP_CATALOG_SetPropData)

	XDEBUG_EAPIENTER_0(0u," PCDB_WRAP_CATALOG_SetPropData ");
	


	if(currentPcdbMode == PCDB_SYSTEM_MODE_LIVE)
	{
		status = PCATALOG_SetPropData(cat_handle,prog_handle,prop_num,(XDATA*)pData);
	}
	else
	if(currentPcdbMode == PCDB_SYSTEM_MODE_PVR)
	{
		status = XCATALOG_SetPropData(cat_handle,prog_handle,prop_num,pData);

		/* If the Event property is set to XTV, set it to PSCLite as well */
		if(status == XSTATUS_OK)
		{
			XCATALOG_GetPropNumber(cat_handle,prog_handle, E_XCATALOG_PROP_PROGRAM_ID, &xtv_prog_id);
			GetPSCProgHandlefromXTVProgID(xtv_prog_id,&psc_prog_handle);
			PCATALOG_SetPropData(f_psc_general_catalog_handle,psc_prog_handle,prop_num,(XDATA*)pData);
		}
	}

	XDEBUG_EXIT_POINT;
	XDEBUG_EAPIEXIT_1(0u," PCDB_WRAP_CATALOG_SetPropData : Return Status = %u",status);

	return status;
}


/*********************************************************************/
/* Function: PCDB_WRAP_CATALOG_SetPropString                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS PCDB_WRAP_CATALOG_SetPropString( _in_ XCATHANDLE     cat_handle,_in_ XPROGHANDLE prog_handle,_in_ XCATALOG_PROP  prop_num,_in_ XUCHAR *str)
{
	XSTATUS status = XSTATUS_ERROR;
		XULONG xtv_prog_id = 0;
	XUSHORT psc_prog_handle = XPROGHANDLE_ILLEGAL;

	XDEBUG_DEFINE_FUNC(PCDB_WRAP_CATALOG_SetPropString)

	XDEBUG_EAPIENTER_0(0u," PCDB_WRAP_CATALOG_SetPropString ");
	


	if(currentPcdbMode == PCDB_SYSTEM_MODE_LIVE)
	{
		status = PCATALOG_SetPropString(cat_handle,prog_handle,prop_num,str);
	}
	else
	if(currentPcdbMode == PCDB_SYSTEM_MODE_PVR)
	{
		status = XCATALOG_SetPropString(cat_handle,prog_handle,prop_num,str);

		/* If the Event property is set to XTV, set it to PSCLite as well */
		if(status == XSTATUS_OK)
		{
			XCATALOG_GetPropNumber(cat_handle,prog_handle, E_XCATALOG_PROP_PROGRAM_ID, &xtv_prog_id);
			GetPSCProgHandlefromXTVProgID(xtv_prog_id,&psc_prog_handle);
			PCATALOG_SetPropString(f_psc_general_catalog_handle,psc_prog_handle,prop_num,str);
		}
	}

	XDEBUG_EXIT_POINT;
	XDEBUG_EAPIEXIT_1(0u," PCDB_WRAP_CATALOG_SetPropString : Return Status = %u",status);

	return status;
}


/*********************************************************************/
/* Function: PCDB_WRAP_CATALOG_SetPropNumber                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS PCDB_WRAP_CATALOG_SetPropNumber(_in_ XCATHANDLE     cat_handle,_in_ XPROGHANDLE prog_handle,_in_ XCATALOG_PROP prop_num,_in_ XULONG val)
{
	XSTATUS status = XSTATUS_ERROR;
		XULONG xtv_prog_id = 0;
	XUSHORT psc_prog_handle = XPROGHANDLE_ILLEGAL;

	XDEBUG_DEFINE_FUNC(PCDB_WRAP_CATALOG_SetPropNumber)

	XDEBUG_EAPIENTER_0(0u," PCDB_WRAP_CATALOG_SetPropNumber ");
	


	if(currentPcdbMode == PCDB_SYSTEM_MODE_LIVE)
	{
		status = PCATALOG_SetPropNumber(cat_handle,prog_handle,prop_num,val);
	}
	else
	if(currentPcdbMode == PCDB_SYSTEM_MODE_PVR)
	{
		status = XCATALOG_SetPropNumber(cat_handle,prog_handle,prop_num,val);

		/* If the Event property is set to XTV, set it to PSCLite as well */
		if(status == XSTATUS_OK)
		{
			XCATALOG_GetPropNumber(cat_handle,prog_handle, E_XCATALOG_PROP_PROGRAM_ID, &xtv_prog_id);
			GetPSCProgHandlefromXTVProgID(xtv_prog_id,&psc_prog_handle);
			PCATALOG_SetPropNumber(f_psc_general_catalog_handle,psc_prog_handle,prop_num,val);
		}
	}

	XDEBUG_EXIT_POINT;
	XDEBUG_EAPIEXIT_1(0u," PCDB_WRAP_CATALOG_SetPropNumber : Return Status = %u",status);

	return status;
}


/*********************************************************************/
/* Function: PCDB_WRAP_CATALOG_SetPropBool                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS PCDB_WRAP_CATALOG_SetPropBool (_in_  XCATHANDLE cat_handle,_in_ XPROGHANDLE prog_handle,_in_  XCATALOG_PROP prop_num,_in_  XBOOL val)
{
	XSTATUS status = XSTATUS_ERROR;
		XULONG xtv_prog_id = 0;
	XUSHORT psc_prog_handle = XPROGHANDLE_ILLEGAL;

	XDEBUG_DEFINE_FUNC(PCDB_WRAP_CATALOG_SetPropBool)

	XDEBUG_EAPIENTER_0(0u," PCDB_WRAP_CATALOG_SetPropBool ");
	


	if(currentPcdbMode == PCDB_SYSTEM_MODE_LIVE)
	{
		status = PCATALOG_SetPropBool(cat_handle,prog_handle,prop_num,val);
	}
	else
	if(currentPcdbMode == PCDB_SYSTEM_MODE_PVR)
	{
		status = XCATALOG_SetPropBool(cat_handle,prog_handle,prop_num,val);

		/* If the Event property is set to XTV, set it to PSCLite as well */
		if(status == XSTATUS_OK)
		{
			XCATALOG_GetPropNumber(cat_handle,prog_handle, E_XCATALOG_PROP_PROGRAM_ID, &xtv_prog_id);
			GetPSCProgHandlefromXTVProgID(xtv_prog_id,&psc_prog_handle);
			PCATALOG_SetPropBool(f_psc_general_catalog_handle,psc_prog_handle,prop_num,val);
		}
	}

	XDEBUG_EXIT_POINT;
	XDEBUG_EAPIEXIT_1(0u," PCDB_WRAP_CATALOG_SetPropBool : Return Status = %u",status);

	return status;
}

/********************* XTV Prog ID List Operations ***********************/

static void GetPSCProgHandlefromXTVProgID(XULONG xtv_prog_id, XUSHORT* psc_prog_handle)
{
	XUSHORT list_index = 0;

	for(list_index=0;list_index<PCDB_NV_NUM_ALLOWED_BOOKINGS;list_index++)
	{
		if(f_xtv_prog_id_list[list_index] == xtv_prog_id)
		{
			*psc_prog_handle = list_index+1;
			break;
		}
	}
}

static void AddEventToXTVProgIDList(XUSHORT psc_prog_handle, XULONG xtv_prog_id)
{
	if(psc_prog_handle > 0 && psc_prog_handle <= PCDB_NV_NUM_ALLOWED_BOOKINGS)
	{
		f_xtv_prog_id_list[psc_prog_handle-1] = xtv_prog_id;
	}
}

static void DeleteEventFromXTVProgIDList(XUSHORT psc_prog_handle, XULONG xtv_prog_id)
{
	if(psc_prog_handle > 0 && psc_prog_handle <= PCDB_NV_NUM_ALLOWED_BOOKINGS)
	{
		f_xtv_prog_id_list[psc_prog_handle-1] = INVALID_PROGRAM_ID;
	}
}

static void InitialiseXTVProgIDList(void)
{
	XUSHORT list_index = 0;

	for(list_index=0;list_index<PCDB_NV_NUM_ALLOWED_BOOKINGS;list_index++)
	{
		f_xtv_prog_id_list[list_index] = INVALID_PROGRAM_ID;
	}
}
#endif

#endif
/************************************************************************************
* @End }
************************************************************************************/

