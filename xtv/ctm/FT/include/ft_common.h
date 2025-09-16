// stdafx.h : include file for standard system include files,
// or project specific include files that are used frequently, but
// are changed infrequently
//

#ifndef _FT_STDAFX_H_
#define _FT_STDAFX_H_

#define WIN32_LEAN_AND_MEAN		// Exclude rarely-used stuff from Windows headers

#define _CRT_SECURE_NO_DEPRECATE 
#define _SCL_SECURE_NO_DEPRECATE


#include <string.h>
#include "stdio.h"

#include "config.h"
#include "FTEvent.hpp"
#include "ms.h"

#include "FT.hpp"
#include "storagepool.h"
#include "FTTransferProxy.hpp"
#include "FTTransferServant.hpp"
#include "FTImp.hpp"
#include "MSAdapter.hpp"
#include "FTListenerAdapter.hpp"
#include "FTSourceSinkFactoryImp.hpp"
#include "FTSourceSink.hpp"
#include "FTUrlSourceSink.hpp"
#include "FTTransferController.hpp"
#include "FTTask.hpp"

#endif /* _FT_STDAFX_H_ */

