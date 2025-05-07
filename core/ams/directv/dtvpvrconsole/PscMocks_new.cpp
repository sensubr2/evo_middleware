#include "stdafx.h"
#define __wtypes_h__

#include <framework/inc/pscAdapter.h>
#include <framework/inc/pscClient.h>

extern "C" {
#include "xtv1_037.h"
#include "tv_core.h"
#include "XtvTypes.h"
#include "xt_t048.h"
}

XCLIENT_ID PscClient::clientId_ = 0;
BMOCK_VOID_METHOD(PscAdapter,FreeProgramHandle,0,())
BMOCK_METHOD(long,PscAdapter,GetCatChannelObjectId,0,())
BMOCK_METHOD(long,PscAdapter,GetCatRecordedTime,0,())
BMOCK_METHOD(long,PscAdapter,GetCatRecordedPosition,0,())
BMOCK_METHOD(long,PscAdapter,GetCatSpeed,0,())
BMOCK_METHOD(long,PscAdapter,GetCatSpeed,1,(IN (long, speed)))
BMOCK_METHOD(unsigned char,PscAdapter,IsReviewBuffer,0,())
BMOCK_METHOD(XSTATUS,PscAdapter,OpenCatalog,1,(IN(XFILTER_FUNC_TYPE , filter)))
BMOCK_METHOD(XSTATUS,PscAdapter,FindCatProgHandle,1,(IN(XPROGRAM_ID , id)))
BMOCK_METHOD(XPROGRAM_ID,PscAdapter,GetCatProgramId,1,(IN(XULONG , identifier)))

BMOCK_VOID_METHOD(PscClient,Init,0,())

PscClient* PscClient::GetInstance()
{
	static PscClient client;
	return &client;
}

extern "C"{
XSTATUS XQUOTA_GetFreeSizeInKB(XQUOTA_ID id,XULONG* pSize )              
{
	*pSize = 20;
	return 0;
}
}