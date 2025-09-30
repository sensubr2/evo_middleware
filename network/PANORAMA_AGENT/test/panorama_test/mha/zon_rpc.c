#include <sys/types.h>
#include <sys/stat.h>
#include <errno.h>
#include <pthread.h>
#include <fcntl.h>
#include <poll.h>

#include "pan_xmlrpc_common.h"
#include "panmw.h"
#include "dcf.h"

#include "tr069_cfg.h"
#include "pan_conf.h"
#include "pan_utils.h"
#include "str.h"

#include "panos.h"
#include "test_utils.h"

#include "diag_log.h"
#include "libpan.h"
#include "pan_params.h"
#include "pan_tracker.h"

#define PAN_TEST_PRINTF(...) DIAG_LOG_INFO(PanTestDiagSegment, (__VA_ARGS__))
#define PAN_TEST_ERR(...) DIAG_LOG_ERROR(PanTestDiagSegment, (__VA_ARGS__))

#define PAN_XMLRPC_PRINTF(...) printf("<XMLRPC server>:%s:%s:%u:", __FILE__, __FUNCTION__,__LINE__);printf(__VA_ARGS__);printf("\n")
#define XMLRPC_TRY(e) (e); if(envP->fault_occurred){PAN_TEST_ERR("****XMLRPC_FAILURE: %s", #e);goto __e;}(void)0
#define PAN_XMLRPC_CHK_ERR(...) if (envP->fault_occurred) { PAN_XMLRPC_PRINTF(__VA_ARGS__); goto __E;}(void)0

#define MHA_ATTR_DESC_ITEM(a) {a,#a}

DIAG_LOG_uiSegmentId_t	PanTestDiagSegment;

#define MHA_STUB_FIFO_NAME "./fifo_mw_stub"


#define VOD_SUCCESS  0
#define DESCRAMBLING_FAILURE  1
#define TUNING_FAILURE  2
#define SESSION_SETUP_FAILURE  4
#define PUMP_FAILURE  8

static int MHA_STUB_FIFO_FD = 0;

typedef struct MHA_STUB_AsyncFunc_Tag{
    int (*func)(void *data);
    void *data;
} MHA_STUB_AsyncFunc_t;

typedef struct MHA_STUB_GetParamReq_Tag{
    PANMW_REQ_H reqH;
    PAN_PARAM param;
    PAN_PARAM_IVECTOR_t iVec;
} MHA_STUB_GetParamReq_t;

static struct MW_STUB_Tag{
    struct MW_DEFAULTS_Tag{
        int int_v;
        bool bool_v;
        char str[256];
        char hex[256];
        time_t time_v;
        int num_instances;
    } defaults;
    PAN_PARAM *err_params;
    int asyncDelay;
    int valChangeSupported;
}MW_STUB = {
    .defaults.int_v = 0,
    .defaults.bool_v = false,
    .defaults.str = "DEFAULT",
    .defaults.hex = "572600FF",
    .defaults.time_v = 0,
    .defaults.num_instances = 1,
    .err_params = NULL,
    .asyncDelay = -1,
    .valChangeSupported = 1
};

/* static funcs */

bool  MHA_MW_GetParamRespSpecificParam(const MHA_STUB_GetParamReq_t * req, PAN_PARAM_VAL* val);
void ReportVodEvent(uint32_t e);


/*****************************************************************************************/

bool  MHA_MW_GetParamRespSpecificParam(const MHA_STUB_GetParamReq_t * req, PAN_PARAM_VAL* val)
{
    return false;
}

PANMW_STAT PANMW_P2M_GetNumInstances(PAN_PARAM param, int32_t dimension, int32_t *pNumInstances)
{
    DIAG_DECLARE_FUNCTION("PANMW_P2M_GetNumInstances");
    *pNumInstances = MW_STUB.defaults.num_instances;
    PAN_TEST_PRINTF("num of instances = %d", *pNumInstances);
    return PANMW_STAT_OK;
}

void ReportVodEvent(uint32_t e)
{
    PANMW_TRACKER_VodSessionData ev4 = {
        .assetID = itoa(tDigit(e,0)),
        .assetTitle = itoa(tDigit(e,0)),
        .endTime = tDigit(e,1),
        .playStarted = tDigit(e,1),
        .security = itoa(tDigit(e,0)),
        .serviceGroupID = itoa(tDigit(e,0)),
        .SRMHostAddress = itoa(tDigit(e,0)), 
        .SRMSessionID = itoa(tDigit(e,0)),
        .startTime = tDigit(e,1),
        .VODPumpHostAddress = itoa(tDigit(e,0)),
        .VODServiceURI = itoa(tDigit(e,0)),
        .XTVServerIPAddress = itoa(tDigit(e,0)),
        .descramblingFailureCount = 0,
        .pumpFailureCount = 0,
        .sessionSetupFailureCount = 0,
        .tuningFailureCount = 0,
        .status = (tDigit(e,2) == 1) ? PANMW_TRACKER_VodSessionStatus_Success : PANMW_TRACKER_VodSessionStatus_Failure
    };
    if (((tDigit(e,1)) & DESCRAMBLING_FAILURE) > 0)
        ev4.descramblingFailureCount = 1;
    if (((tDigit(e,1)) & PUMP_FAILURE) > 0)
        ev4.pumpFailureCount = 1;
    if (((tDigit(e,1)) & SESSION_SETUP_FAILURE) > 0)
        ev4.sessionSetupFailureCount = 1;
    if (((tDigit(e,1)) & TUNING_FAILURE) > 0)
        ev4.tuningFailureCount = 1;
    PANMW_TRACKER_ReportVodSession(&ev4);
    return;
}



