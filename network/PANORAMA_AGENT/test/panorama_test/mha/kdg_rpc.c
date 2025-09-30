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
#include "systemtime.h"

#define PAN_TEST_PRINTF(...) DIAG_LOG_INFO(PanTestDiagSegment, (__VA_ARGS__))
#define PAN_TEST_ERR(...) DIAG_LOG_ERROR(PanTestDiagSegment, (__VA_ARGS__))

#define PAN_XMLRPC_PRINTF(...) printf("<XMLRPC server>:%s:%s:%u:", __FILE__, __FUNCTION__,__LINE__);printf(__VA_ARGS__);printf("\n")
#define XMLRPC_TRY(e) (e); if(envP->fault_occurred){PAN_TEST_ERR("****XMLRPC_FAILURE: %s", #e);goto __e;}(void)0
#define PAN_XMLRPC_CHK_ERR(...) if (envP->fault_occurred) { PAN_XMLRPC_PRINTF(__VA_ARGS__); goto __E;}(void)0

#define MHA_ATTR_DESC_ITEM(a) {a,#a}

DIAG_LOG_uiSegmentId_t	PanTestDiagSegment;

#define MHA_STUB_FIFO_NAME "./fifo_mw_stub"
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

bool MHA_MW_GetParamRespSpecificParam(const MHA_STUB_GetParamReq_t * req, PAN_PARAM_VAL* val);
void ReportVodEvent(uint32_t);


/*****************************************************************************************/

void ReportVodEvent(uint32_t e) 
{
}


bool MHA_MW_GetParamRespSpecificParam(const MHA_STUB_GetParamReq_t * req, PAN_PARAM_VAL* val)
{

    bool err = false;
    const char * paramName;
    bool found = true;

    DIAG_DECLARE_FUNCTION("MHA_MW_GetParamResp");

    /* handle generic params */
    if(req->param == PAN_PARAM_S_ACTIVE_LAN_IP){
        static char currentIpStr[32];
        if(PAN_TEST_UTILS_get_ip(SIOCGIFADDR, "eth0", currentIpStr)) {
            PANMW_M2P_Failure_Response(req->reqH, PANMW_STAT_FAILED_TO_RETRIVE_DATA);
            err = true;
        }
        val->string.buf = currentIpStr;
    }
    else if(req->param == PAN_PARAM_S_INFO_MANUFACTURER){
        val->string.buf = "ACME";
    }
    else if(req->param == PAN_PARAM_S_INFO_MANUFACTURER_OUI){
        static char*manufacturer_oui=NULL;
        if (NULL==manufacturer_oui)/* added to allow jungo to run multiple tests simultaniously */
        {
            manufacturer_oui=set_get_path_str(rg_conf, "manufacturer_oui");
            if (str_isempty(manufacturer_oui))
            {
                manufacturer_oui="44438";
            }
        }
        val->string.buf = manufacturer_oui;
    }

    else if(((paramName=DCF_GetParamName(req->param))!=NULL) &&
            !strcmp(paramName,"PAN_PARAM_S_HN_GATEWAY_MAC_ADDRESS"))
    {
        static char*macaddress=NULL;
        if (NULL==macaddress)/* added to allow jungo to run multiple tests simultaniously */
        {
            macaddress=set_get_path_str(rg_conf, "gateway_mac_address");
            if (str_isempty(macaddress))
            {
                macaddress="BA:DB:EE:FB:AD:BE:EF";
            }
        }
        val->string.buf = macaddress;
    }
    else if(req->param == PAN_PARAM_S_INFO_PRODUCT_CLASS){
        val->string.buf = "HD_PVR";
    }
    else if(req->param == PAN_PARAM_S_INFO_SERIAL_NUMBER){
     
        static char*serial_number=NULL;
        if (NULL==serial_number)
        {
            serial_number=set_get_path_str(rg_conf, "serial_number");
            if (str_isempty(serial_number))
            {
                serial_number="KDG_STB_444552224";
            }
        }
        val->string.buf = serial_number;
        }
    else{
        found = false;
    }
    return found;
}

PANMW_STAT PANMW_P2M_GetNumInstances(PAN_PARAM param, int32_t dimension, int32_t *pNumInstances)
{
    DIAG_DECLARE_FUNCTION("PANMW_P2M_GetNumInstances");
    if (PAN_PARAM_B_INFO_IN_STANDBY == param)
    {
        *pNumInstances = 1;
    }
    else
    {
        *pNumInstances = MW_STUB.defaults.num_instances;
    }
    PAN_TEST_PRINTF("num of instances = %d", *pNumInstances);
    return PANMW_STAT_OK;
}

extern void SYSTEMTIME_DB_CB(SYSTEMTIME_TIMEDATE systemtime, uint32_t user_tag);
void PANMW_TRACKER_ReportOSD(const PANMW_TRACKER_OSDData* data) { return; }
void PANMW_TRACKER_ReportRFTuningEvent(const PANMW_TRACKER_RFTuningEventData* data) { return; }
void PANMW_TRACKER_ReportRecord(const PANMW_TRACKER_RecordData* data) { return; }
void SYSTEMTIME_DB_CB(SYSTEMTIME_TIMEDATE systemtime, uint32_t user_tag) { return; }


