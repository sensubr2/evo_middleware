#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "apitype.h"
#include "locator.h"
#include "apiinit.h"
#include "apisvm.h"
#include "apirtc.h"
#include "apisienq.h"
#include "apigui.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apidld.h"
#include "apievent.h"
#include "apimodem.h"
#include "api_cmm.h"
#include "apicagen.h"
#include "api_ffs.h"
#include "apicontext.h"
#include "service_common.h"
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "setypes.h"
#include "hp.h"
#include "sequery.h"
#include "sedbm.h"
#include "seconfig.h"
#include "sefeeder.h"
#include "seinit.h"

#ifndef APPENGINE_STATENGINEINIT_USE_L2_MOCKS
BOOLEAN CLIENT_IsMultiUserStatisticsEngineSupported(void)
{
    return (BOOLEAN)FALSE;
}
#endif

SESTATUS SECONFIGAPI_SetConfigParam(_in_ SE_CFG_TYPE cfg_type,
                                    _in_ void *param)
{
    (void)cfg_type;
    (void)param;
    return SESTATUS_OK;
}

#ifndef APPENGINE_STATENGINEINIT_USE_L2_MOCKS
STATUS NVRAM_GetActiveUser(NVRAM_ACTIVE_USER *activeUser)
{
    (void)activeUser;
    return OK;
}
#endif

#ifndef APPENGINE_STATENGINEINIT_USE_L2_MOCKS
STATUS CLIENT_GetSEConfigParams(STAT_ENG_CONFIG_PARAMS *se_config_params)
{
    (void)se_config_params;
    return OK;
}
#endif

SESTATUS SEHPAPI_RegisterSvcQueryFunc(SEHPQuery_GetSvcInfo func)
{
    (void)func;
    return SESTATUS_OK;
}

SESTATUS SEHPAPI_RegisterTimeQueryFunc(SEHPQuery_GetTimeInfo arg0)
{
    (void)arg0;
    return SESTATUS_OK;
}

SESTATUS SEHAPI_RegisterPseudoChannelToSvcRefFunc(
    SEHPQuery_PseudoChanToServRef func)
{
    (void)func;
    return SESTATUS_OK;
}

#ifndef APPENGINE_STATENGINEINIT_USE_L2_MOCKS
STATUS CLIENT_GetSEAllGenreCombinations(
    STAT_ENG_GENRE_COMBOS *se_all_genre_combos, UBYTE *size)
{
    (void)se_all_genre_combos;
    (void)size;
    return OK;
}
#endif

void SEINIT_InitSe(void)
{
}

#ifndef APPENGINE_STATENGINEINIT_USE_L2_MOCKS
STATUS CLIENT_GetSEServiceSuppressionList(
    STAT_ENG_SERVICE_SUPPRESSION_LIST *se_service_suppression_list)
{
    (void)se_service_suppression_list;
    return OK;
}
#endif

#ifndef APPENGINE_STATENGINEINIT_USE_L2_MOCKS
STATUS CLIENT_GetSEGenreSuppressionList(
    STAT_ENG_GENRE_SUPPRESSION_LIST *se_genre_suppression_list)
{
    (void)se_genre_suppression_list;
    return OK;
}
#endif

#ifndef APPENGINE_STATENGINEINIT_USE_L2_MOCKS
STATUS CLIENT_GetSEServiceTypeSuppressionList(
    STAT_ENG_SERVICE_TYPE_SUPPRESSION_LIST *se_svc_type_suppression_list)
{
    (void)se_svc_type_suppression_list;
    return OK;
}
#endif

SESTATUS SEFEEDERAPI_LogChannelChange(SE_CHANNEL_CHANGE_LOG_PL *payload)
{
    (void)payload;
    return SESTATUS_OK;
}

SESTATUS SEFEEDERAPI_LogStandby(SE_STANDBY_LOG_PL *payload)
{
    (void)payload;
    return SESTATUS_OK;
}

#ifndef APPENGINE_STATENGINEINIT_USE_L2_MOCKS
STATUS APIServiceRefToPseudoCh(const SERVICE_REF *service,
                                USHORT *ch_no,
                                TABLE_TYPE table)
{
    (void)service;
    (void)ch_no;
    (void)table;
    return OK;
}
#endif

STATUS APIBouquetServiceType(USHORT bouquet_id,
                              const SERVICE_REF *service_ref,
                              UBYTE *service_type)
{
    (void)bouquet_id;
    (void)service_ref;
    (void)service_type;
    return OK;
}

STATUS APIGetSDTEpgInformation(SERVICE_REF service_ref,
                                EPG_INFO_FROM_SDT *epg_information)
{
    (void)service_ref;
    (void)epg_information;
    return OK;
}

#ifndef APPENGINE_STATENGINEINIT_USE_L2_MOCKS
STATUS APIGetUtcNdsCurrentTime(NDS_TIME *nds_time)
{
    (void)nds_time;
    return OK;
}
#endif

STATUS APIPseudoChToServiceRef(USHORT ch_no,
                                SERVICE_REF *service,
                                TABLE_TYPE table)
{
    (void)ch_no;
    (void)service;
    (void)table;
    return OK;
}
