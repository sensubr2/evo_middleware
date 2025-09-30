#include <stdlib.h>

#include "type.h"
#include "device.h"

/* XTV include */
#include "xtv1_037.h"
#ifdef FEATURE_MR_DVR_SERVER
#include "ara_server.h"
#endif

/* Middleware includes */
#include "apitype.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apimodem.h"
#include "apicontext.h"
#include "apidld.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#if 0
/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Girgit */
#include "gimtypes.h"

/* MSP includes */
#include "mspif.h"
#endif /* 0 */

/*LPS*/
#include "lpsapi_util.h"
/* AppEngine */
#include "appbase.h"
#include "transportstream.h"
#include "istorage.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "purchase.h"
#include "xtvsim.h"
#include "xtveim.h"
#include "corestubs.h"
#include "system.h"
#include "streamstate.h"
#include "onsim.h"
#include "remotebook.h"
#include "parental.h"
#include "videoguard.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
//#include "dlna.h"
//#include "session.h"
#include "data2ird.h"
#include "xtvappengclient.h"
//#include "clientdef.h"
#ifdef FEATURE_ENABLE_HEP_SUPPORT
#include "appevent.h"
#endif /*FEATURE_ENABLE_HEP_SUPPORT*/

#include "xtvcontrol.h"

/* CMCF Inc */
#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "diag_log.h"
#include "cmc_util.h"

/* For Logger */
#include "applog.h"

#define DEFAULT_MAX_DIGIT_IN_CHANNEL_NUMBER               3

USHORT CLIENT_GetFTABaseChannelNumber(void)
{
    return 0;
}

UBYTE CLIENT_GetGenreDescriptorTag(void)
{
    return 0xCC;
}

STATUS CLIENT_GetBroadcasterNetworkIdList(_out_ USHORT **nw_ids,
    _out_ UBYTE *no_of_nw_ids)
{
    return 0;
}

BOOLEAN CLIENT_IsSignedNITEnable(void)
{
    return TRUE;
}

STATUS CLIENT_GetTestNetworkId(USHORT *test_network_id)
{
    return 0;
}

BOOLEAN CLIENT_IsOpenBATFilteringEnabled(void)
{
    return TRUE;
}

USHORT CLIENT_GetPrimaryBroadcasterNetworkId(void)
{
    return 1;
}

BOOLEAN CLIENT_IsEITEnabledForThirdPartyServicesInBouquet(void)
{
    return TRUE;
}

ULONG CLIENT_MonitorSITableLoadStatusWhileScanning(void)
{
    return 1;
}

STATUS CLIENT_GetLinkageDescriptorInfo(_out_ TABLE_TYPE *table_type, _out_ LINKAGE_REF *linkage_ref)
{
    return 0;
}

STATUS
    CLIENT_GetServiceScanExcludeNetworkID(_out_ USHORT *num_of_item,
                                        _out_ USHORT **scan_exclude_network_id)
{
    return 0;
}

BOOLEAN
    CLIENT_IsHomeNwServiceNotAllowedInAutoScan(void)
{
    return TRUE;
}

LONG CLIENT_GetOtherNetworkServicesStorage(void)
{
    return 1;
}

BOOLEAN CLIENT_IsBATServicesSubsetOfOtherNetwork(void)
{
    return TRUE;
}

USHORT CLIENT_EntryPointType(void)
{
    return 0;
}

ONS_CONTENT_TAG CLIENT_GetONSFlashStorageContentTag(void)
{
    return 0;
}

USHORT CLIENT_MDUDefaultSateliteDeliveryRegionID(void)
{
    return 1;
}

BOOLEAN CLIENT_NDSHybridModulaionForDVBS2Enabled(void)
{
    return 1;
}

USHORT CLIENT_DefaultRegionId(void)
{
    return 1;
}

BOOLEAN CLIENT_IsRegionIdFromCardSupported(void)
{
    return FALSE;
}

BOOLEAN CLIENT_MDUSateliteDeliveryForFTAEnabled(void)
{
    return FALSE;
}

STATUS CLIENT_GetOtherNetworkServicesPCNOrderingRange(_in_ USHORT range_idx,
    _out_ ONS_CLIENT_PCN_ORDERING_RANGE **pcn_range,
    _out_ ONS_CLIENT_PCN_ORDERING_TYPE *type)
{
    return 0;
}

USHORT CLIENT_GetFlashRecordWriteThreshold(void)
{
    return 0;
}

STATUS CLIENT_GetClientNetworkInfo(_in_ USHORT network_id,
    _out_ CLIENT_NETWORK_INFO *info)
{
    return 0;
}

UBYTE CLIENT_GetFFSFTAFileVersion(void)
{
    return 1;
}

USHORT Client_MaxDigitInChannelNumber(void)
{
    return DEFAULT_MAX_DIGIT_IN_CHANNEL_NUMBER;
}



















