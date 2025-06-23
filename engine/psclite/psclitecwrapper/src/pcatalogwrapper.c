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
*  Project Name        :  PSCLITE                                           *
*  Task/Module Name    :  Booking module for Zapper Box                *
*  File Name           :  Pcatalogwrapper.c                                            *
*  Author              :  Pranay Jain                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  This Module provides the XTV functionality for zapper boxes.                *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. ClearCase for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.30.1.15  $$Author:   pranayJ  $$Date:   Aug 13 2009 14:26:02  $ *
*                                                                             *
******************************************************************************/

#include <string.h>

/* Core includes */
#include "type.h"
#include "device.h"

/* XTV specific headers */
#include "xtv1_037.h"
#include "xtvtypes.h"
#include "x37_ctlg.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apigui.h"
#include "apicagen.h"
#include "apiinit.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apinvram.h"
#include "apimodem.h"
#include "apievent.h"
#include "apirtc.h"
#include "apicaprv.h"

#include "memcfg.h"

/*PSC Lite specific headers*/
#include "psclite_nvram.h"
#include "pcatalog.h"
#include "pscadapterinterface.h"
#include "p37_ctlg.h"


XSTATUS XCATALOG_Open( _in_out_ XCATHANDLE *pCat_handle,_in_ const XUCHAR *cat_name)
{
	return PCATALOG_Open(pCat_handle,cat_name);
}

XSTATUS XCATALOG_FilterSortType(_in_ XCATHANDLE cat_handle, _in_ XFILTER_FUNC_TYPE filter_type,_in_ XSORT_FUNC_TYPE   sort_type)
{
	return PCATALOG_FilterSortType(cat_handle,filter_type,sort_type);
}

/*XSTATUS XCATALOG_AddItem(_in_ XCATHANDLE cat_handle, _out_ XPROGHANDLE* pProg_handle, _in_ XLOCATOR_EVENT* pEvent_ref, _in_ XTIME* pTime, _in_  XDURATION duration,_in_ XBOOKING_STRATEGY strategy,PURCHASE_INFO *purchaseInf)
{
	return PCATALOG_AddItem(cat_handle,pProg_handle,pEvent_ref,pTime,duration,strategy,purchaseInf);	
}*/

XSTATUS XCATALOG_Close ( _in_ XCATHANDLE cat_handle)
{
	return PCATALOG_Close (cat_handle);
}

XSTATUS XCATALOG_Lock ( _in_ XCATHANDLE cat_handle)
{
	return PCATALOG_Lock (cat_handle);
}

XSTATUS XCATALOG_DeleteAll (_in_ XCATHANDLE cat_handle)
{
	return PCATALOG_DeleteAll (cat_handle);
}

XSTATUS XCATALOG_GetNumItems( _in_  XCATHANDLE cat_handle,_out_ XULONG     *pNumEntries )
{
	return PCATALOG_GetNumItems(cat_handle,pNumEntries );
}

XSTATUS XCATALOG_FindFirstType (_in_  XCATHANDLE       cat_handle,_in_  XSORT_FUNC_TYPE sort_type,_out_ XPROGHANDLE   *pProg_handle )
{
	return PCATALOG_FindFirstType(cat_handle,sort_type,pProg_handle);
}

XSTATUS XCATALOG_FindNextType (_in_  XCATHANDLE cat_handle,_in_  XSORT_FUNC_TYPE sort_type,_in_  XPROGHANDLE   prog_old,_out_ XPROGHANDLE   *pProg_new)
{
	return PCATALOG_FindNextType(cat_handle,sort_type,prog_old,pProg_new); 
}

XSTATUS XCATALOG_FindPrevType (XCATHANDLE cat_handle,XSORT_FUNC_TYPE sort_type,XPROGHANDLE prog_old,XPROGHANDLE *pProg_new /* \XRPC OUT */ )
{
	return PCATALOG_FindPrevType(cat_handle,sort_type,prog_old,pProg_new);
}

XSTATUS XCATALOG_FindById ( _in_  XCATHANDLE     cat_handle,_out_ XPROGHANDLE *pProg_handle,_in_  XPROGRAM_ID    id)
{
	return PCATALOG_FindById(cat_handle,pProg_handle,id);
}

XSTATUS XCATALOG_FindByRef (_in_  XCATHANDLE cat_handle,_out_ XPROGHANDLE *pProg_handle,_in_  XLOCATOR_EVENT *pEvent_ref,_in_  XTIME *pTime)
{
	return PCATALOG_FindByRef(cat_handle,pProg_handle,pEvent_ref,pTime);
}

XSTATUS XCATALOG_FindByRefAll(_in_  XCATHANDLE cat_handle,_in_  XLOCATOR_EVENT *pEvent_ref,_in_  XTIME *pTime,_out_ int *pNum_items_found,_out_ XPROGHANDLE *pProg_handle)
{
	return PCATALOG_FindByRefAll(cat_handle,pEvent_ref,pTime,pNum_items_found,pProg_handle);
}

XSTATUS XCATALOG_FinishProcess (_in_ XCATHANDLE     cat_handle,_in_ XPROGHANDLE prog_handle,_in_ XBOOL do_commit)
{
	return PCATALOG_FinishProcess(cat_handle,prog_handle,do_commit);
}

XSTATUS XCATALOG_CommitDeleteItem(_in_ XCATHANDLE     cat_handle,_in_ XPROGHANDLE prog_handle)
{
	return PCATALOG_CommitDeleteItem(cat_handle,prog_handle);
}

XSTATUS XCATALOG_GetItem( _in_  XCATHANDLE cat_handle,_out_ XPROGHANDLE *pProg_handle, _in_  XULONG item_index)
{
	return PCATALOG_GetItem(cat_handle,pProg_handle,item_index);
}

XSTATUS XCATALOG_GetIndex( _in_  XCATHANDLE cat_handle,_in_  XPROGHANDLE prog_handle,_out_ XULONG *pIndex)
{
	return PCATALOG_GetIndex(cat_handle,prog_handle,pIndex);
}

XSTATUS XCATALOG_SetPropData(_in_ XCATHANDLE     cat_handle,_in_ XPROGHANDLE prog_handle,_in_ XCATALOG_PROP prop_num,_in_out_ XCDATA *pData)
{
	   return PCATALOG_SetPropData(cat_handle,prog_handle,prop_num,(XDATA *)pData);
         /* return 0; */
}

XSTATUS XCATALOG_SetPropString( _in_ XCATHANDLE     cat_handle,_in_ XPROGHANDLE prog_handle,_in_ XCATALOG_PROP  prop_num,_in_ XUCHAR *str)
{
	return PCATALOG_SetPropString(cat_handle,prog_handle,prop_num,str);
}

XSTATUS XCATALOG_SetPropNumber(_in_ XCATHANDLE     cat_handle,_in_ XPROGHANDLE prog_handle,_in_ XCATALOG_PROP prop_num,_in_ XULONG val)
{
	return PCATALOG_SetPropNumber(cat_handle,prog_handle,prop_num,val);
}

XSTATUS XCATALOG_SetPropBool (_in_  XCATHANDLE cat_handle,_in_ XPROGHANDLE prog_handle,_in_  XCATALOG_PROP prop_num,_in_  XBOOL val)
{
	return PCATALOG_SetPropBool(cat_handle,prog_handle,prop_num,val);
}

XSTATUS XCATALOG_GetPropData(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _in_  XCATALOG_PROP prop_num,
            _in_out_ XDATA          *pData)
{
	return PCATALOG_GetPropData(cat_handle,prog_handle,prop_num,pData);
}

XSTATUS XCATALOG_GetPropString(
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle,
            _in_ XCATALOG_PROP prop_num,
            _out_ XUCHAR         *str  )
{
	return PCATALOG_GetPropString(cat_handle,prog_handle,prop_num,str);
}

XSTATUS XCATALOG_GetPropNumber(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _in_  XCATALOG_PROP prop_num,
            _out_ XULONG         *pVal)
{
	return PCATALOG_GetPropNumber(cat_handle,prog_handle,prop_num,pVal);
}

XSTATUS XCATALOG_GetPropBool (
		_in_  XCATHANDLE     cat_handle,
		_in_  XPROGHANDLE prog_handle,
		_in_  XCATALOG_PROP prop_num,
		_out_ XBOOL          *pVal)
{
	return PCATALOG_GetPropBool(cat_handle,prog_handle,prop_num,pVal);
}


XSTATUS XCATALOG_Unlock(_in_ XCATHANDLE cat_handle)
{
	return PCATALOG_Unlock(cat_handle);
}

XSTATUS XCATALOG_SetClient(_in_ XCATHANDLE catHandle, _in_ XCLIENT_ID clientId)
{
	return PCATALOG_SetClient(catHandle,clientId);
}


XSTATUS XCATALOG_GetClient(_in_ XCATHANDLE catHandle ,_out_ XCLIENT_ID *pClientId)
{
	return PCATALOG_GetClient(catHandle,pClientId);
}


XSTATUS XCATALOG_AddManualItem (_in_  XCATHANDLE        cat_handle,_out_ XPROGHANDLE    *pProg_handle ,_in_  XLOCATOR_EVENT    *pEvent_ref ,_in_  XTIME *pTime ,_in_  XDURATION duration,_in_  XBOOKING_STRATEGY strategy,_in_  XRECORD_MAN_FREQUENCY Frequency)
{
	return PCATALOG_AddManualItem (cat_handle,pProg_handle,pEvent_ref,pTime,duration,strategy,Frequency);
}


XSTATUS XCATALOG_AddItemFromRB (_in_ XCATHANDLE cat_handle,_in_ XPROGHANDLE prog_handle,	_out_ XPROGHANDLE *pNew_prog_handle)
{
	return PCATALOG_AddItemFromRB (cat_handle,prog_handle,pNew_prog_handle);
}


XSTATUS XCATALOG_AddIpProgramItem (_in_  XCATHANDLE			cat_handle,_out_ XPROGHANDLE		*pProg_handle,_in_  XLOCATOR_IP_PROGRAM    *pIp_program,_in_  XIP_PROGRAM_BOOKING_PARAMS *pBooking_params )
{
	return PCATALOG_AddIpProgramItem(cat_handle,pProg_handle,pIp_program,pBooking_params);
}


XSTATUS XCATALOG_StartProcess ( _in_ XCATHANDLE     cat_handle,_in_ XPROGHANDLE prog_handle)
{
	return PCATALOG_StartProcess(cat_handle,prog_handle);
}

XSTATUS XCATALOG_FinishProcessAll (_in_ XCATHANDLE cat_handle, _in_ XBOOL do_commit)
{
	return PCATALOG_FinishProcessAll (cat_handle,do_commit);
}

XSTATUS XCATALOG_FreeProgramHandle (_in_ XCATHANDLE     cat_handle,_in_ XPROGHANDLE prog_handle )
{
	return PCATALOG_FreeProgramHandle (cat_handle,prog_handle);
}

XSTATUS XCATALOG_SetFilterData ( _in_ XCATHANDLE cat_handle,_in_ XULONG data)
{
	return PCATALOG_SetFilterData(cat_handle,data);
}

XSTATUS XCATALOG_GetFilterData ( _in_  XCATHANDLE  cat_handle,_out_ XULONG *pData)
{
	return PCATALOG_GetFilterData(cat_handle,pData);
}

XSTATUS XCATALOG_VIEW_AddFilterParamString( _in_ XCATHANDLE cat_handle,_in_ XCATALOG_FILTER_PARAM filter_param,_in_ const XUCHAR*  filter_param_str ,_in_ XBOOL is_last)
{
	return PCATALOG_VIEW_AddFilterParamString(cat_handle,filter_param,filter_param_str,is_last);
}

XSTATUS XCATALOG_VIEW_AddFilterParamUlong(	_in_ XCATHANDLE cat_handle,_in_ XCATALOG_FILTER_PARAM filter_param,_in_ XULONG  filter_param_ulong,_in_ XBOOL is_last)
{
	return PCATALOG_VIEW_AddFilterParamUlong(cat_handle,filter_param,filter_param_ulong,is_last);
}


XSTATUS XCATALOG_VIEW_AddFilterParamBool(	_in_ XCATHANDLE cat_handle,_in_ XCATALOG_FILTER_PARAM filter_param,_in_ XBOOL filter_param_bool,_in_ XBOOL is_last)
{
	return PCATALOG_VIEW_AddFilterParamBool(cat_handle,filter_param,filter_param_bool,is_last);
}

XSTATUS XCATALOG_VIEW_RemoveFilterParam(_in_ XCATHANDLE cat_handle,_in_ XCATALOG_FILTER_PARAM filter_param,_in_ XBOOL is_last)
{
	return PCATALOG_VIEW_RemoveFilterParam(cat_handle,filter_param,is_last);
}

XSTATUS XCATALOG_FindByIpProgramLoc(_in_  XCATHANDLE		cat_handle,_in_  XLOCATOR_IP_PROGRAM	*pIp_program,_out_ int				*pNum_items_found,_out_ XPROGHANDLE		*pProg_handle)
{
	return PCATALOG_FindByIpProgramLoc(cat_handle,pIp_program,pNum_items_found,pProg_handle);
}


XSTATUS XCATALOG_FindByPropSubstring(_in_ XCATHANDLE		cat_handle,
	_out_ XPROGHANDLE	*pProg_handle,
	 _in_ XCATALOG_PROP	prop_num,
	_in_ XUCHAR			*pSub_string,
	 _in_ XPROGHANDLE	prev_prog_handle,
	 _in_ XCATALOG_SUBSTRING_SEARCH_FLAGS	flags)
{
	return PCATALOG_FindByPropSubstring(cat_handle,pProg_handle,prop_num,pSub_string,prev_prog_handle,flags);
}

XSTATUS XCATALOG_FindByPropMatchString(_in_ XCATHANDLE		cat_handle,
	_out_ XPROGHANDLE	*pProg_handle,
	_out_ XCATALOG_STRING_SEARCH_RESULT *match ,
	_in_ XCATALOG_PROP	prop_num,
	_in_ XUCHAR			*pMatch_string,
	 _in_ XPROGHANDLE	prev_prog_handle,
	 _in_ XCATALOG_SUBSTRING_SEARCH_FLAGS	flags)
{
	return PCATALOG_FindByPropMatchString(cat_handle,pProg_handle,match,prop_num,pMatch_string,prev_prog_handle,flags);
}

XSTATUS XCATALOG_FindRecordingByDest(
        _in_  XCATHANDLE     cat_handle,
        _in_  XLOCATOR 		 *pDest,
        _out_ int            *pNum_items_found,
        _out_ XPROGHANDLE    *pProg_handle)
{
	return PCATALOG_FindRecordingByDest(cat_handle,pDest,pNum_items_found,pProg_handle);
}


XSTATUS XCATALOG_GetPropertyInfo (
            _in_  XCATHANDLE             cat_handle,
			_in_ XCATALOG_PROP prop_num,
			_out_ XUSHORT *pNum_items,
			_out_ XPROP_TYPE *pProp_type)
{
	return PCATALOG_GetPropertyInfo(cat_handle,prop_num,pNum_items,pProp_type);
}

XSTATUS XCATALOG_FindByFileNameAll (
            _in_  XCATHANDLE     cat_handle,
            _in_  XUCHAR*        pFileName,
            _out_ XULONG         *pNum_items_found,
            _out_ XPROGHANDLE    *pProg_handle)
{
    return PCATALOG_FindByFileNameAll(cat_handle, pFileName, pNum_items_found, pProg_handle);
}

XSTATUS XCATALOG_SetPropChar(_in_ XCATHANDLE     cat_handle,
									 _in_ XPROGHANDLE prog_handle,
									 _in_ XCATALOG_PROP prop_num,
									 _in_ XUCHAR         val)
{
	return PCATALOG_SetPropChar(cat_handle,prog_handle,prop_num,val);
}


XSTATUS XCATALOG_SetPropShort(_in_ XCATHANDLE     cat_handle,
									  _in_ XPROGHANDLE prog_handle,
									  _in_ XCATALOG_PROP prop_num,
									  _in_ XUSHORT         val)
{
	return PCATALOG_SetPropShort(cat_handle,prog_handle,prop_num,val);
}

XSTATUS XCATALOG_SetPropLong(_in_ XCATHANDLE     cat_handle,
									  _in_ XPROGHANDLE prog_handle,
									  _in_ XCATALOG_PROP prop_num,
									  _in_ XULONG         val)
{
	return PCATALOG_SetPropLong(cat_handle,prog_handle,prop_num,val);
}


XSTATUS XCATALOG_SetPropXI64(_in_ XCATHANDLE     cat_handle,
									 _in_ XPROGHANDLE prog_handle,
									 _in_ XCATALOG_PROP  prop_num,
									 _in_ XI64* pVal)
{
	return PCATALOG_SetPropXI64(cat_handle,prog_handle,prop_num,pVal);
}

XSTATUS XCATALOG_GetPropChar(_in_  XCATHANDLE     cat_handle,
									 _in_  XPROGHANDLE prog_handle,
									 _in_  XCATALOG_PROP prop_num,
									 _out_ XUCHAR         *pVal)
{
	return PCATALOG_GetPropChar(cat_handle,prog_handle,prop_num,pVal);
}


XSTATUS XCATALOG_GetPropShort(_in_  XCATHANDLE     cat_handle,
									  _in_  XPROGHANDLE prog_handle,
									  _in_  XCATALOG_PROP prop_num,
									  _out_ XUSHORT         *pVal)
{
	return PCATALOG_GetPropShort(cat_handle,prog_handle,prop_num,pVal);
}

XSTATUS XCATALOG_GetPropLong(_in_  XCATHANDLE		cat_handle,
									  _in_  XPROGHANDLE		prog_handle,
									  _in_  XCATALOG_PROP	prop_num,
									  _out_ XULONG			*pVal)
{
	return PCATALOG_GetPropLong(cat_handle,prog_handle,prop_num,pVal);
}


XSTATUS XCATALOG_GetPropXI64 (_in_ XCATHANDLE cat_handle,
									  _in_ XPROGHANDLE prog_handle,
									  _in_ XCATALOG_PROP prop_num,
									  _out_ XI64 *pVal)
{
	return PCATALOG_GetPropXI64(cat_handle,prog_handle,prop_num,pVal);
}

XSTATUS XCATALOG_IsPropInitialized(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _in_  XCATALOG_PROP prop_num,
            _out_ XBOOL          *pVal)
{
	return PCATALOG_IsPropInitialized(cat_handle,prog_handle,prop_num,pVal);
}


XSTATUS XCATALOG_CopyProperties(XCATHANDLE cat_handle,
										XPROGHANDLE from_prog_handle,
										XPROGHANDLE to_prog_handle,
										XCATALOG_COPY_PROP_OPTIONS options)
{
	return PCATALOG_CopyProperties(cat_handle,from_prog_handle,to_prog_handle,options);
}

XSTATUS XCATALOG_RegisterConfirmDeletion(_in_ XCATALOG_CONFIRM_DELETION_FUNCTION  callback,  _in_ const XUCHAR * cb_name  , _out_ DELETE_CONFIRMATION_CB_HANDLE * cb_handle)
{
	return PCATALOG_RegisterConfirmDeletion(callback,cb_name,cb_handle);
}

XSTATUS XCATALOG_UnregisterConfirmDeletion(_in_ DELETE_CONFIRMATION_CB_HANDLE cb_handle)
{
	return PCATALOG_UnregisterConfirmDeletion(cb_handle);
}

XSTATUS XCATALOG_ContinueDeletion(_in_ XCATHANDLE  cat_handle,
							              _in_ XPROGHANDLE prog_handle)
{
	return PCATALOG_ContinueDeletion(cat_handle,prog_handle);
}

XSTATUS XCATALOG_GetProgramSizeInPercentage (
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _out_ XUCHAR         *pSize)
{
	return PCATALOG_GetProgramSizeInPercentage(cat_handle,prog_handle,pSize);
}

XSTATUS XCATALOG_GetProgramSize (_in_  XCATHANDLE     cat_handle,
                                        _in_  XPROGHANDLE prog_handle,
                                        _out_ XULONG         *pSize)
{
	return PCATALOG_GetProgramSize (cat_handle,prog_handle,pSize);
}

XSTATUS XCATALOG_GetRealDuration(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _out_ XDURATION      *pReal_duration)
{
	return PCATALOG_GetRealDuration(cat_handle,prog_handle,pReal_duration);
}

XSTATUS XCATALOG_GetNumSamePPVItems (
					_in_ 	XCATHANDLE cat_handle,
 					_in_ 	XPROGHANDLE prog_handle,
					_out_ 	XULONG *pNum_items)
{
	return PCATALOG_GetNumSamePPVItems(cat_handle,prog_handle,pNum_items);
}


XSTATUS XCATALOG_SetMultiEventPPV (XCATHANDLE cat_handle _in_,
										   XPROGHANDLE prog_handle _in_,
										   XDURATION corrected_grace_period _in_)
{
	return PCATALOG_SetMultiEventPPV(cat_handle,prog_handle,corrected_grace_period);
}

XSTATUS XCATALOG_GetGuardTimeState (
					_in_ XCATHANDLE cat_handle,
					_in_ XPROGHANDLE prog_handle,
					_out_ XCATALOG_GUARD_TIME *pProgram_guard_time)
{
	return PCATALOG_GetGuardTimeState(cat_handle,prog_handle,pProgram_guard_time);
}


XSTATUS XCATALOG_GetSubtotalSizeinKB (
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle,
            _out_ XULONG        *pAggregate_capacity)
{
	return PCATALOG_GetSubtotalSizeinKB(cat_handle,prog_handle,pAggregate_capacity);
}


XSTATUS XCATALOG_ApproxedFreeDisk (
            _in_  XCATHANDLE cat_handle,
            _in_  XBOOL      addDeleted,
            _in_  XBOOL      removeBooked,
            _out_ XULONG     *pSize)
{
	return PCATALOG_ApproxedFreeDisk(cat_handle,addDeleted,removeBooked,pSize);
}


XSTATUS XCATALOG_GetLastCopyIndex (
                _in_  XCATHANDLE cat_handle,
                _out_ XUCHAR     *pLastIndex)
{
	return PCATALOG_GetLastCopyIndex(cat_handle,pLastIndex);
}


XSTATUS XCATALOG_CreateTestRecordings(XCATHANDLE cat_handle,
                                              XUCHAR *event_prefix ,
                                              XUCHAR *file_prefix  ,
                                              XULONG *num_records  ,
                                              XULONG *recording_size,
                                              XULONG quota_type,
                                              XULONG file_type,
                                              XEVENT_STATUS event_status)
{
	return PCATALOG_CreateTestRecordings(cat_handle,event_prefix,file_prefix,num_records,recording_size,quota_type,file_type,event_status);
}


XSTATUS XCATALOG_SkipPointGetNum(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _out_ XULONG         *pNumPoints)
{
	return PCATALOG_SkipPointGetNum(cat_handle,prog_handle,pNumPoints);
}


XSTATUS XCATALOG_SkipPointGet(
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle,
            _in_ XULONG         item_index,
            _out_ XDURATION     *pDuration )
{
	return PCATALOG_SkipPointGet(cat_handle,prog_handle,item_index,pDuration);
}


XSTATUS XCATALOG_SkipPointRemove(_in_ XCATHANDLE     cat_handle,
                                        _in_ XPROGHANDLE prog_handle,
                                        _in_ XULONG         item_index)
{
	return PCATALOG_SkipPointRemove(cat_handle,prog_handle,item_index);
}

XSTATUS XCATALOG_SkipPointAdd(
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle,
            _in_ XDURATION      current)
{
	return PCATALOG_SkipPointAdd(cat_handle,prog_handle,current);
}


XSTATUS XCATALOG_SkipPointGetNext(
        _in_ XCATHANDLE      cat_handle,
        _in_  XPROGHANDLE prog_handle,
        _in_  XDURATION      current,
        _out_ XDURATION      *pOffset ,
        _out_ XLONG          *pPoint_index )
{
	return PCATALOG_SkipPointGetNext(cat_handle,prog_handle,current,pOffset,pPoint_index);
}


XSTATUS XCATALOG_SkipPointGetPrevious(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _in_  XDURATION      current,
            _out_ XDURATION      *pOffset,
            _out_ XLONG          *pPoint_index)
{
	return PCATALOG_SkipPointGetPrevious(cat_handle,prog_handle,current,pOffset,pPoint_index);
}

XSTATUS XCATALOG_IsCACompatible(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _out_ XBOOL          *is_compatible )
{
	return PCATALOG_IsCACompatible(cat_handle,prog_handle,is_compatible);
}

XSTATUS XCATALOG_FindAllTranscodeBookings(
                  _in_  XCATHANDLE  cat_handle,
                  _in_  XPROGHANDLE prog_handle,
                  _out_ int         *pNum_items_found,
                  _out_ XPROGHANDLE *pProg_handle)
{
    return PCATALOG_FindAllTranscodeBookings(cat_handle, prog_handle,
            pNum_items_found, pProg_handle);
}

