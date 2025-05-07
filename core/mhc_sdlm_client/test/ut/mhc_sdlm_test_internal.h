#ifndef __MHC_SDLM_TEST_INTERNAL_H__
#define __MHC_SDLM_TEST_INTERNAL_H__

#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdbool.h>
#include <ucos.h>
#include <semaphore.h>
#include <sys/stat.h>


/* General Includes */
#include "type.h"
#include "device.h"

/* XTV includes */
#include "xtv1_037.h"

#include "apitype.h"
#include "apisvm.h"
#include "api_ffs.h"
#include "apievent.h"
#include "apiofs.h"
#include "apigui.h"
#include "apidld.h"
#include "apicontext.h"
#include "apiinit.h"
#include "apiprov.h"
#include "apicdb.h"
#include "apidbm.h"
#include "apirtc.h"
#include "apimhc.h"

#include "CUnit.h"
#include "Basic.h"
#include "Automated.h"

/* CMCF Inc */
#include "memman.h"
#include "memman_api.h"
#include "system_common.h"
#include "systemutil_common.h"
#include "systemutil_xml.h"
#include "systemitc_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemconfig.h"
#include "systemtime.h"
#include "diag_log.h"
#include "systemstring.h"



#include "sdlm_log.h"
#include "apisdlm.h"
#include "sdlm_internal.h"
#include "sdlm_cfg.h"
#include "sdlm_cc_internal.h"
#include "sdlm_memman.h"
#include "sdlm_mhch_if.h"
#include "sdlm_mhch_int.h"
#include "sdlm_module_handler.h"
#include "sdlm_appinfo.h"
#include "sdlm_parsepait.h"
#include "sdlm_vsCVT.h"
#include "x509.h"

/* Updates the listener from MHC_API_CLIENT_CreateClient() */
void MOCK_MHC_UpdateClientListener(MHC_API_CLIENT_LISTENER listener);

/* Get the listener updated from MOCK_MHC_UpdateClientListener() */
MHC_API_CLIENT_LISTENER MOCK_MHC_GetClientListener(void);

void MHC_MOCK_SendApplicationFoundEvent();
void MHC_MOCK_SendApplicationContainerEvent();
void MHC_MOCK_SendSDLMStartEvent();
void MHC_MOCK_SendModuleVersionChangedEvent();

void UpdatePAITFileinCarousel();

void Test_01_01_SDLM(void);
void Test_01_02_SDLM(void);
void Test_01_03_SDLM(void);
void Test_01_04_SDLM(void);
void Test_01_05_SDLM(void);
void Test_01_06_SDLM(void);
void Test_01_07_SDLM(void);
void Test_01_08_SDLM(void);
void Test_01_09_SDLM(void);
void Test_01_10_SDLM(void);
void Test_01_11_SDLM(void);
void Test_01_12_SDLM(void);
void Test_01_13_SDLM(void);
void Test_01_14_SDLM(void);
void Test_01_15_SDLM(void);
void Test_01_16_SDLM(void);
void Test_01_17_SDLM(void);
void Test_01_18_SDLM(void);
void Test_01_19_SDLM(void);
void Test_01_20_SDLM(void);
void Test_01_21_SDLM(void);
void Test_01_22_SDLM(void);
void Test_Valid_X509_Certificate(void);
void Test_X509_Certificate_Missing_TBS_Sequence(void);
void Test_Valid_X509_Certificate_128BytePublicKey(void);

#endif /* __MHC_SDLM_TEST_INTERNAL_H__ */

