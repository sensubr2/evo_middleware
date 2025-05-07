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
BMOCK_METHOD(long,PscAdapter,GetCatChannelNetworkId,0,())
BMOCK_METHOD(long,PscAdapter,GetCatChannelStreamId,0,())
BMOCK_METHOD(long,PscAdapter,GetCatRecordedTime,0,())
BMOCK_METHOD(long,PscAdapter,GetCatDuration,0,())
BMOCK_METHOD(long,PscAdapter,GetCatRecordedPosition,0,())
BMOCK_METHOD(long,PscAdapter,GetCatSpeed,0,())
BMOCK_METHOD(long,PscAdapter,GetCatSpeed,1,(IN (long, speed)))
BMOCK_METHOD(long,PscAdapter,GetBookingType,0,())
BMOCK_METHOD(unsigned char,PscAdapter,IsReviewBuffer,0,())
BMOCK_METHOD(XSTATUS,PscAdapter,OpenCatalog,1,(IN(XFILTER_FUNC_TYPE , filter)))
BMOCK_METHOD(XSTATUS,PscAdapter,FindCatProgHandle,1,(IN(XPROGRAM_ID , id)))
BMOCK_METHOD(XPROGRAM_ID,PscAdapter,GetCatProgramId,1,(IN(XULONG , identifier)))
BMOCK_METHOD(unsigned char,PscAdapter,IsPDLEvent,0,())
BMOCK_METHOD(unsigned char,PscAdapter,IsRecordBDL,0,())
BMOCK_METHOD(XULONG,PscAdapter,GetIpCatalogId,0,())
BMOCK_METHOD(XSTATUS,PscAdapter,SetIpLocatorEvent,0,())
BMOCK_METHOD(long,PscAdapter,GetCatOffset,0,())
BMOCK_METHOD(char,PscAdapter,GetCatContentIdLen,0,())
BMOCK_METHOD(char,PscAdapter,GetCatGroupIdLen,0,())
BMOCK_METHOD(char,PscAdapter,GetCatAssetIdLen,0,())

BMOCK_VOID_METHOD(PscClient,Init,1,(IN (int, xclient_msg_group)))
BMOCK_VOID_METHOD(PscAdapter,SetLocatorEvent,0,())
BMOCK_VOID_METHOD(PscAdapter,GetContentId,1,(RAW_MEM(OUT,char *,data, 20)))
BMOCK_VOID_METHOD(PscAdapter,GetGroupId,1,(RAW_MEM(OUT,char *,data, 20)))
BMOCK_VOID_METHOD(PscAdapter,GetCatAssetId,1,(RAW_MEM(OUT,char *,data, 20)))

PscClient* PscClient::GetInstance()
{
	static PscClient client;
	return &client;
}

extern "C"{
	XSTATUS XQUOTA_GetFreeSizeInKB(XQUOTA_ID id,XULONG* pSize ) {
			*pSize = 20;
			return 0;
	}
}