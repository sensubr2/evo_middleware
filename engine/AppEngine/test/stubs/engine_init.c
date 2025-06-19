/*
 * =====================================================================================
 *
 *       Filename:  engine_init.c
 *
 *    Description:  Initialization of engine module for test
 *
 *        Version:  1.0
 *        Created:  08/07/2013 02:13:25 PM
 *       Revision:  none
 *       Compiler:  gcc
 *
 *         Author:  YOUR NAME (),
 *   Organization:
 *
 * =====================================================================================
 */

#include "type.h"
#include <stdint.h>
#include <string.h>

/* System common headers */
#include "device.h"
#include "xtv1_037.h"

/* General includes */
#include "system_common.h"
#include "diag_log.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"
#include "systemutil_thread.h"
#include "systemitc_common.h"

/* Middleware specific headers includes */
#include "apitype.h"
#include "apirtc.h"
#include "apisvm.h"
#include "apiprov.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apievent.h"
#include "apisienq.h"
#include "apigui.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apimodem.h"
#include "apidld.h"
#include "api_ffs.h"
#include "apicontext.h"
#include "locator.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* PPM includes */
#include "apippm.h"

/* Interactive header includes */
#include "appbase.h"
#include "appevent.h"

#include "ppm.h"


 __attribute__((constructor)) void engine_lib_load(void) {
     printf("libengine.so loaded....!!\n");
     PPMAPP_Init();
     APPRCM_Init();
 }

 __attribute__((destructor)) void engine_lib_unload(void) {
     printf("libengine.so unloaded!\nDon't run tests after this....!!\n");
 }

