#include <stdlib.h>

#include "type.h"
#include "device.h"
#include "xtv1_037.h"

/* General includes */
#include "system_common.h"
#include "systemstring.h"
#include "systemlocator.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apiinit.h"
#include "apigui.h"
#include "apievent.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "apidbm.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apiprov.h"
#include "apicontext.h"
#include "apidld.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/*LPS*/
#include "lpsapi_util.h"

/* AppEngine */
#include "appbase.h"
#include "transportstream.h"
#include "istorage.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "corestubs.h"
#include "system.h"
#include "streamstate.h"
#ifdef FEATURE_ENABLE_HEP_SUPPORT
#include "appevent.h"
#endif /*FEATURE_ENABLE_HEP_SUPPORT*/
#include "parental.h"
#include "videoguard.h"

/* PPM */
#include "apippm.h"

#include "db_client_api.h"
#include "dp_api.h"
#include "service_api.h"

#include "ns_test_internal.h"

/*Interactive Headers*/
#include "appmgrintent.h"


/*****************************************************************************
 Defines
 ****************************************************************************/
#define DUMMY_CONTENT_IDENTIDIER        "Test_Content_ID"

/*****************************************************************************
 Global static varaibles
 ****************************************************************************/
extern SignalLockCallback f_test_tms_signal_lock_callback;
extern ServiceListUpdateClBk f_test_tms_servicelist_update_callback;
extern OFSFNCLBK f_test_tms_network_status_callback;
extern DBC_CallbackFunction f_test_tms_schedulelist_update_callback;
extern DBC_CallbackFunction f_test_tms_pf_update_callback;
extern PPM_API_NOTIFICATION_LISTENER f_test_tms_pps_event_callback;
extern APPMGRWebIntentRequestListener f_test_tms_on_intent_listener_callback;
extern TMSCAStatusHandler f_test_tms_ca_status_callback;
extern ItvLoadStartHandler f_test_tms_itv_start_hanlder;

/*****************************************************************************
 Function definitions
 ****************************************************************************/
void NS_TestUtil_SendSignalLockEvent(void)
{
    if(f_test_tms_signal_lock_callback)
        f_test_tms_signal_lock_callback(0, TUNING_STATUS_LOCKED) ;
    return;
}

void NS_TestUtil_SendSignalLostEvent(void)
{
    if(f_test_tms_signal_lock_callback)
        f_test_tms_signal_lock_callback(0, TUNING_STATUS_NOT_LOCKED) ;
    return;
}

void NS_TestUtil_SendServiceListUpdate(void)
{
    if(f_test_tms_servicelist_update_callback)
        f_test_tms_servicelist_update_callback(SOURCE_HOME_NETWORK,STATUS_SUCCESS,NIT_TABLE_ID_MASK | BAT_TABLE_ID_MASK) ;
    return;
}

void NS_TestUtil_SendNetworkConnectedEvent(void)
{
    PL_OFS_COMM_LINK_STATUS ofs_net_stat_pld = {0};

    ofs_net_stat_pld.conx_state = MODEM_IS_CONNECTED;
    if ( f_test_tms_network_status_callback )
        f_test_tms_network_status_callback(EV_OFS_COMM_LINK_STATUS,(void *)&ofs_net_stat_pld,sizeof(ofs_net_stat_pld));
    return;
}

void NS_TestUtil_SendNetworkNotConnectedEvent(void)
{
    PL_OFS_COMM_LINK_STATUS ofs_net_stat_pld = {0};

    ofs_net_stat_pld.conx_state = MODEM_NOT_CONNECTED;
    if ( f_test_tms_network_status_callback )
        f_test_tms_network_status_callback(EV_OFS_COMM_LINK_STATUS,(void *)&ofs_net_stat_pld,sizeof(ofs_net_stat_pld));
    return;
}

void NS_TestUtil_SendScheduleListUpdate(void)
{
    DBS_PL_APP_NEW_EIT_SCH_SUB_TABLE app_eitsch_payload = {0};

    app_eitsch_payload.service.service_id = 0xA6033;
    app_eitsch_payload.service.transport_stream_id = 0x1;
    app_eitsch_payload.service.original_network_id = 0xF6;
    app_eitsch_payload.days = DAYS_0_3;

    if(f_test_tms_schedulelist_update_callback)
        f_test_tms_schedulelist_update_callback(DP_API_INVALID_HANDLE, EVENT_DBS_EITSCH_UPDATED, (void *)&app_eitsch_payload ) ;
}

void NS_TestUtil_SendPFUpdate(void)
{
    DBS_PL_APP_NEW_EIT_SCH_SUB_TABLE app_eitsch_payload = {0};

    app_eitsch_payload.service.service_id = 0xA6033;
    app_eitsch_payload.service.transport_stream_id = 0x1;
    app_eitsch_payload.service.original_network_id = 0xF6;
    app_eitsch_payload.days = DAYS_0_3;

    if(f_test_tms_pf_update_callback)
        f_test_tms_pf_update_callback(DP_API_INVALID_HANDLE, EVENT_DBS_EITPF_UPDATED, (void *)&app_eitsch_payload ) ;
}

void NS_TestUtil_SendReminderNotification(void)
{
    PPM_API_NOTIFICATION_PAYLOAD rem_notification_pld = {0};
    rem_notification_pld.type = PPM_API_NOTIFICATION_TYPE_REMINDER;
    rem_notification_pld.payload.rem_payload.rem_notification_type = PPM_API_REMINDER_NOTIFICATION_TYPE_REMINDER;
    rem_notification_pld.payload.rem_payload.content_identifier = DUMMY_CONTENT_IDENTIDIER;
    if (f_test_tms_pps_event_callback)
    {
        f_test_tms_pps_event_callback(&rem_notification_pld);
    }
}

void NS_TestUtil_SendwebIntentNotification(void)
{
    char *json_str= "{\"action\":\"actionStr\",\"type\":\"typeStr\",\"data\":\"DataStr\"}";
    int json_len = strlen(json_str)+1;

    if (f_test_tms_on_intent_listener_callback)
    {
        f_test_tms_on_intent_listener_callback(json_str,json_len);
    }
    return;
}

void NS_TestUtil_SendCaStatusOSD4Event(void)
{
    if(f_test_tms_ca_status_callback)
        f_test_tms_ca_status_callback(0, APP_CA_MSG_SERVICE_BLOCKED);
    return;
}

void NS_TestUtil_SendCaStatusClearEvent(void)
{
    if(f_test_tms_ca_status_callback)
        f_test_tms_ca_status_callback(0, APP_CA_MSG_CLEAR);
    return;
}

void NS_TestUtil_SendItvTriggerEvent(void)
{
    if(f_test_tms_itv_start_hanlder)
        f_test_tms_itv_start_hanlder("file:/TestApp.fdr");
    return;
}
