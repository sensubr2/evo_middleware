/*
 * Copyright (c) Synamedia Limited 2026
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 */

#ifndef SDBM_BATDB_MOCK_HEADER
#define SDBM_BATDB_MOCK_HEADER

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "EvoMockBase.h"

#ifdef __cplusplus
extern "C" {
#endif

#include "type.h"
#include "apitype.h"
#include "apidbm.h"

STATUS SDBMBATDB_EnableAllEITScheduleInfo(void);

void SDBMBATDB_TestSetBatService(const SERVICE_REF *service_ref, UBYTE service_type);

#ifdef __cplusplus
}
#endif

class SdbmBatdbMock : public EvoModuleMock
{
public:
    virtual ~SdbmBatdbMock() {}

    MOCK_METHOD(STATUS, APICommenceScheduleOrder, (), ());
    MOCK_METHOD(STATUS, APIFinishScheduleOrder, (), ());
    MOCK_METHOD(STATUS, APIEnableEitService, (const SERVICE_REF *, TABLE_TYPE), ());
    MOCK_METHOD(STATUS, APIDisableEitService, (const SERVICE_REF *, TABLE_TYPE), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsEITEnabledForThirdPartyServicesInBouquet, (), ());
    MOCK_METHOD(STATUS, CLIENT_IsHEVCServiceAllowed, (BOOLEAN *, BOOLEAN *), ());
};

#endif  /* SDBM_BATDB_MOCK_HEADER */
