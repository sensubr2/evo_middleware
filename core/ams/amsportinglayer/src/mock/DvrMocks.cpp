#include "stdafx.h"
#define __wtypes_h__

#include "dvr/inc/DvrAdapter.h"

extern "C" {
#include "xtv1_037.h"
#include "tv_core.h"
#include "XtvTypes.h"
#include "xt_t048.h"
}
DvrAdapter::DvrAdapter() {}

void DvrAdapter::ProcessNotification(unsigned short , void* ){}

BMOCK_METHOD(XSTATUS,DvrAdapter, getStartEndRecordTime,2,(OUT(long *, startTime), OUT(long*, endTime)))