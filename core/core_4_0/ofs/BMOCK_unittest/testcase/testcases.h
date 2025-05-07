#ifndef __TESTCASES_H__
#define __TESTCASES_H__

#define BFS_USED
extern "C" 
{
#include <stdio.h>
#include <string.h>
#include "malloc.h"

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"
#include "apiofs.h"
#include "apixdbg.h"
#include "api_ffs.h"

#include "apirtc.h"
/* Intermodule includes */
#include "coretask.h"
#include "cmi_cmm.h"
#include "file.h"
#include "rtc.h"
#include "ofs.h"
#include "bfs.h"
#include "ofsevent.h"
#include "dsmevent.h"
#include "hditype.h"

/* Intramodule includes */
#include "ofs_int.h"
#include "ofserr.h"

#include "stub.h"

#include "mocks.h"
#include "shim_stub.h"

#define SUCCESS 0 
}

#endif /*__TESTCASES_H__*/