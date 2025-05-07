#include "stdafx.h"
#define __wtypes_h__

#include "play/inc/PlayAdapter.h"

extern "C" {
#include "xtv1_037.h"
#include "tv_core.h"
#include "XtvTypes.h"
#include "xt_t048.h"
}
PlayAdapter::PlayAdapter() {}
void PlayAdapter::ProcessNotification(unsigned short clientId, void* payload){}



