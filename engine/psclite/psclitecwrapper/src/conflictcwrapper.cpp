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
*  File Name           :  ConflictCWrapper.cpp
*  Author              :  ibriskma
*  Originated          :  2005/02/21 15:47:02 GMT
*
******************************************************************************/


extern "C"
{
  /*#include "XtvTypes.h"
  #include "X37_Prop.h"*/
  #include "xt_t048.h"
  #include "xtv1_037.h"
}

#define XBOOL2bool(param) (param == XTRUE ? true : false)

//#include "ConflictEngine.hpp"

#if 0

PUBFUNC XSTATUS XCONFLICT_Check(
            _in_  XPROGRAM_ID prog_id ,
            _in_  XCONFLICT_TYPE type ,
            _out_ XBOOL       *pExists )
{
/*
	return tConflictEngine::Instance()->CheckConflict(prog_id, type, pExists);
	*/
	return XSTATUS_OK;
}

PUBFUNC XSTATUS XCONFLICT_Open(_out_ XCONHANDLE  *pConHandle,
            _in_ XPROGRAM_ID   prog_id,
            _in_ XCONFLICT_TYPE   type,
            _in_ XSORT_FUNC_TYPE sort)
{
/*
	return tConflictEngine::Instance()->OpenConflict(pConHandle, prog_id, type, sort);
	*/
	return XSTATUS_OK;
}

PUBFUNC XSTATUS XCONFLICT_Close(_in_ XCONHANDLE conHandle)
{
/*
	return tConflictEngine::Instance()->CloseConflict(conHandle);
	*/
	return XSTATUS_OK;
}

PUBFUNC XSTATUS XCONFLICT_IsResolved(_in_ XCONHANDLE conHandle,
									 _out_ XBOOL *pConflictResolved )
{
/*
	return tConflictEngine::Instance()->IsResolved(conHandle, pConflictResolved);
	*/
	return XSTATUS_OK;
}

PUBFUNC XSTATUS XCONFLICT_GetCatalog(_in_ XCONHANDLE conHandle,
									 _out_ XCATHANDLE *pCatHandle)
{
/*
	return tConflictEngine::Instance()->GetCatalog(conHandle, pCatHandle);
	*/
	return XSTATUS_OK;
}

PUBFUNC XSTATUS XCONFLICT_GetProgramId (_in_ XCONHANDLE conHandle,
										_out_ XPROGRAM_ID *pProg_id)
{
/*
	return tConflictEngine::Instance()->GetProgramId(conHandle, pProg_id);
	*/
	return XSTATUS_OK;
}

PUBFUNC XSTATUS XCONFLICT_PrintConflictCatalog (_in_ XCONHANDLE conHandle)
{
/*
	return tConflictEngine::Instance()->PrintConflictCatalog(conHandle);
	*/
	return XSTATUS_OK;
}
#endif
