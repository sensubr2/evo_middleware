#ifndef _XQUOTA_UNIT_H_
#define _XQUOTA_UNIT_H_

#include "xtvtypes.h"

#define XPSCHED_TEST_TRY(func) CU_ASSERT_FATAL((func)==X_OK)
#define XPSCHED_CHECK(expression) CU_ASSERT_FATAL((expression)==XTRUE)

#define XPSCHED_XQUOTA_COMMON_TESTS 0x01
#define XPSCHED_XQUOTA_EXPANSION_DISK_TESTS 0x02
#define XPSCHED_XQUOTA_PDL_TESTS 0x04
#define XPSCHED_XQUOTA_SIZE_CONFIG_TESTS 0x08

void XPSCHED_AddXQuotaSuite(XULONG nTestFlags, XBOOL bIncludeErrorScenarios);

#endif 
