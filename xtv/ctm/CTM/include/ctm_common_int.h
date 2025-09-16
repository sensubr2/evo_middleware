// ctm_common_int.h : include file for standard system include files,
// or project specific include files that are used frequently, but
// are changed infrequently
//

#ifndef _CTM_COMMON_INT_H_
#define _CTM_COMMON_INT_H_


#define WIN32_LEAN_AND_MEAN		// Exclude rarely-used stuff from Windows headers

#define _CRT_SECURE_NO_DEPRECATE
#define _SCL_SECURE_NO_DEPRECATE

#include "stdio.h"
#include <string.h>

#include "config.h"
#include "CTM.hpp"
#include "storagepool.h"
#include "statemachine.h"
#include "Singleton.hpp"
using namespace NDS_NS;
#include "CTMTransferRequestImp.hpp"
#include "CTMImp.hpp"
#include "CTMListenerAdapter.hpp"
#include "CTMTransferRequestFactoryImp.hpp"
#include "CTMTransferItemImp.hpp"
#include "CTMEvent.hpp"
#include "config.h"
#include "CTMTask.hpp"

#include "HTTPFSEnumerate.hpp"
#include "TocReader.hpp"

#include "CTMAssetComponentState.hpp"
#include "CTMAssetComponent.hpp"
#include "CTMAsset.hpp"
#include "CTMSessionProxy.hpp"
#include "CTMSessionServant.hpp"
#include "CTMSessionProxy.hpp"
#include "XTVFSAdapter.hpp"

#define CHECK_CTM_STATUS(st) \
    do { XSTATUS s = st; if (XSTATUS_OK != s) return s;} while(0)

#endif /* _CTM_COMMON_INT_H_ */
