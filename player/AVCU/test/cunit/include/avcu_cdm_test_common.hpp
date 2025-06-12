/*
 * =====================================================================================
 *
 *       Filename:  avcu_cdm_test_common.h
 *
 *    Description:
 *
 *        Version:  1.0
 *        Created:  05/10/2016 02:32:54 PM
 *       Revision:  none
 *       Compiler:  gcc
 *
 *         Author:  Ivan Di Prima
 *   Organization:  Cisco
 *
 * =====================================================================================
 */

#ifndef AVCU_CDM_TEST_COMMON_H_
#define AVCU_CDM_TEST_COMMON_H_

#ifdef __cplusplus
extern "C" {
#endif


#include "system_common.h"
#include "avcu_cdm_api.h"

SYSTEM_STATUS Test_CdmClearKeySession(void);
SYSTEM_STATUS Test_CdmPlayReadySession(void);
SYSTEM_STATUS Test_CdmFSM(void);
SYSTEM_STATUS Test_CdmVgcSetUnsetKey(void);
SYSTEM_STATUS Test_CdmDecrypter(void);
#ifdef __cplusplus
}
#endif

#endif //AVCU_CDM_TEST_COMMON_H_
