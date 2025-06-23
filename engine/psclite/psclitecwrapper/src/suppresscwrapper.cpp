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
*  File Name           :  SuppressCWrapper.cpp
*  Author              :  Mrochkin
*  Originated          :  2005/09/18  9:41:36 GMT
*
******************************************************************************/

extern "C" {
#include "xtvtypes.h"
#include "tv_core.h"
#include "xpush_types.h"
#include "suppress.h"
}
//#include "SuppressManager.hpp"
//#include "CatalogEngine.hpp"


PUBFUNC XSTATUS SUPPRESS_Add (_in_ XPUSH_UCRID ucrid, _in_ XTIME *exp_time )
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tSuppressManager::Instance()->Add(ucrid, exp_time);*/
  return XSTATUS_OK;
}

PUBFUNC XSTATUS SUPPRESS_Check( _in_ XPUSH_UCRID ucrid, _out_ XBOOL *is_sup)
{
/*  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tSuppressManager::Instance()->Check(ucrid, is_sup);*/
  return XSTATUS_OK;
}

