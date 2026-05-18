/*
 * Copyright (c) Synamedia Limited 2026
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 */

#include "sdbm_batdbMock.h"

extern "C" {

typedef struct BatServiceInfoTest
{
    USHORT pseudo_ch;
    SERVICE_REF serv_ref;
    UBYTE serv_type;
} BAT_SERVICE_INFO_TEST;

/* Exposed to L1 tests via CMake COMPILE_DEFINITIONS `static=` on sdbm_batdb.c. */
extern USHORT f_sdbm_num_services_in_bat;
/* Used by SDBMBATDB_TestSetBatService to seed one BAT entry for test setup. */
extern BAT_SERVICE_INFO_TEST f_sdbm_bat_service_info[];

STATUS APICommenceScheduleOrder(void)
{
    return GetInstance<SdbmBatdbMock>().APICommenceScheduleOrder();
}

STATUS APIFinishScheduleOrder(void)
{
    return GetInstance<SdbmBatdbMock>().APIFinishScheduleOrder();
}

STATUS APIEnableEitService(const SERVICE_REF *service_ref, TABLE_TYPE table)
{
    return GetInstance<SdbmBatdbMock>().APIEnableEitService(service_ref, table);
}

STATUS APIDisableEitService(const SERVICE_REF *service_ref, TABLE_TYPE table)
{
    return GetInstance<SdbmBatdbMock>().APIDisableEitService(service_ref, table);
}

BOOLEAN CLIENT_IsEITEnabledForThirdPartyServicesInBouquet(void)
{
    return GetInstance<SdbmBatdbMock>()
        .CLIENT_IsEITEnabledForThirdPartyServicesInBouquet();
}

STATUS CLIENT_IsHEVCServiceAllowed(BOOLEAN *hevc4kAllowed, BOOLEAN *hevcHDAllowed)
{
    return GetInstance<SdbmBatdbMock>()
        .CLIENT_IsHEVCServiceAllowed(hevc4kAllowed, hevcHDAllowed);
}

void SDBMBATDB_TestSetBatService(const SERVICE_REF *service_ref, UBYTE service_type)
{
    if (service_ref == NULL)
    {
        f_sdbm_num_services_in_bat = 0;
        return;
    }

    f_sdbm_bat_service_info[0].serv_ref = *service_ref;
    f_sdbm_bat_service_info[0].serv_type = service_type;
    f_sdbm_bat_service_info[0].pseudo_ch = 0;
    f_sdbm_num_services_in_bat = 1;
}

}  // extern "C"
