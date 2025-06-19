/*****************************************************************************
*  Copyright (c) 2004-2005  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  EPGServices
*  Task/Module Name    :  EPGServices
*  File Name           :  CatalogCWrapper.cpp
*  Author              :  ibriskma
*  Originated          :  2005/02/21 15:46:58 GMT
*
******************************************************************************/

extern "C"
{
  /*#include "XtvTypes.h"
  #include "X37_Prop.h"*/
  #include "xt_t048.h"
  #include "xtv1_037.h"
  #include "debuglog.h"
}

#define XBOOL2bool(param) (param == XTRUE ? true : false)

#include "ndsos.hpp"
/*#include "CatalogEngine.hpp"*/

//this flag gives flexibility in decision to hide NOT_SUPPORTED call status or returns real status
bool returnRealResult = false;

PUBFUNC XSTATUS XCATALOG_AddItem(_in_ XCATHANDLE cat_handle, _out_ XPROGHANDLE* pProg_handle, _in_ XLOCATOR_EVENT* pEvent_ref, _in_ XTIME* pTime, _in_  XDURATION duration,_in_ XBOOKING_STRATEGY strategy)
{
#if 0
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tCatalogEngine::Instance()->AddItem(cat_handle, pProg_handle,pEvent_ref,pTime,duration,strategy);
 #endif
  return XSTATUS_OK;
}

PUBFUNC XSTATUS XCATALOG_AddItemFromRB(_in_ XCATHANDLE cat_handle,_in_ XPROGHANDLE prog_handle, _out_ XPROGHANDLE *pNew_prog_handle)
{
#if 0
  UNUSED_ARG(cat_handle);
  UNUSED_ARG(prog_handle);
  UNUSED_ARG(pNew_prog_handle)
  
  #endif
  return XSTATUS_ERROR;
}

PUBFUNC XSTATUS XCATALOG_AddManualItem(_in_ XCATHANDLE cat_handle, _out_ XPROGHANDLE* pProg_handle,_in_  XLOCATOR_EVENT    *pEvent_ref,_in_  XTIME* pTime,_in_  XDURATION  duration,_in_  XBOOKING_STRATEGY strategy,_in_  XRECORD_MAN_FREQUENCY Frequency)
{
#if 0 
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tCatalogEngine::Instance()->AddManualItem(cat_handle, pProg_handle,pEvent_ref,pTime,duration,strategy,Frequency);
  #endif
    return XSTATUS_OK;
}

PUBFUNC XSTATUS XCATALOG_ApproxedFreeDisk(_in_ XCATHANDLE cat_handle,_in_ XBOOL addDeleted,_in_ XBOOL removeBooked,_out_ XULONG *pSize)
{
#if 0
  UNUSED_ARG(cat_handle);
  UNUSED_ARG(addDeleted);
  UNUSED_ARG(removeBooked);
  UNUSED_ARG(pSize);

  #endif
  return XSTATUS_ERROR;
}

PUBFUNC XSTATUS XCATALOG_Close(_in_ XCATHANDLE cat_handle)
{
#if 0
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tCatalogEngine::Instance()->Close(cat_handle);
  #endif
    return XSTATUS_OK;
}

PUBFUNC XSTATUS XCATALOG_CopyProperties(XCATHANDLE cat_handle,XPROGHANDLE from_prog_handle,XPROGHANDLE to_prog_handle,XCATALOG_COPY_PROP_OPTIONS options)
{
#if 0
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tCatalogEngine::Instance()->CopyProperties(cat_handle, from_prog_handle, to_prog_handle,options);
  #endif
    return XSTATUS_OK;
}

PUBFUNC XSTATUS XCATALOG_CommitDeleteItem(_in_ XCATHANDLE cat_handle,_in_  XPROGHANDLE prog_handle)
{
#if 0
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tCatalogEngine::Instance()->CommitDeleteItem(cat_handle, prog_handle);
  #endif
    return XSTATUS_OK;
}

PUBFUNC XSTATUS XCATALOG_CreateTestRecordings(XCATHANDLE cat_handle,
                                              XUCHAR *event_prefix,
                                              XUCHAR *file_prefix, 
                                              XULONG *num_records,
                                              XULONG *recording_size,
                                              XULONG quota_type,
                                              XULONG file_type,
                                              XEVENT_STATUS event_status)
{
#if 0 
  UNUSED_ARG(cat_handle);
  UNUSED_ARG(event_prefix);
  UNUSED_ARG(file_prefix);
  UNUSED_ARG(num_records);
  UNUSED_ARG(recording_size);
  UNUSED_ARG(quota_type);
  UNUSED_ARG(file_type);
  UNUSED_ARG(event_status);
  #endif
  return XSTATUS_ERROR;
}

PUBFUNC XSTATUS XCATALOG_DeleteAll(_in_ XCATHANDLE cat_handle)
{
/*  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tCatalogEngine::Instance()->DeleteAll(cat_handle);*/
    return XSTATUS_OK;
}

PUBFUNC XSTATUS XCATALOG_FilterSortType(_in_ XCATHANDLE cat_handle, _in_ XFILTER_FUNC_TYPE filter_type, _in_ XSORT_FUNC_TYPE  sort_type)
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tCatalogEngine::Instance()->FilterSortType(cat_handle, filter_type, sort_type);*/
    return XSTATUS_OK;
}

PUBFUNC XSTATUS XCATALOG_FindById(_in_ XCATHANDLE cat_handle, _out_ XPROGHANDLE* pProg_handle, _in_ XPROGRAM_ID id)
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tCatalogEngine::Instance()->FindById(cat_handle, pProg_handle, id);
  */
    return XSTATUS_OK;
}

PUBFUNC XSTATUS XCATALOG_FindByPropSubstring(_in_ XCATHANDLE cat_handle, _out_ XPROGHANDLE* pProg_handle,_in_ XCATALOG_PROP prop_num,_in_ XUCHAR* sub_string, _in_ XPROGHANDLE prev_prog_handle,_in_ XCATALOG_SUBSTRING_SEARCH_FLAGS flags)
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tCatalogEngine::Instance()->FindByPropSubstring(cat_handle, pProg_handle, prop_num, (const char*)sub_string, prev_prog_handle, flags);*/
    return XSTATUS_OK;
}

PUBFUNC XSTATUS XCATALOG_FindByRef(_in_ XCATHANDLE cat_handle, _out_ XPROGHANDLE* pProg_handle,_in_  XLOCATOR_EVENT* pEvent_ref,_in_  XTIME* pTime)
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tCatalogEngine::Instance()->FindByRef(cat_handle, pProg_handle, pEvent_ref, pTime);
  */
    return XSTATUS_OK;
}

PUBFUNC XSTATUS XCATALOG_FindByRefAll(_in_  XCATHANDLE      cat_handle,
                                      _in_  XLOCATOR_EVENT* pEvent_ref,
                                      _in_  XTIME*          pTime,
                                      _out_ int*            pNum_items_found,
                                      _out_ XPROGHANDLE*    pProg_handle)
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tCatalogEngine::Instance()->FindByRefAll(cat_handle, pEvent_ref, pTime, pNum_items_found, pProg_handle);*/
    return XSTATUS_OK;
}

PUBFUNC XSTATUS XCATALOG_FindFirstType(_in_ XCATHANDLE cat_handle, _in_ XSORT_FUNC_TYPE sort_type, _out_ XPROGHANDLE* pProg_handle)
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tCatalogEngine::Instance()->FindFirstType(cat_handle, sort_type, pProg_handle);*/
    return XSTATUS_OK;
}

PUBFUNC XSTATUS XCATALOG_FindNextType(_in_ XCATHANDLE cat_handle, _in_ XSORT_FUNC_TYPE sort_type, _in_  XPROGHANDLE prog_old, _out_ XPROGHANDLE* pProg_new)
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tCatalogEngine::Instance()->FindNextType(cat_handle, sort_type, prog_old, pProg_new);*/
    return XSTATUS_OK;
}

PUBFUNC XSTATUS XCATALOG_FindPrevType (XCATHANDLE cat_handle, XSORT_FUNC_TYPE sort_type, XPROGHANDLE prog_old, XPROGHANDLE *pProg_new)
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tCatalogEngine::Instance()->FindPrevType(cat_handle, sort_type, prog_old, pProg_new);*/
    return XSTATUS_OK;
}

PUBFUNC XSTATUS XCATALOG_FinishProcess(_in_ XCATHANDLE cat_handle, _in_  XPROGHANDLE prog_handle, _in_ XBOOL do_commit)
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tCatalogEngine::Instance()->FinishProcess(cat_handle, prog_handle, XBOOL2bool(do_commit));
  */
    return XSTATUS_OK;
}

PUBFUNC XSTATUS XCATALOG_FinishProcessAll (_in_ XCATHANDLE cat_handle, _in_  XBOOL do_commit)
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tCatalogEngine::Instance()->FinishProcessAll(cat_handle, XBOOL2bool(do_commit));*/
    return XSTATUS_OK;
}

PUBFUNC XSTATUS XCATALOG_FreeProgramHandle(  _in_ XCATHANDLE cat_handle, _in_  XPROGHANDLE prog_handle)
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tCatalogEngine::Instance()->FreeProgramHandle(cat_handle, prog_handle);*/
    return XSTATUS_OK;
}

PUBFUNC XSTATUS XCATALOG_GetClient(_in_ XCATHANDLE cat_handle, _out_ XCLIENT_ID *pClientId)
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tCatalogEngine::Instance()->GetClient(cat_handle, pClientId);*/
    return XSTATUS_OK;
}

PUBFUNC XSTATUS XCATALOG_GetFilterData(_in_ XCATHANDLE cat_handle, _out_ XULONG* pData)
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tCatalogEngine::Instance()->GetFilterData(cat_handle, pData);
  */
    return XSTATUS_OK;
}

PUBFUNC XSTATUS XCATALOG_GetGuardTimeState ( _in_ XCATHANDLE cat_handle,_in_   XPROGHANDLE prog_handle,_out_ XCATALOG_GUARD_TIME* pProgram_guard_time)
{
/*
  UNUSED_ARG(cat_handle);
  UNUSED_ARG(prog_handle);
  UNUSED_ARG(pProgram_guard_time);*/
  return XSTATUS_ERROR;
}

PUBFUNC XSTATUS XCATALOG_GetIndex(_in_ XCATHANDLE cat_handle, _in_  XPROGHANDLE  prog_handle, _out_ XULONG* pIndex)
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tCatalogEngine::Instance()->GetIndex(cat_handle, prog_handle, pIndex);*/
    return XSTATUS_OK;
}

PUBFUNC XSTATUS XCATALOG_GetItem(_in_ XCATHANDLE cat_handle, _out_ XPROGHANDLE* pProg_handle, _in_  XULONG index)
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tCatalogEngine::Instance()->GetItem(cat_handle, pProg_handle, index);*/
    return XSTATUS_OK;
}

PUBFUNC XSTATUS XCATALOG_GetLastCopyIndex ( _in_  XCATHANDLE cat_handle,_out_ XUCHAR* pLastIndex )
{
/*
  UNUSED_ARG(cat_handle);
  UNUSED_ARG(pLastIndex);*/
  
  return XSTATUS_ERROR;
}

PUBFUNC XSTATUS XCATALOG_GetNumItems(_in_ XCATHANDLE cat_handle, _out_ XULONG* pNumEntries)
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tCatalogEngine::Instance()->GetNumItems(cat_handle, pNumEntries);*/
    return XSTATUS_OK;
}

PUBFUNC XSTATUS XCATALOG_GetNumSamePPVItems(_in_ XCATHANDLE cat_handle,_in_    XPROGHANDLE prog_handle,_out_  XULONG* pNum_items)
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tCatalogEngine::Instance()->GetNumSamePPVItems(cat_handle, prog_handle, pNum_items);*/
    return XSTATUS_OK;
}

PUBFUNC XSTATUS XCATALOG_GetProgramSize(    _in_ XCATHANDLE cat_handle,_in_   XPROGHANDLE prog_handle,_out_ XULONG* pSize)
{
/*
  UNUSED_ARG(cat_handle);
  UNUSED_ARG(prog_handle);
  UNUSED_ARG(pSize);*/
  return XSTATUS_ERROR;
}

PUBFUNC XSTATUS XCATALOG_GetProgramSizeInPercentage(_in_  XCATHANDLE cat_handle,_in_  XPROGHANDLE prog_handle,XUCHAR* pSize)
{
/*
  UNUSED_ARG(cat_handle);
  UNUSED_ARG(prog_handle);
  UNUSED_ARG(pSize);*/
  return XSTATUS_ERROR;
}

PUBFUNC XSTATUS XCATALOG_GetPropertyInfo (_in_  XCATHANDLE  cat_handle,
                                          _in_ XCATALOG_PROP prop_num,
                                          _out_ XUSHORT *pNum_items,
                                          _out_ XPROP_TYPE *pProp_type)
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tCatalogEngine::Instance()->GetPropertyInfo(cat_handle,prop_num, pNum_items, pProp_type);*/
   return XSTATUS_OK;
}

PUBFUNC XSTATUS XCATALOG_GetPropBool(_in_ XCATHANDLE cat_handle, _in_  XPROGHANDLE prog_handle,_in_  XCATALOG_PROP prop_num,_out_ XBOOL* pVal)
{  
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  XSTATUS result = XSTATUS_OK;
  result=tCatalogEngine::Instance()->GetPropBool(cat_handle, prog_handle, prop_num, pVal);
  return (returnRealResult || result!=XCATALOG_WARN_NOT_SUPPORTED) ? result : XSTATUS_OK;
  */
  return XSTATUS_OK;
}

PUBFUNC XSTATUS XCATALOG_GetPropData(_in_ XCATHANDLE cat_handle, _in_  XPROGHANDLE prog_handle,_in_  XCATALOG_PROP prop_num,_out_ XDATA* pData)
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  XSTATUS result = XSTATUS_OK;
  result=tCatalogEngine::Instance()->GetPropData(cat_handle, prog_handle, prop_num, pData->data, &(pData->length));
  return (returnRealResult || result!=XCATALOG_WARN_NOT_SUPPORTED) ? result : XSTATUS_OK;*/
  return XSTATUS_OK;
}

PUBFUNC XSTATUS XCATALOG_GetPropNumber(_in_ XCATHANDLE cat_handle, _in_  XPROGHANDLE prog_handle,_in_  XCATALOG_PROP prop_num,_out_ XULONG* pVal)
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  XSTATUS result = XSTATUS_OK;
  result=tCatalogEngine::Instance()->GetPropNumber(cat_handle, prog_handle, prop_num, pVal);
  return (returnRealResult || result!=XCATALOG_WARN_NOT_SUPPORTED) ? result : XSTATUS_OK;*/
  return XSTATUS_OK;
}

PUBFUNC XSTATUS XCATALOG_GetPropString(_in_ XCATHANDLE cat_handle, _in_  XPROGHANDLE prog_handle,_in_ XCATALOG_PROP prop_num,_in_ XUCHAR* str)
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  XSTATUS result = XSTATUS_OK;
  result=tCatalogEngine::Instance()->GetPropString(cat_handle, prog_handle, prop_num, (char*) str);
  return (returnRealResult || result!=XCATALOG_WARN_NOT_SUPPORTED) ? result : XSTATUS_OK;*/
  return XSTATUS_OK;
}

PUBFUNC XSTATUS XCATALOG_GetRealDuration(_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle,_out_ XDURATION* pReal_duration)
{
/*
  UNUSED_ARG(cat_handle);
  UNUSED_ARG(prog_handle);
  UNUSED_ARG(pReal_duration);*/
  return XSTATUS_ERROR;
}

PUBFUNC XSTATUS XCATALOG_GetSubtotalSizeinKB(_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle, _out_ XULONG* pAggregate_capacity)
{
/*
  UNUSED_ARG(cat_handle);
  UNUSED_ARG(prog_handle);
  UNUSED_ARG(pAggregate_capacity);*/
  return XSTATUS_ERROR;
}

PUBFUNC XSTATUS XCATALOG_IsPropInitialized(_in_ XCATHANDLE cat_handle, _in_  XPROGHANDLE prog_handle,_in_  XCATALOG_PROP prop_num,_out_ XBOOL* pVal)
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tCatalogEngine::Instance()->IsPropInitialized(cat_handle, prog_handle, prop_num, pVal);
  */
  return XSTATUS_OK;
}

PUBFUNC XSTATUS XCATALOG_Lock(_in_ XCATHANDLE cat_handle)
{
/*
  return tCatalogEngine::Instance()->Lock(cat_handle);
  */
  return XSTATUS_OK;
}

PUBFUNC XSTATUS XCATALOG_Open(_in_out_ XCATHANDLE*  pCat_handle, _in_ XUCHAR* cat_name)
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tCatalogEngine::Instance()->Open(pCat_handle, (const char*)cat_name);*/
  return XSTATUS_OK;
}

PUBFUNC XSTATUS XCATALOG_SetClient(_in_ XCATHANDLE cat_handle, _in_ XCLIENT_ID clientId)
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tCatalogEngine::Instance()->SetClient(cat_handle, clientId);
  */
  return XSTATUS_OK;
}

PUBFUNC XSTATUS XCATALOG_SetFilterData(_in_ XCATHANDLE cat_handle, _in_ XULONG data)
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tCatalogEngine::Instance()->SetFilterData(cat_handle, data);
  */
  return XSTATUS_OK;
}

PUBFUNC XSTATUS XCATALOG_SetPropBool(_in_ XCATHANDLE cat_handle, _in_  XPROGHANDLE prog_handle,_in_  XCATALOG_PROP prop_num,_in_  XBOOL val)
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  XSTATUS result = XSTATUS_OK;
  result=tCatalogEngine::Instance()->SetPropBool(cat_handle, prog_handle, prop_num, XBOOL2bool(val));
  return (returnRealResult || result!=XCATALOG_WARN_NOT_SUPPORTED) ? result : XSTATUS_OK;
  */
  return XSTATUS_OK;
}

PUBFUNC XSTATUS XCATALOG_SetPropData(_in_ XCATHANDLE cat_handle, _in_  XPROGHANDLE prog_handle,_in_ XCATALOG_PROP prop_num,_in_ XCDATA* pData)
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  XSTATUS result = XSTATUS_OK;
  result=tCatalogEngine::Instance()->SetPropData(cat_handle, prog_handle, prop_num, pData->data, &(pData->length));
  return (returnRealResult || result!=XCATALOG_WARN_NOT_SUPPORTED) ? result : XSTATUS_OK;
  */
  return XSTATUS_OK;
}

PUBFUNC XSTATUS XCATALOG_SetPropNumber(_in_ XCATHANDLE cat_handle, _in_  XPROGHANDLE prog_handle,_in_ XCATALOG_PROP prop_num,_in_ XULONG val)
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  XSTATUS result = XSTATUS_OK;
  result=tCatalogEngine::Instance()->SetPropNumber(cat_handle, prog_handle, prop_num, val);
  return (returnRealResult || result!=XCATALOG_WARN_NOT_SUPPORTED) ? result : XSTATUS_OK;
  */
  return XSTATUS_OK;
}

PUBFUNC XSTATUS XCATALOG_SetPropString(_in_ XCATHANDLE cat_handle,_in_ XPROGHANDLE prog_handle, _in_ XCATALOG_PROP  prop_num,_in_ XUCHAR* str)
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  XSTATUS result = XSTATUS_OK;
  result=tCatalogEngine::Instance()->SetPropString(cat_handle, prog_handle, prop_num, (const char*)str);
  return (returnRealResult || result!=XCATALOG_WARN_NOT_SUPPORTED) ? result : XSTATUS_OK;
  */
  return XSTATUS_OK;
}

PUBFUNC XSTATUS XCATALOG_SkipPointAdd(_in_ XCATHANDLE cat_handle,_in_ XPROGHANDLE prog_handle,_in_ XDURATION current)
{
/*
  UNUSED_ARG(cat_handle);
  UNUSED_ARG(prog_handle);
  UNUSED_ARG(current);
*/
  return XSTATUS_ERROR;
}

PUBFUNC XSTATUS XCATALOG_SkipPointGet(_in_ XCATHANDLE cat_handle,_in_ XPROGHANDLE prog_handle,_in_ XULONG index,_out_ XDURATION* pDuration)
{
 // UNUSED_ARG(cat_handle);
 // UNUSED_ARG(prog_handle);
//  UNUSED_ARG(index);
//  UNUSED_ARG(pDuration);

  return XSTATUS_ERROR;
}

PUBFUNC XSTATUS XCATALOG_SkipPointGetNum(_in_  XCATHANDLE cat_handle,_in_  XPROGHANDLE prog_handle,_out_ XULONG* pNumPoints)
{
  //UNUSED_ARG(cat_handle);
//  UNUSED_ARG(prog_handle);
//  UNUSED_ARG(pNumPoints);

  return XSTATUS_ERROR;
}

PUBFUNC XSTATUS XCATALOG_SkipPointGetNext(_in_ XCATHANDLE cat_handle,_in_  XPROGHANDLE prog_handle,_in_  XDURATION current,_out_ XDURATION* pOffset,_out_ XLONG* pPoint_index)
{
//  UNUSED_ARG(cat_handle);
//  UNUSED_ARG(prog_handle);
//UNUSED_ARG(current);
//UNUSED_ARG(pOffset);
//UNUSED_ARG(pPoint_index);
  return XSTATUS_ERROR;
}

PUBFUNC XSTATUS XCATALOG_SkipPointGetPrevious(_in_  XCATHANDLE cat_handle,_in_  XPROGHANDLE prog_handle,_in_  XDURATION current,_out_ XDURATION* pOffset,_out_ XLONG* pPoint_index)
{
//UNUSED_ARG(cat_handle);
//UNUSED_ARG(prog_handle);
//UNUSED_ARG(current);
//UNUSED_ARG(pOffset);
//UNUSED_ARG(pPoint_index);
  return XSTATUS_ERROR;
}

PUBFUNC XSTATUS XCATALOG_SkipPointRemove(_in_ XCATHANDLE cat_handle,_in_ XPROGHANDLE prog_handle,_in_ XULONG  index)
{
//UNUSED_ARG(cat_handle);
//UNUSED_ARG(prog_handle);
//UNUSED_ARG(index);

  return XSTATUS_ERROR;
}

PUBFUNC XSTATUS XCATALOG_StartProcess ( _in_ XCATHANDLE     cat_handle,
                                        _in_ XPROGHANDLE prog_handle)
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tCatalogEngine::Instance()->StartProcess (cat_handle, prog_handle);
  */
  return XSTATUS_OK;
}

PUBFUNC XSTATUS XCATALOG_Unlock (_in_ XCATHANDLE cat_handle)
{
/*
  return tCatalogEngine::Instance()->Unlock(cat_handle);
  */
  return XSTATUS_OK;
}
