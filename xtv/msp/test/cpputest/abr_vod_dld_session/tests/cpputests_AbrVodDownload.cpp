#include "CppUTest/TestHarness.h"
#include "CppUTestExt/MockSupport.h"
#include <queue>
#include "x37_common.h"
#include "mor/x37_ctlg_proj.h"
#include "uplayer.h"

#include "cmediasessionmgr.hpp"
#include "cabrvoddldsession.hpp"
#include "apiofs.h"
#include "apievent.h"
#include "http_api.h"
#include "http_api_async.h"
#include "httpclient.h"

#include "sam.h"
#include "ABR.h"

#define TEST_CLIENT_ID (5)

extern void addProvLicUpdateExpectation(bool send_update_error, uint32_t error_status);
extern void  VWS_NWM_SetConnectionState(VWS_NWM_CONN_STATUS connection_state);
extern void AVCU_API_SetStreamInfo(uint32_t audio_streams, uint32_t subtitle_streams);

class ContentProperty
{
    public:
        ContentProperty(XCATALOG_PROP xcat_prop, EMD_PLANNER_PROP emd_prop, PVRDB_SQL_DATATYPE type)
        {
            property.pvr_property_id = emd_prop;
            property.property_value.integer_value = 0;
            element.num_of_properties = 1;
            element.content_property = &property;
        }

        ~ContentProperty() {}
        DP_CONTENT_PROPERTY property;
        DP_CONTENT_ELEMENT element;
};
std::queue<ContentProperty *> *content_properties;

static void TEST_SessionNotificationClBk(MSP_NOTIFY_PAYLOAD *payload)
{
    mock().actualCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", payload->identifier)
        .withParameter("reason", payload->reason)
        .withParameter("data", payload->data);
}


TEST_GROUP(AbrVodDownload)
{
    void setup()
    {
        content_properties = new std::queue<ContentProperty *>;

       (CMediaSessionMgr::GetInstance ())->Init ();

        MSP_MODE msp_mode = E_MSP_MODE_AUTOMATIC;
        CHECK_EQUAL(MSP_STATUS_OK, MSP_SetProperty(E_MSP_PROP_MODE, (void*)&(msp_mode)));
 
        // Notify modem status as connected.
        PL_OFS_COMM_LINK_STATUS payload;
        payload.conx_state = MODEM_IS_CONNECTED;
        (CMediaSessionNWMonitor::GetInstance ())->OFSNotifyFunc(EV_OFS_COMM_LINK_STATUS, &payload, sizeof(PL_OFS_COMM_LINK_STATUS));

        // Notify time available.
        MEDIA_SESSION_EVENT sessionEvent;
        sessionEvent.src_type = E_EVENT_SRC_TYPE_INTERNAL;
        sessionEvent.event = E_MSP_EVENT_TIME_AVAILABLE;
        sessionEvent.sess_handle = INVALID_HANDLE_VALUE;
        sessionEvent.data = E_MSP_EVENT_TIME_AVAILABLE;
        sessionEvent.payload = NULL;
        (CMediaSessionMgr::GetInstance ())->ProcessEvents (&sessionEvent);

        // Notify ethernet status as connected.
        sessionEvent.src_type = E_EVENT_SRC_TYPE_INTERNAL;
        sessionEvent.event = E_MSP_EVENT_ETHERNET_CONNECTED;
        sessionEvent.sess_handle = INVALID_HANDLE_VALUE;
        sessionEvent.data = E_MSP_EVENT_ETHERNET_CONNECTED;
        sessionEvent.payload = NULL;
        (CMediaSessionMgr::GetInstance ())->ProcessEvents (&sessionEvent);

        // Notify PVR mode.
        sessionEvent.src_type = E_EVENT_SRC_TYPE_INTERNAL;
        sessionEvent.event = E_MSP_EVENT_XINIT_MODE_CHANGE;
        sessionEvent.sess_handle = INVALID_HANDLE_VALUE;
        sessionEvent.data = XINIT_MODE_FULL_PVR;
        sessionEvent.payload = NULL;
        (CMediaSessionMgr::GetInstance ())->ProcessEvents (&sessionEvent);

        MSP_RegNotifyFunc(MSP_CLIENT_ID_ALL, NULL, NULL, TEST_SessionNotificationClBk);
    }

    void teardown()
    {
        while (content_properties->size() > 0)
        {
            ContentProperty *property = content_properties->front();
            delete property;
            content_properties->pop();
        }
        delete content_properties;

        MSP_RegNotifyFunc(MSP_CLIENT_ID_ALL, NULL, NULL, NULL);

        mock().removeAllComparatorsAndCopiers();
        mock().checkExpectations();
        mock().clear();
    }
};

class DBP_CONTENT_ELEMENT_Comparator : public MockNamedValueComparator
{
public:
    virtual bool isEqual(const void* object1, const void* object2)
    {
        const DP_CONTENT_ELEMENT *content_element[2] = { (const DBP_CONTENT_ELEMENT *)object1, (const DBP_CONTENT_ELEMENT *)object2 };

        return (
            (content_element[0]->num_of_properties == content_element[1]->num_of_properties) &&
            (content_element[0]->content_property[0].pvr_property_id == content_element[1]->content_property[0].pvr_property_id)
        );
    }

    virtual SimpleString valueToString(const void* object)
    {
        const DBP_CONTENT_ELEMENT *content_element = (const DBP_CONTENT_ELEMENT *)object;
        SimpleString num_of_properties = StringFrom(content_element->num_of_properties);
        SimpleString property_id = StringFrom(content_element->content_property[0].pvr_property_id);

        return num_of_properties + " Property ID: " + property_id;
    }
};


class AVCU_API_SESSION_CREATION_INFO_Copier : public MockNamedValueCopier
{
public:
    virtual void copy(void* out, const void* in)
    {
        *(AVCU_API_SESSION_CREATION_INFO*)out = *(const AVCU_API_SESSION_CREATION_INFO*)in;
    }
};

void ExpectOneCall_GetDPProperty(XCATALOG_PROP xcat_prop, ULONG emd_prop)
{

    if (xcat_prop != XCATALOG_PROP_ILLEGAL)
    {
        mock()
            .expectOneCall("DP_DB_GetPropertyID")
            .withParameter("db_type", PVRDB_DB_TYPE_PLANNER)
            .withParameter("xtv_property_id", xcat_prop)
            .andReturnValue(emd_prop);
    }

    mock()
        .expectOneCall("DP_DB_GetSQLDataType")
        .withParameter("db_type", PVRDB_DB_TYPE_PLANNER)
        .withParameter("indx", emd_prop);
}

void ExpectOneCall_SetDPProperty(XCATALOG_PROP xcat_prop, EMD_PLANNER_PROP emd_prop, PVRDB_SQL_DATATYPE type)
{
    ContentProperty *content = new ContentProperty(xcat_prop, emd_prop, type);

    content_properties->push(content);

    ExpectOneCall_GetDPProperty(xcat_prop, emd_prop);

    mock()
        .expectOneCall("DP_DB_UpdateContent")
        .withParameter("db_type", PVRDB_DB_TYPE_PLANNER)
        .withParameter("num_of_contents", 1)
        .withParameterOfType("DBP_CONTENT_ELEMENT", "update_content_element", (const void *)&content->element)
        .andReturnValue(DP_API_STATUS_OK);
}

void ExpectOneCall_AvcuSessionCreation(SYSTEMLOCATOR_Handle *handle, AVCU_API_SESSION_CREATION_INFO *sessionInfo)
{

    mock()
        .expectOneCall("PVR_CreateTransferDirectory")
        .withParameter("prog_id", 255)
        .ignoreOtherParameters()
        .andReturnValue(0);

    mock()
        .expectOneCall("SYSTEMLOCATOR_CreateEmpty")
        .withParameter("protocol", SYSTEMLOCATOR_PROTOCOL_URI)
        .withParameter("type", SYSTEMLOCATOR_TYPE_URI_RESOURCE)
        .withOutputParameterReturning("handle", handle, sizeof(SYSTEMLOCATOR_Handle))
        .andReturnValue(SYSTEMLOCATOR_STATUS_OK);

    mock()
        .expectOneCall("SYSTEMLOCATOR_SetStringProperty")
        .withParameter("handle", *handle)
        .withParameter("property_id", SYSTEMLOCATOR_PROPID_S_URI)
        .ignoreOtherParameters()
        .andReturnValue(SYSTEMLOCATOR_STATUS_OK);

    mock()
        .expectOneCall("SYSTEMLOCATOR_CreateEmpty")
        .withParameter("protocol", SYSTEMLOCATOR_PROTOCOL_URI)
        .withParameter("type", SYSTEMLOCATOR_TYPE_FILE)
        .withOutputParameterReturning("handle", handle, sizeof(SYSTEMLOCATOR_Handle))
        .andReturnValue(SYSTEMLOCATOR_STATUS_OK);

    mock()
        .expectOneCall("SYSTEMLOCATOR_SetStringProperty")
        .withParameter("handle", *handle)
        .withParameter("property_id", SYSTEMLOCATOR_PROPID_S_FILE)
        .ignoreOtherParameters()
        .andReturnValue(SYSTEMLOCATOR_STATUS_OK);


    mock()
        .expectOneCall("SYSTEMLOCATOR_GetStringProperty")
        .withParameter("handle", *handle)
        .withParameter("property_id", SYSTEMLOCATOR_PROPID_S_URI)
        .withParameter("max_size", IP_DEFS_MAX_HTTP_URL_LEN)
        .ignoreOtherParameters()
        .andReturnValue(SYSTEMLOCATOR_STATUS_OK);

    mock()
        .expectOneCall("SYSTEMLOCATOR_Delete")
        .withParameter("handle", *handle)
        .andReturnValue(SYSTEMLOCATOR_STATUS_OK);

    mock()
        .expectOneCall("AVCU_API_CreateSession")
        .withParameter("sourceType", AVCU_API_SOURCE_TYPE_DOWNLOAD)
        .withParameter("numStreams", 0)
        .withParameter("cbListener", NULL)
        .withParameter("streamInfo", NULL)
        .withOutputParameterOfTypeReturning("AVCU_API_SESSION_CREATION_INFO","sessionInfo", sessionInfo)
        .andReturnValue(AVCU_API_STATUS_OK);
}

void ExpectOneCall_AvcuContextCreation(AVCU_API_CONTEXT_HANDLE *p_context_handle)
{

    mock()
        .expectOneCall("AVCU_API_InitParameterBag")
        .ignoreOtherParameters()
        .andReturnValue(AVCU_API_STATUS_OK);

    mock()
        .expectOneCall("AVCU_API_SetParameterBagUserData")
        .ignoreOtherParameters()
        .andReturnValue(AVCU_API_STATUS_OK);

    mock()
        .expectOneCall("AVCU_API_SetParameterBagDownloadEventNotifyFunc")
        .ignoreOtherParameters()
        .andReturnValue(AVCU_API_STATUS_OK);

    mock()
        .expectOneCall("AVCU_API_SetParameterBagStatisticsNotifyFunc")
        .ignoreOtherParameters()
        .andReturnValue(AVCU_API_STATUS_OK);

    mock()
        .expectOneCall("AVCU_API_SetParameterBagAssetInfoNotifyFunc")
        .ignoreOtherParameters()
        .andReturnValue(AVCU_API_STATUS_OK);

    mock()
        .expectOneCall("AVCU_API_CreateContext")
        .withOutputParameterReturning("p_context_handle", p_context_handle, sizeof(AVCU_API_CONTEXT_HANDLE))
        .ignoreOtherParameters()
        .andReturnValue(AVCU_API_STATUS_OK);

    mock()
        .expectOneCall("AVCU_API_SetSpeed")
        .withParameter("handle", *p_context_handle)
        .withParameter("speed", AVCU_API_SPEED_PLAY)
        .andReturnValue(AVCU_API_STATUS_OK);

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("reason", E_MSP_NOTIFY_SESSION_STARTED)
        .ignoreOtherParameters();
}

void ExpectOneCall_CdmInstanceCreation(AVCU_CDM_API_INSTANCE_HANDLE *cdm_instance_handle, uint32_t session_handle)
{
    mock()
        .expectOneCall("AVCU_CDM_API_CreateInstance")
        .withParameter("avcuSessionHandle", session_handle)
        .withOutputParameterReturning("pCdmInstanceHandle", cdm_instance_handle, sizeof(*cdm_instance_handle))
        .andReturnValue(AVCU_CDM_API_STATUS_OK);

    mock()
        .expectOneCall("AVCU_CDM_API_SetAVCUSession")
        .withParameter("cdmInstanceHandle", *cdm_instance_handle)
        .withParameter("avcuSessionHandle", session_handle)
        .andReturnValue(AVCU_CDM_API_STATUS_OK);

    mock()
        .expectOneCall("AVCU_CDM_API_RegisterSessionCallback")
        .withParameter("cdmInstanceHandle", *cdm_instance_handle)
        .ignoreOtherParameters()
        .andReturnValue(AVCU_CDM_API_STATUS_OK);
}


void ExpectOneCall_AvcuCdmSessionContextDeletion(AVCU_API_CONTEXT_HANDLE *p_context_handle, 
	                                          AVCU_CDM_API_INSTANCE_HANDLE *cdm_instance_handle, uint32_t sessionHandle)
{
    mock()
        .expectOneCall("AVCU_API_DestroyContext")
        .withParameter("handle", *p_context_handle)
        .andReturnValue(AVCU_API_STATUS_OK);

    mock()
        .expectOneCall("AVCU_API_DestroySession")
        .withParameter("sessionHandle", sessionHandle)
        .andReturnValue(AVCU_API_STATUS_OK);

    mock()
        .expectOneCall("AVCU_CDM_API_DestroyInstance")
        .withParameter("cdmInstanceHandle", *cdm_instance_handle)
        .andReturnValue(AVCU_CDM_API_STATUS_OK);
}

void ExpectOneCall_GetVwsServerPort(SYSTEMCONFIG_HANDLE *cfg_handle, uint32_t *vws_server_port)
{
    mock()
        .expectOneCall("SYSTEMCONFIG_OpenFile")
        .withOutputParameterReturning("handle", cfg_handle, sizeof(SYSTEMCONFIG_HANDLE))
        .ignoreOtherParameters()        
        .andReturnValue(SYSTEMCONFIG_STATUS_OK);

    mock()
        .expectOneCall("SYSTEMCONFIG_GetIntegerValue")
        .withParameter("handle", *cfg_handle)
        .withOutputParameterReturning("value", vws_server_port, sizeof(*vws_server_port))
        .ignoreOtherParameters()        
        .andReturnValue(SYSTEMCONFIG_STATUS_OK);
}

void ExpectOneCall_CreateSession(MEDIA_SESSION_HANDLE *sess_handle,
                                      AVCU_API_CONTEXT_HANDLE *avcu_context_handle, AVCU_CDM_API_INSTANCE_HANDLE *instance_handle,
                                      AVCU_API_SESSION_CREATION_INFO *avcu_session_info,
                                      SESSION_CONTEXT_HANDLE *context_handle,
                                      XRCM_JOB_HANDLE *job_handle)
{
    SESSION_CONTEXT_HANDLE session_context_handle;
    MEDIA_SESSION_HANDLE session_handle;
    SESSION_INIT_INFO session_init_info = {};

    session_init_info.session_type = E_ABR_VOD_DLD_MEDIA_SESSION;
    session_init_info.type.abr_vod_dld.config_info  = IGNORE_PREV_XFER_ON_START_FLAG;
    session_init_info.type.abr_vod_dld.start_type   = E_SESSION_START_TYPE_IMMEDIATE;
    session_init_info.type.abr_vod_dld.queue_option = E_SESSION_ADD_TO_TOP;
    session_init_info.type.abr_vod_dld.prog_id      = 0xFF;

    MSP_RegNotifyFunc(MSP_CLIENT_ID_ALL, NULL, NULL, TEST_SessionNotificationClBk);

    CHECK_EQUAL(MSP_STATUS_OK, MSP_CreateSessionContextHandle ((UCHAR *)"ABR-VOD-DLD", &session_context_handle));

    ExpectOneCall_GetDPProperty(E_XCATALOG_PROP_BOOKING_CLIENT_ID, EMD_PLANNER_PROP_BOOKING_CLIENT_ID);

    // expect one call for RCM create job.
    mock()
        .expectOneCall("RCM_CreateJob")
        .withOutputParameterReturning("p_handle", job_handle, sizeof(XRCM_JOB_HANDLE))
        .ignoreOtherParameters();

    ExpectOneCall_GetDPProperty(E_XCATALOG_PROP_CONTENT_SRC_URL, EMD_PLANNER_PROP_CONTENT_SRC_URL);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_TYPE, EMD_PLANNER_PROP_MSP_SESSION_TYPE, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS, EMD_PLANNER_PROP_MSP_SESSION_CONFIG_OPTIONS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_LIST_POSITION, EMD_PLANNER_PROP_MSP_LIST_POSITION, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_STATE, EMD_PLANNER_PROP_MSP_SESSION_STATE, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_LIST_POSITION, EMD_PLANNER_PROP_MSP_LIST_POSITION, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED, EMD_PLANNER_PROP_MSP_IS_SESSION_TO_BE_STARTED, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED, EMD_PLANNER_PROP_MSP_IS_SESSION_TO_BE_STARTED, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_BOOKING_STATUS, EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);

    SYSTEMLOCATOR_Handle handle = 0x12345678;
    AVCU_API_SESSION_CREATION_INFO sessionInfo = {0xdeadbeaf, 0, 0, 0, handle, handle};

    ExpectOneCall_AvcuSessionCreation(&handle, &sessionInfo);

    // avcu/cdm
    AVCU_CDM_API_INSTANCE_HANDLE cdm_instance_handle = 0xaabbccdd;

    ExpectOneCall_CdmInstanceCreation(&cdm_instance_handle, sessionInfo.sessionHandle);

    AVCU_API_CONTEXT_HANDLE p_context_handle = 0x12345678;

    ExpectOneCall_AvcuContextCreation(&p_context_handle);

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_STATE, EMD_PLANNER_PROP_MSP_SESSION_STATE, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON, EMD_PLANNER_PROP_SUSPENDED_REASON_CODE, SQL_DATATYPE_INTEGER);

   // Create and start the session as there is no ongoing session.
    CHECK_EQUAL(MSP_STATUS_OK, MSP_CreateSession (&session_init_info, session_context_handle, &session_handle));

    MEDIA_SESSION_STATE session_state = E_SESSION_STATE_UNDEF;
    CAbrVodDldSession *vodDldSession =  reinterpret_cast<CAbrVodDldSession*>(session_handle);

    // check session is active.
    CHECK_EQUAL(MSP_STATUS_OK, vodDldSession->GetProperty(E_SESSION_PROP_STATE, (void*)&session_state));
    CHECK_EQUAL(session_state, E_SESSION_STATE_ACTIVE);

    // properties updated in session started notification.     
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_BOOKING_STATUS, EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);

    CAbrVodDldSession::AvcuDownloadEventNotifyHandler((void*)session_handle, p_context_handle, AVCU_API_DOWNLOAD_EVENT_TYPE_STARTED, 0);

    *sess_handle = session_handle;
    *avcu_context_handle = p_context_handle;
    *instance_handle = cdm_instance_handle;
    *avcu_session_info = sessionInfo;
    *context_handle = session_context_handle;
}


void ExpectOneCall_StopSession(MEDIA_SESSION_HANDLE session_handle,
                                      AVCU_API_CONTEXT_HANDLE p_context_handle, AVCU_CDM_API_INSTANCE_HANDLE cdm_instance_handle,
                                      AVCU_API_SESSION_CREATION_INFO sessionInfo,
                                      SESSION_CONTEXT_HANDLE session_context_handle)
{
    MEDIA_SESSION_STATE session_state = E_SESSION_STATE_UNDEF;
    CAbrVodDldSession *vodDldSession =  reinterpret_cast<CAbrVodDldSession*>(session_handle);

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON, EMD_PLANNER_PROP_SUSPENDED_REASON_CODE, SQL_DATATYPE_INTEGER);

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_AvcuCdmSessionContextDeletion(&p_context_handle, &cdm_instance_handle, sessionInfo.sessionHandle);
    	
    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_STOPPED)
        .ignoreOtherParameters();

   // session state updated to suspended
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_STATE, EMD_PLANNER_PROP_MSP_SESSION_STATE, SQL_DATATYPE_INTEGER);

    CHECK_EQUAL(MSP_STATUS_OK, MSP_StopSession (session_handle));

    // check session is suspended.
    CHECK_EQUAL(MSP_STATUS_OK, vodDldSession->GetProperty(E_SESSION_PROP_STATE, (void*)&session_state));
    CHECK_EQUAL(session_state, E_SESSION_STATE_SUSPENDED);

    //destory session handling
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON, EMD_PLANNER_PROP_SUSPENDED_REASON_CODE, SQL_DATATYPE_INTEGER);
    // session state updated to completed
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_STATE, EMD_PLANNER_PROP_MSP_SESSION_STATE, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_LIST_POSITION, EMD_PLANNER_PROP_MSP_LIST_POSITION, SQL_DATATYPE_INTEGER);

    mock()
        .expectOneCall("DBP_MiscAction")
        .withParameter("action", DBP_MISC_ACTION_XCATALOG_DELETE_ITEM)
        .withParameter("p_data", (void*)255)
        .andReturnValue(DP_API_STATUS_OK);

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_DESTROYED)
        .ignoreOtherParameters();

    CHECK_EQUAL(MSP_STATUS_OK, MSP_DestroySession (session_handle, E_SESSION_DESTROY_REMOVE_HISTORY));
    CHECK_EQUAL(MSP_STATUS_OK, MSP_DestroyContext(session_context_handle));
}

void ExpectOneCall_ProvReq(MEDIA_SESSION_HANDLE session_handle, bool is_trigger_prov_req, bool is_expect_internal_error = false)
{
    // provisioning request.
    MDRM_API_REQUEST_HANDLE mdrm_request_handle = 0xbbccffee;
    AVCU_CDM_API_DECRYPTER_HANDLE cdm_decrypter_handle = 0xaabbccdd;
    uintptr_t user_tag = (uintptr_t)session_handle;

    if (!is_expect_internal_error)
    {
        mock()
            .expectOneCall("MDRM_API_PerformRequest")
            .withParameter("user_tag", user_tag)
            .withOutputParameterReturning("request_handle", &mdrm_request_handle, sizeof(mdrm_request_handle))
            .ignoreOtherParameters()
            .andReturnValue(0);
    }
    else
    {
        mock()
            .expectOneCall("MDRM_API_PerformRequest")
            .withParameter("user_tag", user_tag)
            .withOutputParameterReturning("request_handle", &mdrm_request_handle, sizeof(mdrm_request_handle))
            .ignoreOtherParameters()
            .andReturnValue(1);
    }

    if (is_trigger_prov_req)
    {
        const char* prov_request = "This is provisioning request data";
        uint32_t payload_size = strlen(prov_request);

        CAbrVodDldSession::AvcuDownloadCdmEventCallback(cdm_decrypter_handle,
                                                    (const void *)session_handle, AVCU_CDM_API_EventType_ProvisionMessage, (const uint8_t *)prov_request, (payload_size));
    }
}

void ExpectOneCall_ReserveDiskSpace(RCM_BATCH_UPDATE_HANDLE *rcm_batch_handle , XRCM_JOB_HANDLE rcm_job_handle, bool is_return_error)
{
    mock()
        .expectOneCall("RCM_BeginBatchUpdate")
        .withOutputParameterReturning("p_handle", rcm_batch_handle, sizeof(RCM_BATCH_UPDATE_HANDLE))
        .ignoreOtherParameters();

    mock()
        .expectOneCall("RCM_UpdateJob")
        .withParameter("handle", *rcm_batch_handle)
        .withParameter("job", rcm_job_handle)
        .ignoreOtherParameters();

    mock()
        .expectOneCall("RCM_EndBatchUpdate")
        .withParameter("handle", *rcm_batch_handle);

    if (!is_return_error)
    {
        mock()
            .expectOneCall("RCM_AssignJobResources")
            .withParameter("job", rcm_job_handle)
            .andReturnValue(0);
    }
    else
    {
        mock()
            .expectOneCall("RCM_AssignJobResources")
            .withParameter("job", rcm_job_handle)
            .andReturnValue(1);
    }
}

void ExpectOneCall_FreeDiskSpace(RCM_BATCH_UPDATE_HANDLE *rcm_batch_handle , XRCM_JOB_HANDLE rcm_job_handle, bool is_return_error)
{
    mock()
        .expectOneCall("RCM_GetJobInfo")
        .withParameter("job", rcm_job_handle)
        .ignoreOtherParameters();

    mock()
        .expectOneCall("RCM_BeginReleasing")
        .withParameter("job", rcm_job_handle)
        .ignoreOtherParameters();

    if (!is_return_error)
    {
        mock()
            .expectOneCall("RCM_ResourcesReleased")
            .withParameter("job", rcm_job_handle)
            .andReturnValue(0);
    }
    else
    {
        mock()
            .expectOneCall("RCM_ResourcesReleased")
            .withParameter("job", rcm_job_handle)
            .andReturnValue(1);
    }
}

void ExpectOneCall_ProvResp(MEDIA_SESSION_HANDLE session_handle, MDRM_API_STATUS mdrm_api_status, bool is_send_error, bool is_expect_prov_resp)
{

    MDRM_API_REQUEST_HANDLE mdrm_request_handle = 0xbbccffee;
    AVCU_CDM_API_DECRYPTER_HANDLE cdm_decrypter_handle = 0xaabbccdd;
    MDRM_API_RESPONSE response;
    MDRM_API_PROVISIONING_PARAMS prov_params;
    MDRM_API_REQ_RESP_PARAM params;
    uint32_t payload_size;

    const void *userData = (const void*)session_handle;
    const char* prov_resp;

    if (mdrm_api_status == MDRM_API_STATUS_BAD_REQUEST)
    {
        prov_resp = "Bad request";
        params.param_type = MDRM_API_PARAM_TYPE_S_ERROR_TEXT;
        params.param.error_text = (char*)prov_resp;
        prov_params.number_of_params = 1;
        response.response.provisionin_params = &prov_params;
        response.response.provisionin_params->params = &params;
        payload_size = strlen(prov_resp);
    }
    else if (mdrm_api_status == MDRM_API_STATUS_REQUEST_TIMEOUT)
    {
        response.response.provisionin_params = NULL;
        payload_size = 0;
    }
    else
    {
        prov_resp = "This is provisioning response";
        params.param.provisionResponseData = (char*)prov_resp;
        params.param_type = MDRM_API_PARAM_TYPE_S_PROVISIONING_DATA;
        prov_params.number_of_params = 1;
        response.response.provisionin_params = &prov_params;
        response.response.provisionin_params->params = &params;
        payload_size = strlen(prov_resp);
    }

    if (is_expect_prov_resp)
    {
        mock()
            .expectOneCall("AVCU_CDM_API_ProvisionResponseUpdate")
            .withParameter("cdmDecrypterHandle", cdm_decrypter_handle)
            .withParameter("userData", userData)
            .andReturnValue(AVCU_CDM_API_STATUS_OK);
    }

    mock()
        .expectOneCall("MDRM_API_DestroyRequest")
        .withParameter("request_handle", mdrm_request_handle)
        .andReturnValue(MDRM_API_STATUS_OK);
 
    response.status = mdrm_api_status;
    response.request_type = MDRM_API_REQUEST_TYPE_PROVISIONING_REQUEST;
    response.user_tag = session_handle;
    response.request_handle = mdrm_request_handle;

    CAbrVodDldSession::AvcuDownloadMdrmRespCallback(&response);
}


void ExpectOneCall_AuthLicReq(MEDIA_SESSION_HANDLE session_handle, bool is_auth_fatal_error, bool is_send_lic_req, bool is_expect_internal_error = false)
{
   // license request
    const char* lic_request_data = "This is license request data";
    uint32_t payload_size = strlen(lic_request_data);

    // expect vws server port read
    SYSTEMCONFIG_HANDLE cfg_handle = 0xddccbbaa;

    uint32_t vws_server_port = 8080;
    ExpectOneCall_GetVwsServerPort(&cfg_handle, &vws_server_port);

    // expect download ID property
    ExpectOneCall_GetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DOWNLOAD_ID);

    // expect file close
    mock()
        .expectOneCall("SYSTEMCONFIG_CloseFile")
        .withParameter("handle", cfg_handle)
        .andReturnValue(SYSTEMCONFIG_STATUS_OK);

    // expect http Init
    mock()
        .expectOneCall("HTTPCLIENT_API_Initialise")
        .andReturnValue(0);

    // expect http async request.
    HTTP_API_Handle_t *http_session_handle;

    if (!is_auth_fatal_error)
    {
        http_session_handle = (void*)0xaabbccdd;
    }
    else
    {
        http_session_handle = (void*)0xaaaaaaaa;
    }

    if (!is_expect_internal_error)
    {
        mock()
            .expectOneCall("HTTPCLIENT_API_SendAsyncRequest")
            .withParameter("requestMethod", HTTP_REQUEST_METHOD_GET)
            .withParameter("user_data", (unsigned long long int)session_handle)
            .withParameter("req_header_options", (void*)NULL)
            .withParameter("req_header_options_len", 0)
            .withOutputParameterReturning("session_handle", &http_session_handle, sizeof(http_session_handle))
            .andReturnValue(0);
    }
    else
    {
        mock()
            .expectOneCall("HTTPCLIENT_API_SendAsyncRequest")
            .withParameter("requestMethod", HTTP_REQUEST_METHOD_GET)
            .withParameter("user_data", (unsigned long long int)session_handle)
            .withParameter("req_header_options", (void*)NULL)
            .withParameter("req_header_options_len", 0)
            .withOutputParameterReturning("session_handle", &http_session_handle, sizeof(http_session_handle))
            .andReturnValue(1);
    }

    if (is_send_lic_req)
    {
        AVCU_CDM_API_DECRYPTER_HANDLE cdm_decrypter_handle = 0xaabbccdd;
        CAbrVodDldSession::AvcuDownloadCdmEventCallback(cdm_decrypter_handle,
                                                    (const void *)session_handle, AVCU_CDM_API_EventType_KeyMessage, (const uint8_t *)lic_request_data, (payload_size));
    }

}

void ExpectOneCall_AuthLicResp(MEDIA_SESSION_HANDLE session_handle,
	              HTTP_API_ASYNC_Event_t async_api_event, MDRM_API_STATUS mdrm_api_status,
                     bool is_send_auth_resp, bool is_expect_lic_req, bool is_send_lic_resp, bool is_auth_fatal_error,
                     bool is_expect_lic_resp_to_cdm, bool is_expect_internal_error = false)
{
   // trigger http write call back with drm token data - chunk 1
    const char *drm_blob = "{""expirationDateTime"": ""2019-01-12 T 13:29:18.987Z"", ""drmProperties"": {""blob"": ""contentType=DVOD&AssetId=c859b59c-4618-4571-a592-55859c931f88&AuthToken=AAAAQAAAAL0AAABgAAAAGgAAAGEAAAACAAIAAABjAAAACACwJSkAsM3pAAAAcAAAAJMCAQAAAAaMHfoIMScukvOgNyZku4aK9aoBD5MOb44wWIUgP09OS8UET0fUK/XYM4esZTYBS7AyuKOI1ZGLzUAu++GgHFYw9fm4uQltvGR6ruMvY1AdNm+Cby9J3Si63cBVJ560ALbBQ8Z+a1DtJ+shxj/lTWC/Gjj6JMvuuZAKYncTFnUNlQBpvno+z7kyLjKlURk=""}}";
    uint32_t payload_size = (strlen(drm_blob) + 1);
    // expect http async request.
    HTTP_API_Handle_t *http_session_handle;
    MDRM_API_REQUEST_HANDLE mdrm_request_handle = 0xbbccffee;
    AVCU_CDM_API_DECRYPTER_HANDLE cdm_decrypter_handle = 0xaabbccdd;
    MDRM_API_RESPONSE response;
    MDRM_API_LICENSE_PARAMS lic_params;
    MDRM_API_REQ_RESP_PARAM params[2];
    const void *userData = (const void*)session_handle;

    if (!is_auth_fatal_error)
    {
        http_session_handle = (void*)0xaabbccdd;
    }
    else
    {
        http_session_handle = (void*)0xaaaaaaaa;
    }

    if (is_send_auth_resp)
    {
        CAbrVodDldSession::HttpWriteCallback((const char *)drm_blob, (size_t) payload_size, 1, (void *)session_handle);
    }

    // download complete
    // expect http session destory
    if (async_api_event == HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED)
    {
        // http response code is only read if download is succeeded.
        mock()
            .expectOneCall("HTTP_API_GetInfo")
            .withParameter("handle", http_session_handle)
            .withParameter("info", HTTP_API_INFO_RESPONSE_CODE)
            .andReturnValue(HTTP_API_E_OK);
    }

    mock()
        .expectOneCall("HTTP_API_SessionDestroy")
        .withParameter("session_handle", http_session_handle);

    if (is_expect_lic_req)
    {
        // send license request
        uintptr_t user_tag = (uintptr_t)session_handle;

        if (!is_expect_internal_error)
        {
            mock()
                .expectOneCall("MDRM_API_PerformRequest")
                .withParameter("user_tag", user_tag)
                .withOutputParameterReturning("request_handle", &mdrm_request_handle, sizeof(mdrm_request_handle))
                .ignoreOtherParameters()
                .andReturnValue(0);
        }
        else
        {
            mock()
                .expectOneCall("MDRM_API_PerformRequest")
                .withParameter("user_tag", user_tag)
                .withOutputParameterReturning("request_handle", &mdrm_request_handle, sizeof(mdrm_request_handle))
                .ignoreOtherParameters()
                .andReturnValue(1);
        }
    }

    if (is_expect_lic_resp_to_cdm)
    {
        // in case of retry, we need not update license reposnse to CDM.
        mock()
            .expectOneCall("AVCU_CDM_API_MediaKeyUpdate")
            .withParameter("cdmDecrypterHandle", cdm_decrypter_handle)
            .withParameter("userData", userData)
            .andReturnValue(AVCU_CDM_API_STATUS_OK);
    }

    CAbrVodDldSession::HttpAsyncNotificationCallback((HTTP_API_Handle_t *)http_session_handle,
                                                  async_api_event, 0, (void *)session_handle);

    if (is_send_lic_resp)
    {
        // generate license data and license expiry in license response.
        const char* license_resp;
        const char* license_expiry;

        if (mdrm_api_status == MDRM_API_STATUS_BAD_REQUEST)
        {
            license_resp = "1001";
            lic_params.number_of_params = 1;
            lic_params.params = &params[0];
            response.response.license_response = &lic_params;
            params[0].param_type = MDRM_API_PARAM_TYPE_S_ERROR_TEXT;
            params[0].param.error_text = (char*)license_resp;
            response.response.license_response->params = &params[0];
        }
        else if (mdrm_api_status == MDRM_API_STATUS_REQUEST_TIMEOUT)
        {
            response.response.license_response = NULL;
        }
        else
        {
            license_resp = "This is license response";
            license_expiry = "2019-02-20T13:13:00Z";
            lic_params.number_of_params = 2;
            response.response.license_response = &lic_params;
            params[0].param_type = MDRM_API_PARAM_TYPE_S_LICENSE_DATA;
            params[0].param.licenseData = (char*)license_resp;
            params[1].param_type = MDRM_API_PARAM_TYPE_S_LICENSE_EXPIRY;
            params[1].param.licenseExpiry = (char*)license_expiry;
            response.response.license_response->params = &params[0];
            ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_EXPIRATION_TIME, EMD_PLANNER_PROP_EXPIRATION_TIME, SQL_DATATYPE_INTEGER);
        }

        response.status = mdrm_api_status;
        response.request_type = MDRM_API_REQUEST_TYPE_LICENSE_REQUEST;
        response.user_tag = session_handle;
        response.request_handle = mdrm_request_handle;

        mock()
            .expectOneCall("MDRM_API_DestroyRequest")
            .withParameter("request_handle", mdrm_request_handle)
            .andReturnValue(MDRM_API_STATUS_OK);

        CAbrVodDldSession::AvcuDownloadMdrmRespCallback(&response);
    }
}


TEST(AbrVodDownload, DownloadProgress)
{
    MEDIA_SESSION_HANDLE session_handle;
    AVCU_API_CONTEXT_HANDLE p_context_handle;
    MEDIA_SESSION_EVENT session_event;
    AVCU_CDM_API_INSTANCE_HANDLE cdm_instance_handle;
    AVCU_API_SESSION_CREATION_INFO sessionInfo;
    MEDIA_SESSION_STATE session_state = E_SESSION_STATE_UNDEF;
    SESSION_CONTEXT_HANDLE session_context_handle;
    DBP_CONTENT_ELEMENT_Comparator content_element_comparator;
    AVCU_API_SESSION_CREATION_INFO_Copier avcu_api_session_creation_info_copier;

    mock().installCopier("AVCU_API_SESSION_CREATION_INFO", avcu_api_session_creation_info_copier);
    mock().installComparator("DBP_CONTENT_ELEMENT", content_element_comparator);

    XRCM_JOB_HANDLE  job_handle = 0xdeadbeef;
    ExpectOneCall_CreateSession(&session_handle, &p_context_handle, &cdm_instance_handle, &sessionInfo, &session_context_handle, &job_handle);

    CAbrVodDldSession *vodDldSession =  reinterpret_cast<CAbrVodDldSession*>(session_handle);

    //download progress notification handling
     ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

     AVCU_API_STATISTICS statistics = {0};
     statistics.abr.downloadProgressPercentage = 1U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 5%
     statistics.abr.downloadProgressPercentage = 5U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

    // download progress notification 5%, this time it will not be written to the database as it is same as current value.
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

    // download progress notification 4%, this time it will not be written to the database as it  less than as current value.
     statistics.abr.downloadProgressPercentage = 4U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 70%
     statistics.abr.downloadProgressPercentage = 70U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

    // stop session handling.
    ExpectOneCall_StopSession(session_handle, p_context_handle, cdm_instance_handle, sessionInfo, session_context_handle);
}

TEST(AbrVodDownload, PauseResumeDownloadComplete)
{
    MEDIA_SESSION_HANDLE session_handle;
    AVCU_API_CONTEXT_HANDLE p_context_handle;
    MEDIA_SESSION_EVENT session_event;
    AVCU_CDM_API_INSTANCE_HANDLE cdm_instance_handle;
    AVCU_API_SESSION_CREATION_INFO sessionInfo;
    MEDIA_SESSION_STATE session_state = E_SESSION_STATE_UNDEF;
    SESSION_CONTEXT_HANDLE session_context_handle;
    DBP_CONTENT_ELEMENT_Comparator content_element_comparator;
    AVCU_API_SESSION_CREATION_INFO_Copier avcu_api_session_creation_info_copier;

    mock().installCopier("AVCU_API_SESSION_CREATION_INFO", avcu_api_session_creation_info_copier);
    mock().installComparator("DBP_CONTENT_ELEMENT", content_element_comparator);

    XRCM_JOB_HANDLE  job_handle = 0xdeadbeef;
    ExpectOneCall_CreateSession(&session_handle, &p_context_handle, &cdm_instance_handle, &sessionInfo, &session_context_handle, &job_handle);

    CAbrVodDldSession *vodDldSession =  reinterpret_cast<CAbrVodDldSession*>(session_handle);

    // pause the session
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON, EMD_PLANNER_PROP_SUSPENDED_REASON_CODE, SQL_DATATYPE_INTEGER);

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_AvcuCdmSessionContextDeletion(&p_context_handle, &cdm_instance_handle, sessionInfo.sessionHandle);

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_STOPPED)
        .ignoreOtherParameters();

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_STATE, EMD_PLANNER_PROP_MSP_SESSION_STATE, SQL_DATATYPE_INTEGER);

    CHECK_EQUAL(MSP_STATUS_OK, MSP_StopSession (session_handle));

    // check session is suspended.
    CHECK_EQUAL(MSP_STATUS_OK, vodDldSession->GetProperty(E_SESSION_PROP_STATE, (void*)&session_state));
    CHECK_EQUAL(session_state, E_SESSION_STATE_SUSPENDED);

   // Session resume handling.
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED, EMD_PLANNER_PROP_MSP_IS_SESSION_TO_BE_STARTED, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED, EMD_PLANNER_PROP_MSP_IS_SESSION_TO_BE_STARTED, SQL_DATATYPE_INTEGER);

    ExpectOneCall_GetDPProperty(E_XCATALOG_PROP_CONTENT_SRC_URL, EMD_PLANNER_PROP_CONTENT_SRC_URL);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_BOOKING_STATUS, EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);

    SYSTEMLOCATOR_Handle handle = 0x12345678;

    ExpectOneCall_AvcuSessionCreation(&handle, &sessionInfo);
     
    ExpectOneCall_CdmInstanceCreation(&cdm_instance_handle, sessionInfo.sessionHandle);

    ExpectOneCall_AvcuContextCreation(&p_context_handle);

   //update session state to active
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_STATE, EMD_PLANNER_PROP_MSP_SESSION_STATE, SQL_DATATYPE_INTEGER);
   //update suspended reason to unknown
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON, EMD_PLANNER_PROP_SUSPENDED_REASON_CODE, SQL_DATATYPE_INTEGER);

    CHECK_EQUAL(MSP_STATUS_OK, MSP_StartSession (session_handle, E_SESSION_START_NOW));

    session_state = E_SESSION_STATE_UNDEF;
    vodDldSession =  reinterpret_cast<CAbrVodDldSession*>(session_handle);

    // check session is active.
    CHECK_EQUAL(MSP_STATUS_OK, vodDldSession->GetProperty(E_SESSION_PROP_STATE, (void*)&session_state));
    CHECK_EQUAL(session_state, E_SESSION_STATE_ACTIVE);


    // properties updated in session started notification.
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_BOOKING_STATUS, EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);

    // handle session started notification.
    CAbrVodDldSession::AvcuDownloadEventNotifyHandler((void*)session_handle, p_context_handle, AVCU_API_DOWNLOAD_EVENT_TYPE_STARTED, 0);

    // download complete handling.
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_AvcuCdmSessionContextDeletion(&p_context_handle, &cdm_instance_handle, sessionInfo.sessionHandle);

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_STRATEGY_RECORD, EMD_PLANNER_PROP_STRATEGY_RECORD, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_BOOKING_STATUS, EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS, EMD_PLANNER_PROP_CONTENT_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_REASON, EMD_PLANNER_PROP_RECORD_REASON, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_IS_FAILED, EMD_PLANNER_PROP_IS_FAILED, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_COMPLETION_STATUS, EMD_PLANNER_PROP_DOWNLOAD_COMPLETION_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_EVENT_STATUS, EMD_PLANNER_PROP_XTV_EVENT_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);
    ExpectOneCall_GetDPProperty(E_XCATALOG_PROP_DURATION, EMD_PLANNER_PROP_DURATION);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DURATION_REAL, EMD_PLANNER_PROP_RECORD_DURATION, SQL_DATATYPE_INTEGER);

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_COMPLETED)
        .ignoreOtherParameters();

    //Update session state to completed
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_STATE, EMD_PLANNER_PROP_MSP_SESSION_STATE, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_LIST_POSITION, EMD_PLANNER_PROP_MSP_LIST_POSITION, SQL_DATATYPE_INTEGER);

    // download session destoryed as download completed
    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_DESTROYED)
        .ignoreOtherParameters();

    // notify download completed
    CAbrVodDldSession::AvcuDownloadEventNotifyHandler((void*)session_handle, p_context_handle, AVCU_API_DOWNLOAD_EVENT_TYPE_COMPLETED, 0);

    CHECK_EQUAL(MSP_STATUS_OK, MSP_DestroyContext(session_context_handle));
}

TEST(AbrVodDownload, CancelDownload)
{
    MEDIA_SESSION_HANDLE session_handle;
    AVCU_API_CONTEXT_HANDLE p_context_handle;
    MEDIA_SESSION_EVENT session_event;
    AVCU_CDM_API_INSTANCE_HANDLE cdm_instance_handle;
    AVCU_API_SESSION_CREATION_INFO sessionInfo;
    MEDIA_SESSION_STATE session_state = E_SESSION_STATE_UNDEF;
    SESSION_CONTEXT_HANDLE session_context_handle;
    DBP_CONTENT_ELEMENT_Comparator content_element_comparator;
    AVCU_API_SESSION_CREATION_INFO_Copier avcu_api_session_creation_info_copier;

    mock().installCopier("AVCU_API_SESSION_CREATION_INFO", avcu_api_session_creation_info_copier);
    mock().installComparator("DBP_CONTENT_ELEMENT", content_element_comparator);

    XRCM_JOB_HANDLE  job_handle = 0xdeadbeef;
    ExpectOneCall_CreateSession(&session_handle, &p_context_handle, &cdm_instance_handle, &sessionInfo, &session_context_handle, &job_handle);

    CAbrVodDldSession *vodDldSession =  reinterpret_cast<CAbrVodDldSession*>(session_handle);

    // stop session handling.
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON, EMD_PLANNER_PROP_SUSPENDED_REASON_CODE, SQL_DATATYPE_INTEGER);

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_AvcuCdmSessionContextDeletion(&p_context_handle, &cdm_instance_handle, sessionInfo.sessionHandle);

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_STOPPED)
        .ignoreOtherParameters();

    // update session state to completed
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_STATE, EMD_PLANNER_PROP_MSP_SESSION_STATE, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_LIST_POSITION, EMD_PLANNER_PROP_MSP_LIST_POSITION, SQL_DATATYPE_INTEGER);

    // delete catalogue item handling
    mock()
        .expectOneCall("DBP_MiscAction")
        .withParameter("action", DBP_MISC_ACTION_XCATALOG_DELETE_ITEM)
        .withParameter("p_data", (void*)255)
        .andReturnValue(DP_API_STATUS_OK);

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_DESTROYED)
        .ignoreOtherParameters();

    // Notify E_MSP_EVENT_DELETE_CATALOG_ITEM.
    MEDIA_SESSION_EVENT mspEvent = {0};
    MEDIA_SESSION_TYPE *sessionType = (MEDIA_SESSION_TYPE*)malloc(sizeof(MEDIA_SESSION_TYPE));

    *sessionType = E_ABR_VOD_DLD_MEDIA_SESSION;

    mspEvent.event = E_MSP_EVENT_DELETE_CATALOG_ITEM;
    mspEvent.data = 255;
    mspEvent.payload = sessionType;
    mspEvent.payload_size = sizeof (*sessionType);
    (CMediaSessionMgr::GetInstance ())->ProcessEvents (&mspEvent);

    CHECK_EQUAL(MSP_STATUS_OK, MSP_DestroyContext(session_context_handle));
}


TEST(AbrVodDownload, StopSession_StartTypeImmediate)
{
    MEDIA_SESSION_HANDLE session_handle;
    AVCU_API_CONTEXT_HANDLE p_context_handle;
    MEDIA_SESSION_EVENT session_event;
    AVCU_CDM_API_INSTANCE_HANDLE cdm_instance_handle;
    AVCU_API_SESSION_CREATION_INFO sessionInfo;
    MEDIA_SESSION_STATE session_state = E_SESSION_STATE_UNDEF;
    SESSION_CONTEXT_HANDLE session_context_handle;
    DBP_CONTENT_ELEMENT_Comparator content_element_comparator;
    AVCU_API_SESSION_CREATION_INFO_Copier avcu_api_session_creation_info_copier;

    mock().installCopier("AVCU_API_SESSION_CREATION_INFO", avcu_api_session_creation_info_copier);
    mock().installComparator("DBP_CONTENT_ELEMENT", content_element_comparator);

    XRCM_JOB_HANDLE  job_handle = 0xdeadbeef;
    ExpectOneCall_CreateSession(&session_handle, &p_context_handle, &cdm_instance_handle, &sessionInfo, &session_context_handle, &job_handle);

    CAbrVodDldSession *vodDldSession =  reinterpret_cast<CAbrVodDldSession*>(session_handle);

    // stop session handling.
    ExpectOneCall_StopSession(session_handle, p_context_handle, cdm_instance_handle, sessionInfo, session_context_handle);
}

TEST(AbrVodDownload, ProvisioningRequest)
{
    MEDIA_SESSION_HANDLE session_handle;
    AVCU_API_CONTEXT_HANDLE p_context_handle;
    MEDIA_SESSION_EVENT session_event;
    AVCU_CDM_API_INSTANCE_HANDLE cdm_instance_handle;
    AVCU_API_SESSION_CREATION_INFO sessionInfo;
    MEDIA_SESSION_STATE session_state = E_SESSION_STATE_UNDEF;
    SESSION_CONTEXT_HANDLE session_context_handle;
    DBP_CONTENT_ELEMENT_Comparator content_element_comparator;
    AVCU_API_SESSION_CREATION_INFO_Copier avcu_api_session_creation_info_copier;

    mock().installCopier("AVCU_API_SESSION_CREATION_INFO", avcu_api_session_creation_info_copier);
    mock().installComparator("DBP_CONTENT_ELEMENT", content_element_comparator);

    XRCM_JOB_HANDLE  job_handle = 0xdeadbeef;
    ExpectOneCall_CreateSession(&session_handle, &p_context_handle, &cdm_instance_handle, &sessionInfo, &session_context_handle, &job_handle);

    CAbrVodDldSession *vodDldSession =  reinterpret_cast<CAbrVodDldSession*>(session_handle);

    //download progress notification handling
     ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 1%
     AVCU_API_STATISTICS statistics = {0};
     statistics.abr.downloadProgressPercentage = 1U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 5%
     statistics.abr.downloadProgressPercentage = 5U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 100%
     statistics.abr.downloadProgressPercentage = 100U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

    ExpectOneCall_ProvReq(session_handle, true);

    ExpectOneCall_ProvResp(session_handle, MDRM_API_STATUS_OK, false, true);

    // stop session handling.
    ExpectOneCall_StopSession(session_handle, p_context_handle, cdm_instance_handle, sessionInfo, session_context_handle);
}

TEST(AbrVodDownload, LicenseRequest)
{
    MEDIA_SESSION_HANDLE session_handle;
    AVCU_API_CONTEXT_HANDLE p_context_handle;
    MEDIA_SESSION_EVENT session_event;
    AVCU_CDM_API_INSTANCE_HANDLE cdm_instance_handle;
    AVCU_API_SESSION_CREATION_INFO sessionInfo;
    MEDIA_SESSION_STATE session_state = E_SESSION_STATE_UNDEF;
    SESSION_CONTEXT_HANDLE session_context_handle;
    DBP_CONTENT_ELEMENT_Comparator content_element_comparator;
    AVCU_API_SESSION_CREATION_INFO_Copier avcu_api_session_creation_info_copier;

    mock().installCopier("AVCU_API_SESSION_CREATION_INFO", avcu_api_session_creation_info_copier);
    mock().installComparator("DBP_CONTENT_ELEMENT", content_element_comparator);

    XRCM_JOB_HANDLE  job_handle = 0xdeadbeef;
    ExpectOneCall_CreateSession(&session_handle, &p_context_handle, &cdm_instance_handle, &sessionInfo, &session_context_handle, &job_handle);

    CAbrVodDldSession *vodDldSession =  reinterpret_cast<CAbrVodDldSession*>(session_handle);

    //download progress notification handling
     ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 1%
     AVCU_API_STATISTICS statistics = {0};
     statistics.abr.downloadProgressPercentage = 1U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 5%
     statistics.abr.downloadProgressPercentage = 5U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 100%
     statistics.abr.downloadProgressPercentage = 100U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

    ExpectOneCall_AuthLicReq(session_handle, false, true);

    ExpectOneCall_AuthLicResp(session_handle, HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED, MDRM_API_STATUS_OK,
                             true, true, true, false, true);

    // stop session handling.
    ExpectOneCall_StopSession(session_handle, p_context_handle, cdm_instance_handle, sessionInfo, session_context_handle);
}


TEST(AbrVodDownload, ContentRetrievalDownloadError)
{
    MEDIA_SESSION_HANDLE session_handle;
    AVCU_API_CONTEXT_HANDLE p_context_handle;
    MEDIA_SESSION_EVENT session_event;
    AVCU_CDM_API_INSTANCE_HANDLE cdm_instance_handle;
    AVCU_API_SESSION_CREATION_INFO sessionInfo;
    MEDIA_SESSION_STATE session_state = E_SESSION_STATE_UNDEF;
    SESSION_CONTEXT_HANDLE session_context_handle;
    DBP_CONTENT_ELEMENT_Comparator content_element_comparator;
    AVCU_API_SESSION_CREATION_INFO_Copier avcu_api_session_creation_info_copier;

    mock().installCopier("AVCU_API_SESSION_CREATION_INFO", avcu_api_session_creation_info_copier);
    mock().installComparator("DBP_CONTENT_ELEMENT", content_element_comparator);

    XRCM_JOB_HANDLE  job_handle = 0xdeadbeef;
    ExpectOneCall_CreateSession(&session_handle, &p_context_handle, &cdm_instance_handle, &sessionInfo, &session_context_handle, &job_handle);

    CAbrVodDldSession *vodDldSession =  reinterpret_cast<CAbrVodDldSession*>(session_handle);

    // expect calls to destory AVCU/CDM session.
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_AvcuCdmSessionContextDeletion(&p_context_handle, &cdm_instance_handle, sessionInfo.sessionHandle);

    // expect setting of error status.
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_LAST_ERROR, EMD_PLANNER_PROP_MSP_SESSION_LAST_ERROR, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_STRATEGY_RECORD, EMD_PLANNER_PROP_STRATEGY_RECORD, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_BOOKING_STATUS, EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS, EMD_PLANNER_PROP_CONTENT_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_REASON, EMD_PLANNER_PROP_RECORD_REASON, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_IS_FAILED, EMD_PLANNER_PROP_IS_FAILED, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_COMPLETION_STATUS, EMD_PLANNER_PROP_DOWNLOAD_COMPLETION_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_EVENT_STATUS, EMD_PLANNER_PROP_XTV_EVENT_STATUS, SQL_DATATYPE_INTEGER);

    // expect download error notification
    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_ERROR_OCCURED)
        .ignoreOtherParameters();

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_COMPLETED)
        .ignoreOtherParameters();

    // update session state to completed
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_STATE, EMD_PLANNER_PROP_MSP_SESSION_STATE, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_LIST_POSITION, EMD_PLANNER_PROP_MSP_LIST_POSITION, SQL_DATATYPE_INTEGER);

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_DESTROYED)
        .ignoreOtherParameters();

    // Notify download error
    CAbrVodDldSession::AvcuDownloadEventNotifyHandler((void *)session_handle, p_context_handle , AVCU_API_DOWNLOAD_EVENT_TYPE_CONTENT_RETRIEVAL_ERROR, ABR_STATUS_OBJECT_NOT_AVAILABLE);

    CHECK_EQUAL(MSP_STATUS_OK, MSP_DestroyContext(session_context_handle));
}

// Disk error Test case
TEST(AbrVodDownload, disk_error_due_to_no_disk_space_during_segment_download)
{
    MEDIA_SESSION_HANDLE session_handle;
    AVCU_API_CONTEXT_HANDLE p_context_handle;
    MEDIA_SESSION_EVENT session_event;
    AVCU_CDM_API_INSTANCE_HANDLE cdm_instance_handle;
    AVCU_API_SESSION_CREATION_INFO sessionInfo;
    MEDIA_SESSION_STATE session_state = E_SESSION_STATE_UNDEF;
    SESSION_CONTEXT_HANDLE session_context_handle;
    DBP_CONTENT_ELEMENT_Comparator content_element_comparator;
    AVCU_API_SESSION_CREATION_INFO_Copier avcu_api_session_creation_info_copier;

    mock().installCopier("AVCU_API_SESSION_CREATION_INFO", avcu_api_session_creation_info_copier);
    mock().installComparator("DBP_CONTENT_ELEMENT", content_element_comparator);

    XRCM_JOB_HANDLE  job_handle = 0xdeadbeef;
    ExpectOneCall_CreateSession(&session_handle, &p_context_handle, &cdm_instance_handle, &sessionInfo, &session_context_handle, &job_handle);

    CAbrVodDldSession *vodDldSession =  reinterpret_cast<CAbrVodDldSession*>(session_handle);

    // expect calls to destory AVCU/CDM session.
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_AvcuCdmSessionContextDeletion(&p_context_handle, &cdm_instance_handle, sessionInfo.sessionHandle);

    // expect setting of error status.
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_LAST_ERROR, EMD_PLANNER_PROP_MSP_SESSION_LAST_ERROR, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_STRATEGY_RECORD, EMD_PLANNER_PROP_STRATEGY_RECORD, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_BOOKING_STATUS, EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS, EMD_PLANNER_PROP_CONTENT_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_REASON, EMD_PLANNER_PROP_RECORD_REASON, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_IS_FAILED, EMD_PLANNER_PROP_IS_FAILED, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_COMPLETION_STATUS, EMD_PLANNER_PROP_DOWNLOAD_COMPLETION_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_EVENT_STATUS, EMD_PLANNER_PROP_XTV_EVENT_STATUS, SQL_DATATYPE_INTEGER);

    // expect download error notification
    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_ERROR_OCCURED)
        .ignoreOtherParameters();

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_COMPLETED)
        .ignoreOtherParameters();

    // update session state to completed
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_STATE, EMD_PLANNER_PROP_MSP_SESSION_STATE, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_LIST_POSITION, EMD_PLANNER_PROP_MSP_LIST_POSITION, SQL_DATATYPE_INTEGER);

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_DESTROYED)
        .ignoreOtherParameters();

    // Notify download error
    CAbrVodDldSession::AvcuDownloadEventNotifyHandler((void *)session_handle, p_context_handle , AVCU_API_DOWNLOAD_EVENT_TYPE_DISK_ERROR, SAM_NO_SPACE);
 
    CHECK_EQUAL(MSP_STATUS_OK, MSP_DestroyContext(session_context_handle));
}

TEST(AbrVodDownload, disk_error_due_to_hw_error_during_segment_download)
{
    MEDIA_SESSION_HANDLE session_handle;
    AVCU_API_CONTEXT_HANDLE p_context_handle;
    MEDIA_SESSION_EVENT session_event;
    AVCU_CDM_API_INSTANCE_HANDLE cdm_instance_handle;
    AVCU_API_SESSION_CREATION_INFO sessionInfo;
    MEDIA_SESSION_STATE session_state = E_SESSION_STATE_UNDEF;
    SESSION_CONTEXT_HANDLE session_context_handle;
    DBP_CONTENT_ELEMENT_Comparator content_element_comparator;
    AVCU_API_SESSION_CREATION_INFO_Copier avcu_api_session_creation_info_copier;

    mock().installCopier("AVCU_API_SESSION_CREATION_INFO", avcu_api_session_creation_info_copier);
    mock().installComparator("DBP_CONTENT_ELEMENT", content_element_comparator);

    XRCM_JOB_HANDLE  job_handle = 0xdeadbeef;
    ExpectOneCall_CreateSession(&session_handle, &p_context_handle, &cdm_instance_handle, &sessionInfo, &session_context_handle, &job_handle);

    CAbrVodDldSession *vodDldSession =  reinterpret_cast<CAbrVodDldSession*>(session_handle);

    // expect calls to destory AVCU/CDM session.
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_AvcuCdmSessionContextDeletion(&p_context_handle, &cdm_instance_handle, sessionInfo.sessionHandle);

    // expect setting of error status.
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_LAST_ERROR, EMD_PLANNER_PROP_MSP_SESSION_LAST_ERROR, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_STRATEGY_RECORD, EMD_PLANNER_PROP_STRATEGY_RECORD, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_BOOKING_STATUS, EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS, EMD_PLANNER_PROP_CONTENT_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_REASON, EMD_PLANNER_PROP_RECORD_REASON, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_IS_FAILED, EMD_PLANNER_PROP_IS_FAILED, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_COMPLETION_STATUS, EMD_PLANNER_PROP_DOWNLOAD_COMPLETION_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_EVENT_STATUS, EMD_PLANNER_PROP_XTV_EVENT_STATUS, SQL_DATATYPE_INTEGER);

    // expect download error notification
    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_ERROR_OCCURED)
        .ignoreOtherParameters();

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_COMPLETED)
        .ignoreOtherParameters();

    // update session state to completed
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_STATE, EMD_PLANNER_PROP_MSP_SESSION_STATE, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_LIST_POSITION, EMD_PLANNER_PROP_MSP_LIST_POSITION, SQL_DATATYPE_INTEGER);

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_DESTROYED)
        .ignoreOtherParameters();

    // Notify download error
    CAbrVodDldSession::AvcuDownloadEventNotifyHandler((void *)session_handle, p_context_handle , AVCU_API_DOWNLOAD_EVENT_TYPE_DISK_ERROR, SAM_HW_ERROR);
    CHECK_EQUAL(MSP_STATUS_OK, MSP_DestroyContext(session_context_handle));
}


// Test case to pause the download while authentication request is in progress and wait for the cancelled notification
TEST(AbrVodDownload, download_pause_while_auth_request_is_in_progress_and_wait_for_auth_response)
{
    MEDIA_SESSION_HANDLE session_handle;
    AVCU_API_CONTEXT_HANDLE p_context_handle;
    MEDIA_SESSION_EVENT session_event;
    AVCU_CDM_API_INSTANCE_HANDLE cdm_instance_handle;
    AVCU_API_SESSION_CREATION_INFO sessionInfo;
    MEDIA_SESSION_STATE session_state = E_SESSION_STATE_UNDEF;
    SESSION_CONTEXT_HANDLE session_context_handle;
    DBP_CONTENT_ELEMENT_Comparator content_element_comparator;
    AVCU_API_SESSION_CREATION_INFO_Copier avcu_api_session_creation_info_copier;

    mock().installCopier("AVCU_API_SESSION_CREATION_INFO", avcu_api_session_creation_info_copier);
    mock().installComparator("DBP_CONTENT_ELEMENT", content_element_comparator);

    XRCM_JOB_HANDLE  job_handle = 0xdeadbeef;
    ExpectOneCall_CreateSession(&session_handle, &p_context_handle, &cdm_instance_handle, &sessionInfo, &session_context_handle, &job_handle);

    CAbrVodDldSession *vodDldSession =  reinterpret_cast<CAbrVodDldSession*>(session_handle);

    //download progress notification handling
     ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 1%
     AVCU_API_STATISTICS statistics = {0};
     statistics.abr.downloadProgressPercentage = 1U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 5%
     statistics.abr.downloadProgressPercentage = 5U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 100%
     statistics.abr.downloadProgressPercentage = 100U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

    ExpectOneCall_AuthLicReq(session_handle, false, true);

   // download pause while auth request is in progress.
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON, EMD_PLANNER_PROP_SUSPENDED_REASON_CODE, SQL_DATATYPE_INTEGER);

    // Cancel authentication request.
    HTTP_API_Handle_t *http_session_handle = (void*)0xaabbccdd;

    mock()
        .expectOneCall("HTTPCLIENT_API_CancelDownload")
        .withParameter("http_session_handle", http_session_handle)
        .andReturnValue(SYSTEM_STATUS_OK);

    CHECK_EQUAL(MSP_STATUS_ASYNC, MSP_StopSession (session_handle));

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_AvcuCdmSessionContextDeletion(&p_context_handle, &cdm_instance_handle, sessionInfo.sessionHandle);

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_STOPPED)
        .ignoreOtherParameters();

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_STATE, EMD_PLANNER_PROP_MSP_SESSION_STATE, SQL_DATATYPE_INTEGER);

    // download complete
    // expect http session destory
    mock()
        .expectOneCall("HTTP_API_SessionDestroy")
        .withParameter("session_handle", http_session_handle);

    CAbrVodDldSession::HttpAsyncNotificationCallback((HTTP_API_Handle_t *)http_session_handle,
                                                  HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED, 0, (void *)session_handle);

    // check session is suspended.
    CHECK_EQUAL(MSP_STATUS_OK, vodDldSession->GetProperty(E_SESSION_PROP_STATE, (void*)&session_state));
    CHECK_EQUAL(session_state, E_SESSION_STATE_SUSPENDED);

    //destory session handling
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON, EMD_PLANNER_PROP_SUSPENDED_REASON_CODE, SQL_DATATYPE_INTEGER);
    // session state updated to completed
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_STATE, EMD_PLANNER_PROP_MSP_SESSION_STATE, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_LIST_POSITION, EMD_PLANNER_PROP_MSP_LIST_POSITION, SQL_DATATYPE_INTEGER);

    mock()
        .expectOneCall("DBP_MiscAction")
        .withParameter("action", DBP_MISC_ACTION_XCATALOG_DELETE_ITEM)
        .withParameter("p_data", (void*)255)
        .andReturnValue(DP_API_STATUS_OK);

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_DESTROYED)
        .ignoreOtherParameters();

    CHECK_EQUAL(MSP_STATUS_OK, MSP_DestroySession (session_handle, E_SESSION_DESTROY_REMOVE_HISTORY));
    CHECK_EQUAL(MSP_STATUS_OK, MSP_DestroyContext(session_context_handle));
}

// Test case to pause the download while licene request is in progress but could not cancel the on going requsest hence wait for the response callback.
TEST(AbrVodDownload, download_pause_while_license_request_is_in_progress_and_wait_for_license_response)
{
    MEDIA_SESSION_HANDLE session_handle;
    AVCU_API_CONTEXT_HANDLE p_context_handle;
    MEDIA_SESSION_EVENT session_event;
    AVCU_CDM_API_INSTANCE_HANDLE cdm_instance_handle;
    AVCU_API_SESSION_CREATION_INFO sessionInfo;
    MEDIA_SESSION_STATE session_state = E_SESSION_STATE_UNDEF;
    SESSION_CONTEXT_HANDLE session_context_handle;
    DBP_CONTENT_ELEMENT_Comparator content_element_comparator;
    AVCU_API_SESSION_CREATION_INFO_Copier avcu_api_session_creation_info_copier;

    mock().installCopier("AVCU_API_SESSION_CREATION_INFO", avcu_api_session_creation_info_copier);
    mock().installComparator("DBP_CONTENT_ELEMENT", content_element_comparator);

    XRCM_JOB_HANDLE  job_handle = 0xdeadbeef;
    ExpectOneCall_CreateSession(&session_handle, &p_context_handle, &cdm_instance_handle, &sessionInfo, &session_context_handle, &job_handle);

    CAbrVodDldSession *vodDldSession =  reinterpret_cast<CAbrVodDldSession*>(session_handle);
    //download progress notification handling
     ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 1%
     AVCU_API_STATISTICS statistics = {0};
     statistics.abr.downloadProgressPercentage = 1U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 5%
     statistics.abr.downloadProgressPercentage = 5U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 100%
     statistics.abr.downloadProgressPercentage = 100U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

    ExpectOneCall_AuthLicReq(session_handle, false, true);

    ExpectOneCall_AuthLicResp(session_handle, HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED , MDRM_API_STATUS_OK,
                             true, true, false, false, false);

   // download pause while license request is in progress.
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON, EMD_PLANNER_PROP_SUSPENDED_REASON_CODE, SQL_DATATYPE_INTEGER);

    // request can't be destroyed, wait for the license callback.
    MDRM_API_REQUEST_HANDLE mdrm_request_handle = 0xbbccffee;
    mock()
        .expectOneCall("MDRM_API_DestroyRequest")
        .withParameter("request_handle", mdrm_request_handle)
        .andReturnValue(MDRM_API_STATUS_NOT_OK);

    CHECK_EQUAL(MSP_STATUS_ASYNC, MSP_StopSession (session_handle));

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_AvcuCdmSessionContextDeletion(&p_context_handle, &cdm_instance_handle, sessionInfo.sessionHandle);

    mock()
        .expectOneCall("MDRM_API_DestroyRequest")
        .withParameter("request_handle", mdrm_request_handle)
        .andReturnValue(MDRM_API_STATUS_OK);

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_STOPPED)
        .ignoreOtherParameters();

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_STATE, EMD_PLANNER_PROP_MSP_SESSION_STATE, SQL_DATATYPE_INTEGER);

    // notify license response, this should trigger stop seqeunce as session was waiting for the license response.
    const char* license_resp = "This is license response";
    const char* license_expiry = "2019-02-20T13:13:00Z";

    MDRM_API_RESPONSE response;
    MDRM_API_LICENSE_PARAMS lic_params;
    MDRM_API_REQ_RESP_PARAM params[2];
 
    response.status = MDRM_API_STATUS_OK;
    response.request_type = MDRM_API_REQUEST_TYPE_LICENSE_REQUEST;
    response.user_tag = session_handle;
    response.request_handle = mdrm_request_handle;
    lic_params.number_of_params = 2;
    response.response.license_response = &lic_params;
    params[0].param_type = MDRM_API_PARAM_TYPE_S_LICENSE_DATA;
    params[0].param.licenseData = (char*)license_resp;
    params[1].param_type = MDRM_API_PARAM_TYPE_S_LICENSE_EXPIRY;
    params[1].param.licenseExpiry = (char*)license_expiry;
    response.response.license_response->params = &params[0];
	
    CAbrVodDldSession::AvcuDownloadMdrmRespCallback(&response);

    // check session is suspended.
    CHECK_EQUAL(MSP_STATUS_OK, vodDldSession->GetProperty(E_SESSION_PROP_STATE, (void*)&session_state));
    CHECK_EQUAL(session_state, E_SESSION_STATE_SUSPENDED);

    //destory session handling
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON, EMD_PLANNER_PROP_SUSPENDED_REASON_CODE, SQL_DATATYPE_INTEGER);
    // session state updated to completed
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_STATE, EMD_PLANNER_PROP_MSP_SESSION_STATE, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_LIST_POSITION, EMD_PLANNER_PROP_MSP_LIST_POSITION, SQL_DATATYPE_INTEGER);

    mock()
        .expectOneCall("DBP_MiscAction")
        .withParameter("action", DBP_MISC_ACTION_XCATALOG_DELETE_ITEM)
        .withParameter("p_data", (void*)255)
        .andReturnValue(DP_API_STATUS_OK);

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_DESTROYED)
        .ignoreOtherParameters();

    CHECK_EQUAL(MSP_STATUS_OK, MSP_DestroySession (session_handle, E_SESSION_DESTROY_REMOVE_HISTORY));
    CHECK_EQUAL(MSP_STATUS_OK, MSP_DestroyContext(session_context_handle));
}


// Test case to pause the download while prov request is in progress but could not cancel the on going requsest hence wait for the response callback.
TEST(AbrVodDownload, download_pause_while_provisioning_request_is_in_progress_and_wait_for_prov_response)
{
    MEDIA_SESSION_HANDLE session_handle;
    AVCU_API_CONTEXT_HANDLE p_context_handle;
    MEDIA_SESSION_EVENT session_event;
    AVCU_CDM_API_INSTANCE_HANDLE cdm_instance_handle;
    AVCU_API_SESSION_CREATION_INFO sessionInfo;
    MEDIA_SESSION_STATE session_state = E_SESSION_STATE_UNDEF;
    SESSION_CONTEXT_HANDLE session_context_handle;
    DBP_CONTENT_ELEMENT_Comparator content_element_comparator;
    AVCU_API_SESSION_CREATION_INFO_Copier avcu_api_session_creation_info_copier;

    mock().installCopier("AVCU_API_SESSION_CREATION_INFO", avcu_api_session_creation_info_copier);
    mock().installComparator("DBP_CONTENT_ELEMENT", content_element_comparator);

    XRCM_JOB_HANDLE  job_handle = 0xdeadbeef;
    ExpectOneCall_CreateSession(&session_handle, &p_context_handle, &cdm_instance_handle, &sessionInfo, &session_context_handle, &job_handle);

    CAbrVodDldSession *vodDldSession =  reinterpret_cast<CAbrVodDldSession*>(session_handle);

    //download progress notification handling
     ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 1%
     AVCU_API_STATISTICS statistics = {0};
     statistics.abr.downloadProgressPercentage = 1U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 5%
     statistics.abr.downloadProgressPercentage = 5U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 100%
     statistics.abr.downloadProgressPercentage = 100U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

    ExpectOneCall_ProvReq(session_handle, true);

   // download pause while provisioning request is in progress.
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON, EMD_PLANNER_PROP_SUSPENDED_REASON_CODE, SQL_DATATYPE_INTEGER);

    // request can't be destroyed, wait for the provisioning callback.
    MDRM_API_REQUEST_HANDLE mdrm_request_handle = 0xbbccffee;

    mock()
        .expectOneCall("MDRM_API_DestroyRequest")
        .withParameter("request_handle", mdrm_request_handle)
        .andReturnValue(MDRM_API_STATUS_NOT_OK);

    CHECK_EQUAL(MSP_STATUS_ASYNC, MSP_StopSession (session_handle));

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_AvcuCdmSessionContextDeletion(&p_context_handle, &cdm_instance_handle, sessionInfo.sessionHandle);

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_STOPPED)
        .ignoreOtherParameters();

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_STATE, EMD_PLANNER_PROP_MSP_SESSION_STATE, SQL_DATATYPE_INTEGER);

    ExpectOneCall_ProvResp(session_handle, MDRM_API_STATUS_OK, false, false);

    // check session is suspended.
    CHECK_EQUAL(MSP_STATUS_OK, vodDldSession->GetProperty(E_SESSION_PROP_STATE, (void*)&session_state));
    CHECK_EQUAL(session_state, E_SESSION_STATE_SUSPENDED);

    //destory session handling
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON, EMD_PLANNER_PROP_SUSPENDED_REASON_CODE, SQL_DATATYPE_INTEGER);
    // session state updated to completed
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_STATE, EMD_PLANNER_PROP_MSP_SESSION_STATE, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_LIST_POSITION, EMD_PLANNER_PROP_MSP_LIST_POSITION, SQL_DATATYPE_INTEGER);

    mock()
        .expectOneCall("DBP_MiscAction")
        .withParameter("action", DBP_MISC_ACTION_XCATALOG_DELETE_ITEM)
        .withParameter("p_data", (void*)255)
        .andReturnValue(DP_API_STATUS_OK);

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_DESTROYED)
        .ignoreOtherParameters();

    CHECK_EQUAL(MSP_STATUS_OK, MSP_DestroySession (session_handle, E_SESSION_DESTROY_REMOVE_HISTORY));
    CHECK_EQUAL(MSP_STATUS_OK, MSP_DestroyContext(session_context_handle));
}


// Test case to pause the download while prov request is in progress and could cancel the on going requsest
TEST(AbrVodDownload, download_pause_while_provisioning_request_is_in_progress_and_prov_request_got_cancelled)
{
    MEDIA_SESSION_HANDLE session_handle;
    AVCU_API_CONTEXT_HANDLE p_context_handle;
    MEDIA_SESSION_EVENT session_event;
    AVCU_CDM_API_INSTANCE_HANDLE cdm_instance_handle;
    AVCU_API_SESSION_CREATION_INFO sessionInfo;
    MEDIA_SESSION_STATE session_state = E_SESSION_STATE_UNDEF;
    SESSION_CONTEXT_HANDLE session_context_handle;
    DBP_CONTENT_ELEMENT_Comparator content_element_comparator;
    AVCU_API_SESSION_CREATION_INFO_Copier avcu_api_session_creation_info_copier;

    mock().installCopier("AVCU_API_SESSION_CREATION_INFO", avcu_api_session_creation_info_copier);
    mock().installComparator("DBP_CONTENT_ELEMENT", content_element_comparator);

    XRCM_JOB_HANDLE  job_handle = 0xdeadbeef;
    ExpectOneCall_CreateSession(&session_handle, &p_context_handle, &cdm_instance_handle, &sessionInfo, &session_context_handle, &job_handle);

    CAbrVodDldSession *vodDldSession =  reinterpret_cast<CAbrVodDldSession*>(session_handle);

    //download progress notification handling
     ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 1%
     AVCU_API_STATISTICS statistics = {0};
     statistics.abr.downloadProgressPercentage = 1U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 5%
     statistics.abr.downloadProgressPercentage = 5U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 100%
     statistics.abr.downloadProgressPercentage = 100U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

    // provisioning request.
    ExpectOneCall_ProvReq(session_handle, true);

    MDRM_API_REQUEST_HANDLE mdrm_request_handle = 0xbbccffee;
    mock()
        .expectOneCall("MDRM_API_DestroyRequest")
        .withParameter("request_handle", mdrm_request_handle)
        .andReturnValue(MDRM_API_STATUS_OK);

    // stop session handling.
    ExpectOneCall_StopSession(session_handle, p_context_handle, cdm_instance_handle, sessionInfo, session_context_handle);
}

// Test case to pause the download while license request is in progress and could cancel the on going requsest.
TEST(AbrVodDownload, download_pause_while_license_request_is_in_progress_and_license_request_got_cancelled)
{
    MEDIA_SESSION_HANDLE session_handle;
    AVCU_API_CONTEXT_HANDLE p_context_handle;
    MEDIA_SESSION_EVENT session_event;
    AVCU_CDM_API_INSTANCE_HANDLE cdm_instance_handle;
    AVCU_API_SESSION_CREATION_INFO sessionInfo;
    MEDIA_SESSION_STATE session_state = E_SESSION_STATE_UNDEF;
    SESSION_CONTEXT_HANDLE session_context_handle;
    DBP_CONTENT_ELEMENT_Comparator content_element_comparator;
    AVCU_API_SESSION_CREATION_INFO_Copier avcu_api_session_creation_info_copier;

    mock().installCopier("AVCU_API_SESSION_CREATION_INFO", avcu_api_session_creation_info_copier);
    mock().installComparator("DBP_CONTENT_ELEMENT", content_element_comparator);

    XRCM_JOB_HANDLE  job_handle = 0xdeadbeef;
    ExpectOneCall_CreateSession(&session_handle, &p_context_handle, &cdm_instance_handle, &sessionInfo, &session_context_handle, &job_handle);

    CAbrVodDldSession *vodDldSession =  reinterpret_cast<CAbrVodDldSession*>(session_handle);

    //download progress notification handling
     ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 1%
     AVCU_API_STATISTICS statistics = {0};
     statistics.abr.downloadProgressPercentage = 1U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 5%
     statistics.abr.downloadProgressPercentage = 5U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 100%
     statistics.abr.downloadProgressPercentage = 100U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

    ExpectOneCall_AuthLicReq(session_handle, false, true);

    ExpectOneCall_AuthLicResp(session_handle, HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED, MDRM_API_STATUS_OK,
                             true, true, false, false, false);
 
    // download pause while license request is in progress.
   // license request can be destroyed.
    MDRM_API_REQUEST_HANDLE mdrm_request_handle = 0xbbccffee;
    mock()
        .expectOneCall("MDRM_API_DestroyRequest")
        .withParameter("request_handle", mdrm_request_handle)
        .andReturnValue(MDRM_API_STATUS_OK);
 
    // stop session handling.
    ExpectOneCall_StopSession(session_handle, p_context_handle, cdm_instance_handle, sessionInfo, session_context_handle);
}

TEST(AbrVodDownload, provisioning_request_fatal_error)
{
    MEDIA_SESSION_HANDLE session_handle;
    AVCU_API_CONTEXT_HANDLE p_context_handle;
    MEDIA_SESSION_EVENT session_event;
    AVCU_CDM_API_INSTANCE_HANDLE cdm_instance_handle;
    AVCU_API_SESSION_CREATION_INFO sessionInfo;
    MEDIA_SESSION_STATE session_state = E_SESSION_STATE_UNDEF;
    SESSION_CONTEXT_HANDLE session_context_handle;
    DBP_CONTENT_ELEMENT_Comparator content_element_comparator;
    AVCU_API_SESSION_CREATION_INFO_Copier avcu_api_session_creation_info_copier;

    mock().installCopier("AVCU_API_SESSION_CREATION_INFO", avcu_api_session_creation_info_copier);
    mock().installComparator("DBP_CONTENT_ELEMENT", content_element_comparator);

    XRCM_JOB_HANDLE  job_handle = 0xdeadbeef;
    ExpectOneCall_CreateSession(&session_handle, &p_context_handle, &cdm_instance_handle, &sessionInfo, &session_context_handle, &job_handle);

    CAbrVodDldSession *vodDldSession =  reinterpret_cast<CAbrVodDldSession*>(session_handle);

    //download progress notification handling
     ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 1%
     AVCU_API_STATISTICS statistics = {0};
     statistics.abr.downloadProgressPercentage = 1U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 5%
     statistics.abr.downloadProgressPercentage = 5U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 100%
     statistics.abr.downloadProgressPercentage = 100U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

    ExpectOneCall_ProvReq(session_handle, true);

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_AvcuCdmSessionContextDeletion(&p_context_handle, &cdm_instance_handle, sessionInfo.sessionHandle);

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_LAST_ERROR, EMD_PLANNER_PROP_MSP_SESSION_LAST_ERROR, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_STRATEGY_RECORD, EMD_PLANNER_PROP_STRATEGY_RECORD, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_BOOKING_STATUS, EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS, EMD_PLANNER_PROP_CONTENT_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_REASON, EMD_PLANNER_PROP_RECORD_REASON, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_IS_FAILED, EMD_PLANNER_PROP_IS_FAILED, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_COMPLETION_STATUS, EMD_PLANNER_PROP_DOWNLOAD_COMPLETION_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_EVENT_STATUS, EMD_PLANNER_PROP_XTV_EVENT_STATUS, SQL_DATATYPE_INTEGER);

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_ERROR_OCCURED)
        .ignoreOtherParameters();

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_COMPLETED)
        .ignoreOtherParameters();

    // download session destoryed as download completed
    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_DESTROYED)
        .ignoreOtherParameters();

    //Update session state to completed
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_STATE, EMD_PLANNER_PROP_MSP_SESSION_STATE, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_LIST_POSITION, EMD_PLANNER_PROP_MSP_LIST_POSITION, SQL_DATATYPE_INTEGER);

    ExpectOneCall_ProvResp(session_handle, MDRM_API_STATUS_BAD_REQUEST, false, true);
 
    CHECK_EQUAL(MSP_STATUS_OK, MSP_DestroyContext(session_context_handle));
}

TEST(AbrVodDownload, license_request_fatal_error_invalid_auth_token)
{
    MEDIA_SESSION_HANDLE session_handle;
    AVCU_API_CONTEXT_HANDLE p_context_handle;
    MEDIA_SESSION_EVENT session_event;
    AVCU_CDM_API_INSTANCE_HANDLE cdm_instance_handle;
    AVCU_API_SESSION_CREATION_INFO sessionInfo;
    MEDIA_SESSION_STATE session_state = E_SESSION_STATE_UNDEF;
    SESSION_CONTEXT_HANDLE session_context_handle;
    DBP_CONTENT_ELEMENT_Comparator content_element_comparator;
    AVCU_API_SESSION_CREATION_INFO_Copier avcu_api_session_creation_info_copier;

    mock().installCopier("AVCU_API_SESSION_CREATION_INFO", avcu_api_session_creation_info_copier);
    mock().installComparator("DBP_CONTENT_ELEMENT", content_element_comparator);

    XRCM_JOB_HANDLE  job_handle = 0xdeadbeef;
    ExpectOneCall_CreateSession(&session_handle, &p_context_handle, &cdm_instance_handle, &sessionInfo, &session_context_handle, &job_handle);

    CAbrVodDldSession *vodDldSession =  reinterpret_cast<CAbrVodDldSession*>(session_handle);

    //download progress notification handling
     ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 1%
     AVCU_API_STATISTICS statistics = {0};
     statistics.abr.downloadProgressPercentage = 1U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 5%
     statistics.abr.downloadProgressPercentage = 5U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 100%
     statistics.abr.downloadProgressPercentage = 100U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

    ExpectOneCall_AuthLicReq(session_handle, false, true);

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_AvcuCdmSessionContextDeletion(&p_context_handle, &cdm_instance_handle, sessionInfo.sessionHandle);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_LAST_ERROR, EMD_PLANNER_PROP_MSP_SESSION_LAST_ERROR, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_STRATEGY_RECORD, EMD_PLANNER_PROP_STRATEGY_RECORD, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_BOOKING_STATUS, EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS, EMD_PLANNER_PROP_CONTENT_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_REASON, EMD_PLANNER_PROP_RECORD_REASON, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_IS_FAILED, EMD_PLANNER_PROP_IS_FAILED, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_COMPLETION_STATUS, EMD_PLANNER_PROP_DOWNLOAD_COMPLETION_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_EVENT_STATUS, EMD_PLANNER_PROP_XTV_EVENT_STATUS, SQL_DATATYPE_INTEGER);

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_ERROR_OCCURED)
        .ignoreOtherParameters();

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_COMPLETED)
        .ignoreOtherParameters();

    // download session destoryed as download completed
    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_DESTROYED)
        .ignoreOtherParameters();

    //Update session state to completed
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_STATE, EMD_PLANNER_PROP_MSP_SESSION_STATE, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_LIST_POSITION, EMD_PLANNER_PROP_MSP_LIST_POSITION, SQL_DATATYPE_INTEGER);

    ExpectOneCall_AuthLicResp(session_handle, HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED, MDRM_API_STATUS_BAD_REQUEST,
                             true, true, true, false, true);

    CHECK_EQUAL(MSP_STATUS_OK, MSP_DestroyContext(session_context_handle));
}

TEST(AbrVodDownload, license_request_auth_req_fatal_error)
{
    MEDIA_SESSION_HANDLE session_handle;
    AVCU_API_CONTEXT_HANDLE p_context_handle;
    MEDIA_SESSION_EVENT session_event;
    AVCU_CDM_API_INSTANCE_HANDLE cdm_instance_handle;
    AVCU_API_SESSION_CREATION_INFO sessionInfo;
    MEDIA_SESSION_STATE session_state = E_SESSION_STATE_UNDEF;
    SESSION_CONTEXT_HANDLE session_context_handle;
    DBP_CONTENT_ELEMENT_Comparator content_element_comparator;
    AVCU_API_SESSION_CREATION_INFO_Copier avcu_api_session_creation_info_copier;

    mock().installCopier("AVCU_API_SESSION_CREATION_INFO", avcu_api_session_creation_info_copier);
    mock().installComparator("DBP_CONTENT_ELEMENT", content_element_comparator);

    XRCM_JOB_HANDLE  job_handle = 0xdeadbeef;
    ExpectOneCall_CreateSession(&session_handle, &p_context_handle, &cdm_instance_handle, &sessionInfo, &session_context_handle, &job_handle);

    CAbrVodDldSession *vodDldSession =  reinterpret_cast<CAbrVodDldSession*>(session_handle);

    //download progress notification handling
     ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 1%
     AVCU_API_STATISTICS statistics = {0};
     statistics.abr.downloadProgressPercentage = 1U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 5%
     statistics.abr.downloadProgressPercentage = 5U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 100%
     statistics.abr.downloadProgressPercentage = 100U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

    ExpectOneCall_AuthLicReq(session_handle, true, true);

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_AvcuCdmSessionContextDeletion(&p_context_handle, &cdm_instance_handle, sessionInfo.sessionHandle);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_LAST_ERROR, EMD_PLANNER_PROP_MSP_SESSION_LAST_ERROR, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_STRATEGY_RECORD, EMD_PLANNER_PROP_STRATEGY_RECORD, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_BOOKING_STATUS, EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS, EMD_PLANNER_PROP_CONTENT_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_REASON, EMD_PLANNER_PROP_RECORD_REASON, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_IS_FAILED, EMD_PLANNER_PROP_IS_FAILED, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_COMPLETION_STATUS, EMD_PLANNER_PROP_DOWNLOAD_COMPLETION_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_EVENT_STATUS, EMD_PLANNER_PROP_XTV_EVENT_STATUS, SQL_DATATYPE_INTEGER);

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_ERROR_OCCURED)
        .ignoreOtherParameters();

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_COMPLETED)
        .ignoreOtherParameters();

    // download session destoryed as download completed
    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_DESTROYED)
        .ignoreOtherParameters();

    //Update session state to completed
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_STATE, EMD_PLANNER_PROP_MSP_SESSION_STATE, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_LIST_POSITION, EMD_PLANNER_PROP_MSP_LIST_POSITION, SQL_DATATYPE_INTEGER);

    ExpectOneCall_AuthLicResp(session_handle, HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED, MDRM_API_STATUS_OK,
                             true, false, false, true, true);

    CHECK_EQUAL(MSP_STATUS_OK, MSP_DestroyContext(session_context_handle));
}

// Test case - Provsioninig request timeout.
//                - No retry as max retry count is zero.
TEST(AbrVodDownload, provisioning_request_timeout_max_retry_count_zero_and_download_failed)
{
    MEDIA_SESSION_HANDLE session_handle;
    AVCU_API_CONTEXT_HANDLE p_context_handle;
    MEDIA_SESSION_EVENT session_event;
    AVCU_CDM_API_INSTANCE_HANDLE cdm_instance_handle;
    AVCU_API_SESSION_CREATION_INFO sessionInfo;
    MEDIA_SESSION_STATE session_state = E_SESSION_STATE_UNDEF;
    SESSION_CONTEXT_HANDLE session_context_handle;
    DBP_CONTENT_ELEMENT_Comparator content_element_comparator;
    AVCU_API_SESSION_CREATION_INFO_Copier avcu_api_session_creation_info_copier;
    ULONG retry_count = 0U;

    mock().installCopier("AVCU_API_SESSION_CREATION_INFO", avcu_api_session_creation_info_copier);
    mock().installComparator("DBP_CONTENT_ELEMENT", content_element_comparator);

    MSP_SetProperty(E_MSP_PROP_RETRY_COUNT, &retry_count);

    XRCM_JOB_HANDLE  job_handle = 0xdeadbeef;
    ExpectOneCall_CreateSession(&session_handle, &p_context_handle, &cdm_instance_handle, &sessionInfo, &session_context_handle, &job_handle);

    CAbrVodDldSession *vodDldSession =  reinterpret_cast<CAbrVodDldSession*>(session_handle);

    //download progress notification handling
     ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 1%
     AVCU_API_STATISTICS statistics = {0};
     statistics.abr.downloadProgressPercentage = 1U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 5%
     statistics.abr.downloadProgressPercentage = 5U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 100%
     statistics.abr.downloadProgressPercentage = 100U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

    ExpectOneCall_ProvReq(session_handle, true);

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_AvcuCdmSessionContextDeletion(&p_context_handle, &cdm_instance_handle, sessionInfo.sessionHandle);

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_LAST_ERROR, EMD_PLANNER_PROP_MSP_SESSION_LAST_ERROR, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_STRATEGY_RECORD, EMD_PLANNER_PROP_STRATEGY_RECORD, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_BOOKING_STATUS, EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS, EMD_PLANNER_PROP_CONTENT_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_REASON, EMD_PLANNER_PROP_RECORD_REASON, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_IS_FAILED, EMD_PLANNER_PROP_IS_FAILED, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_COMPLETION_STATUS, EMD_PLANNER_PROP_DOWNLOAD_COMPLETION_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_EVENT_STATUS, EMD_PLANNER_PROP_XTV_EVENT_STATUS, SQL_DATATYPE_INTEGER);

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_ERROR_OCCURED)
        .ignoreOtherParameters();

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_COMPLETED)
        .ignoreOtherParameters();

    // download session destoryed as download completed
    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_DESTROYED)
        .ignoreOtherParameters();

    //Update session state to completed
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_STATE, EMD_PLANNER_PROP_MSP_SESSION_STATE, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_LIST_POSITION, EMD_PLANNER_PROP_MSP_LIST_POSITION, SQL_DATATYPE_INTEGER);

    ExpectOneCall_ProvResp(session_handle, MDRM_API_STATUS_REQUEST_TIMEOUT, false, true);

    CHECK_EQUAL(MSP_STATUS_OK, MSP_DestroyContext(session_context_handle));
}

// Test case - Provsioninig request timeout.
//                - two retries as max retry count is two.
TEST(AbrVodDownload, provisioning_request_timeout_max_retry_count_two_and_download_failed)
{
    MEDIA_SESSION_HANDLE session_handle;
    AVCU_API_CONTEXT_HANDLE p_context_handle;
    MEDIA_SESSION_EVENT session_event;
    AVCU_CDM_API_INSTANCE_HANDLE cdm_instance_handle;
    AVCU_API_SESSION_CREATION_INFO sessionInfo;
    MEDIA_SESSION_STATE session_state = E_SESSION_STATE_UNDEF;
    SESSION_CONTEXT_HANDLE session_context_handle;
    DBP_CONTENT_ELEMENT_Comparator content_element_comparator;
    AVCU_API_SESSION_CREATION_INFO_Copier avcu_api_session_creation_info_copier;
    ULONG retry_count = 2U;

    mock().installCopier("AVCU_API_SESSION_CREATION_INFO", avcu_api_session_creation_info_copier);
    mock().installComparator("DBP_CONTENT_ELEMENT", content_element_comparator);

    MSP_SetProperty(E_MSP_PROP_RETRY_COUNT, &retry_count);

    XRCM_JOB_HANDLE  job_handle = 0xdeadbeef;
    ExpectOneCall_CreateSession(&session_handle, &p_context_handle, &cdm_instance_handle, &sessionInfo, &session_context_handle, &job_handle);

    CAbrVodDldSession *vodDldSession =  reinterpret_cast<CAbrVodDldSession*>(session_handle);

    //download progress notification handling
     ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 1%
     AVCU_API_STATISTICS statistics = {0};
     statistics.abr.downloadProgressPercentage = 1U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 5%
     statistics.abr.downloadProgressPercentage = 5U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 100%
     statistics.abr.downloadProgressPercentage = 100U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

    ExpectOneCall_ProvReq(session_handle, true);

    ExpectOneCall_ProvResp(session_handle, MDRM_API_STATUS_REQUEST_TIMEOUT, false, false);

    //expect provisioning request due to retry.
    MDRM_API_REQUEST_HANDLE mdrm_request_handle = 0xbbccffee;
    uintptr_t user_tag = (uintptr_t)session_handle;

    mock()
        .expectOneCall("MDRM_API_PerformRequest")
        .withParameter("user_tag", user_tag)
        .withOutputParameterReturning("request_handle", &mdrm_request_handle, sizeof(mdrm_request_handle))
        .ignoreOtherParameters()
        .andReturnValue(0);

    CMediaSessionAlarmMgr::MSPAlarmCallback((void*)0xdeadbeef);

    // Fail the first retry attempt. This will set the alarm and go.
    ExpectOneCall_ProvResp(session_handle, MDRM_API_STATUS_REQUEST_TIMEOUT, false, false);

    //expect one more retry (2nd retry).
    mock()
        .expectOneCall("MDRM_API_PerformRequest")
        .withParameter("user_tag", user_tag)
        .withOutputParameterReturning("request_handle", &mdrm_request_handle, sizeof(mdrm_request_handle))
        .ignoreOtherParameters()
        .andReturnValue(0);

    // trigger alarm.
    CMediaSessionAlarmMgr::MSPAlarmCallback((void*)0xdeadbeef);

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_AvcuCdmSessionContextDeletion(&p_context_handle, &cdm_instance_handle, sessionInfo.sessionHandle);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_LAST_ERROR, EMD_PLANNER_PROP_MSP_SESSION_LAST_ERROR, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_STRATEGY_RECORD, EMD_PLANNER_PROP_STRATEGY_RECORD, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_BOOKING_STATUS, EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS, EMD_PLANNER_PROP_CONTENT_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_REASON, EMD_PLANNER_PROP_RECORD_REASON, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_IS_FAILED, EMD_PLANNER_PROP_IS_FAILED, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_COMPLETION_STATUS, EMD_PLANNER_PROP_DOWNLOAD_COMPLETION_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_EVENT_STATUS, EMD_PLANNER_PROP_XTV_EVENT_STATUS, SQL_DATATYPE_INTEGER);

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_ERROR_OCCURED)
        .ignoreOtherParameters();

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_COMPLETED)
        .ignoreOtherParameters();

    // download session destoryed as download completed
    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_DESTROYED)
        .ignoreOtherParameters();

    //Update session state to completed
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_STATE, EMD_PLANNER_PROP_MSP_SESSION_STATE, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_LIST_POSITION, EMD_PLANNER_PROP_MSP_LIST_POSITION, SQL_DATATYPE_INTEGER);

    // 2nd retry attempt also timeout, download should fail.
    ExpectOneCall_ProvResp(session_handle, MDRM_API_STATUS_REQUEST_TIMEOUT, false, true);
 
    CHECK_EQUAL(MSP_STATUS_OK, MSP_DestroyContext(session_context_handle));
}

TEST(AbrVodDownload, provisioning_request_timeout_max_retry_count_two_first_retry_timeout_but_second_retry_passed)
{
    MEDIA_SESSION_HANDLE session_handle;
    AVCU_API_CONTEXT_HANDLE p_context_handle;
    MEDIA_SESSION_EVENT session_event;
    AVCU_CDM_API_INSTANCE_HANDLE cdm_instance_handle;
    AVCU_API_SESSION_CREATION_INFO sessionInfo;
    MEDIA_SESSION_STATE session_state = E_SESSION_STATE_UNDEF;
    SESSION_CONTEXT_HANDLE session_context_handle;
    DBP_CONTENT_ELEMENT_Comparator content_element_comparator;
    AVCU_API_SESSION_CREATION_INFO_Copier avcu_api_session_creation_info_copier;
    ULONG retry_count = 2U;

    mock().installCopier("AVCU_API_SESSION_CREATION_INFO", avcu_api_session_creation_info_copier);
    mock().installComparator("DBP_CONTENT_ELEMENT", content_element_comparator);

    MSP_SetProperty(E_MSP_PROP_RETRY_COUNT, &retry_count);

    XRCM_JOB_HANDLE  job_handle = 0xdeadbeef;
    ExpectOneCall_CreateSession(&session_handle, &p_context_handle, &cdm_instance_handle, &sessionInfo, &session_context_handle, &job_handle);

    CAbrVodDldSession *vodDldSession =  reinterpret_cast<CAbrVodDldSession*>(session_handle);

    //download progress notification handling
     ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 1%
     AVCU_API_STATISTICS statistics = {0};
     statistics.abr.downloadProgressPercentage = 1U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 5%
     statistics.abr.downloadProgressPercentage = 5U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 100%
     statistics.abr.downloadProgressPercentage = 100U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

    ExpectOneCall_ProvReq(session_handle, true);

    ExpectOneCall_ProvResp(session_handle, MDRM_API_STATUS_REQUEST_TIMEOUT, false, false);

    //expect provisioning request due to retry.
    MDRM_API_REQUEST_HANDLE mdrm_request_handle = 0xbbccffee;
    uintptr_t user_tag = (uintptr_t)session_handle;

    mock()
        .expectOneCall("MDRM_API_PerformRequest")
        .withParameter("user_tag", user_tag)
        .withOutputParameterReturning("request_handle", &mdrm_request_handle, sizeof(mdrm_request_handle))
        .ignoreOtherParameters()
        .andReturnValue(0);

    CMediaSessionAlarmMgr::MSPAlarmCallback((void*)0xdeadbeef);

    // Fail the first retry attempt. This will set the alarm and go.
    ExpectOneCall_ProvResp(session_handle, MDRM_API_STATUS_REQUEST_TIMEOUT, false, false);

    //expect one more retry (2nd retry).
    mock()
        .expectOneCall("MDRM_API_PerformRequest")
        .withParameter("user_tag", user_tag)
        .withOutputParameterReturning("request_handle", &mdrm_request_handle, sizeof(mdrm_request_handle))
        .ignoreOtherParameters()
        .andReturnValue(0);

    // trigger alarm.
    CMediaSessionAlarmMgr::MSPAlarmCallback((void*)0xdeadbeef);

    // 2nd retry attempt passed
    ExpectOneCall_ProvResp(session_handle, MDRM_API_STATUS_OK, false, true);

    // stop session handling.
    ExpectOneCall_StopSession(session_handle, p_context_handle, cdm_instance_handle, sessionInfo, session_context_handle);
}

TEST(AbrVodDownload, license_request_max_retry_zero_auth_token_req_timeout_and_download_failed)
{
    MEDIA_SESSION_HANDLE session_handle;
    AVCU_API_CONTEXT_HANDLE p_context_handle;
    MEDIA_SESSION_EVENT session_event;
    AVCU_CDM_API_INSTANCE_HANDLE cdm_instance_handle;
    AVCU_API_SESSION_CREATION_INFO sessionInfo;
    MEDIA_SESSION_STATE session_state = E_SESSION_STATE_UNDEF;
    SESSION_CONTEXT_HANDLE session_context_handle;
    DBP_CONTENT_ELEMENT_Comparator content_element_comparator;
    AVCU_API_SESSION_CREATION_INFO_Copier avcu_api_session_creation_info_copier;
    ULONG retry_count = 0;

    mock().installCopier("AVCU_API_SESSION_CREATION_INFO", avcu_api_session_creation_info_copier);
    mock().installComparator("DBP_CONTENT_ELEMENT", content_element_comparator);

    MSP_SetProperty(E_MSP_PROP_RETRY_COUNT, &retry_count);

    XRCM_JOB_HANDLE  job_handle = 0xdeadbeef;
    ExpectOneCall_CreateSession(&session_handle, &p_context_handle, &cdm_instance_handle, &sessionInfo, &session_context_handle, &job_handle);

    CAbrVodDldSession *vodDldSession =  reinterpret_cast<CAbrVodDldSession*>(session_handle);

    //download progress notification handling
     ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 1%
     AVCU_API_STATISTICS statistics = {0};
     statistics.abr.downloadProgressPercentage = 1U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 5%
     statistics.abr.downloadProgressPercentage = 5U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 100%
     statistics.abr.downloadProgressPercentage = 100U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

    ExpectOneCall_AuthLicReq(session_handle, false, true);

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_AvcuCdmSessionContextDeletion(&p_context_handle, &cdm_instance_handle, sessionInfo.sessionHandle);

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_LAST_ERROR, EMD_PLANNER_PROP_MSP_SESSION_LAST_ERROR, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_STRATEGY_RECORD, EMD_PLANNER_PROP_STRATEGY_RECORD, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_BOOKING_STATUS, EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS, EMD_PLANNER_PROP_CONTENT_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_REASON, EMD_PLANNER_PROP_RECORD_REASON, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_IS_FAILED, EMD_PLANNER_PROP_IS_FAILED, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_COMPLETION_STATUS, EMD_PLANNER_PROP_DOWNLOAD_COMPLETION_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_EVENT_STATUS, EMD_PLANNER_PROP_XTV_EVENT_STATUS, SQL_DATATYPE_INTEGER);

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_ERROR_OCCURED)
        .ignoreOtherParameters();

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_COMPLETED)
        .ignoreOtherParameters();

    // download session destoryed as download completed
    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_DESTROYED)
        .ignoreOtherParameters();

    //Update session state to completed
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_STATE, EMD_PLANNER_PROP_MSP_SESSION_STATE, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_LIST_POSITION, EMD_PLANNER_PROP_MSP_LIST_POSITION, SQL_DATATYPE_INTEGER);

    ExpectOneCall_AuthLicResp(session_handle, HTTP_API_ASYNC_EVENT_ERROR, MDRM_API_STATUS_OK,
                             false, false, false, false, true);

    CHECK_EQUAL(MSP_STATUS_OK, MSP_DestroyContext(session_context_handle));
}

TEST(AbrVodDownload, license_request_max_retry_two_auth_token_req_timeout_and_download_failed)
{
    MEDIA_SESSION_HANDLE session_handle;
    AVCU_API_CONTEXT_HANDLE p_context_handle;
    MEDIA_SESSION_EVENT session_event;
    AVCU_CDM_API_INSTANCE_HANDLE cdm_instance_handle;
    AVCU_API_SESSION_CREATION_INFO sessionInfo;
    MEDIA_SESSION_STATE session_state = E_SESSION_STATE_UNDEF;
    SESSION_CONTEXT_HANDLE session_context_handle;
    DBP_CONTENT_ELEMENT_Comparator content_element_comparator;
    AVCU_API_SESSION_CREATION_INFO_Copier avcu_api_session_creation_info_copier;
    ULONG retry_count = 2;

    mock().installCopier("AVCU_API_SESSION_CREATION_INFO", avcu_api_session_creation_info_copier);
    mock().installComparator("DBP_CONTENT_ELEMENT", content_element_comparator);

    MSP_SetProperty(E_MSP_PROP_RETRY_COUNT, &retry_count);

    XRCM_JOB_HANDLE  job_handle = 0xdeadbeef;
    ExpectOneCall_CreateSession(&session_handle, &p_context_handle, &cdm_instance_handle, &sessionInfo, &session_context_handle, &job_handle);

    CAbrVodDldSession *vodDldSession =  reinterpret_cast<CAbrVodDldSession*>(session_handle);

    //download progress notification handling
     ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 1%
     AVCU_API_STATISTICS statistics = {0};
     statistics.abr.downloadProgressPercentage = 1U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 5%
     statistics.abr.downloadProgressPercentage = 5U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 100%
     statistics.abr.downloadProgressPercentage = 100U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

    ExpectOneCall_AuthLicReq(session_handle, false, true);

    //auth request timeout
    ExpectOneCall_AuthLicResp(session_handle, HTTP_API_ASYNC_EVENT_ERROR, MDRM_API_STATUS_OK,
                              false, false, false, false, false);

    //expect authentication request due to retry.
    // expect vws server port read
    SYSTEMCONFIG_HANDLE cfg_handle = 0xddccbbaa;
    uint32_t vws_server_port = 8080;
    HTTP_API_Handle_t *http_session_handle;
    http_session_handle = (void*)0xaabbccdd;

    ExpectOneCall_GetVwsServerPort(&cfg_handle, &vws_server_port);
    // expect download ID property
    ExpectOneCall_GetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DOWNLOAD_ID);
    // expect file close
    mock()
        .expectOneCall("SYSTEMCONFIG_CloseFile")
        .withParameter("handle", cfg_handle)
        .andReturnValue(SYSTEMCONFIG_STATUS_OK);
    // expect http Init
    mock()
        .expectOneCall("HTTPCLIENT_API_Initialise")
        .andReturnValue(0);
    // expect http async request.
    mock()
        .expectOneCall("HTTPCLIENT_API_SendAsyncRequest")
        .withParameter("requestMethod", HTTP_REQUEST_METHOD_GET)
        .withParameter("user_data", (unsigned long long int)session_handle)
        .withParameter("req_header_options", (void*)NULL)
        .withParameter("req_header_options_len", 0)
        .withOutputParameterReturning("session_handle", &http_session_handle, sizeof(http_session_handle))
        .andReturnValue(0);

    CMediaSessionAlarmMgr::MSPAlarmCallback((void*)0xdeadbeef);

    //auth request timeout
    ExpectOneCall_AuthLicResp(session_handle, HTTP_API_ASYNC_EVENT_ERROR, MDRM_API_STATUS_OK,
                             false, false, false, false, false);

    //expect authentication request due to retry.
    ExpectOneCall_GetVwsServerPort(&cfg_handle, &vws_server_port);
    // expect download ID property
    ExpectOneCall_GetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DOWNLOAD_ID);
    // expect file close
    mock()
        .expectOneCall("SYSTEMCONFIG_CloseFile")
        .withParameter("handle", cfg_handle)
        .andReturnValue(SYSTEMCONFIG_STATUS_OK);
    // expect http Init
    mock()
        .expectOneCall("HTTPCLIENT_API_Initialise")
        .andReturnValue(0);
    // expect http async request.
    mock()
        .expectOneCall("HTTPCLIENT_API_SendAsyncRequest")
        .withParameter("requestMethod", HTTP_REQUEST_METHOD_GET)
        .withParameter("user_data", (unsigned long long int)session_handle)
        .withParameter("req_header_options", (void*)NULL)
        .withParameter("req_header_options_len", 0)
        .withOutputParameterReturning("session_handle", &http_session_handle, sizeof(http_session_handle))
        .andReturnValue(0);

    CMediaSessionAlarmMgr::MSPAlarmCallback((void*)0xdeadbeef);

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_AvcuCdmSessionContextDeletion(&p_context_handle, &cdm_instance_handle, sessionInfo.sessionHandle);

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_LAST_ERROR, EMD_PLANNER_PROP_MSP_SESSION_LAST_ERROR, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_STRATEGY_RECORD, EMD_PLANNER_PROP_STRATEGY_RECORD, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_BOOKING_STATUS, EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS, EMD_PLANNER_PROP_CONTENT_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_REASON, EMD_PLANNER_PROP_RECORD_REASON, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_IS_FAILED, EMD_PLANNER_PROP_IS_FAILED, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_COMPLETION_STATUS, EMD_PLANNER_PROP_DOWNLOAD_COMPLETION_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_EVENT_STATUS, EMD_PLANNER_PROP_XTV_EVENT_STATUS, SQL_DATATYPE_INTEGER);

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_ERROR_OCCURED)
        .ignoreOtherParameters();

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_COMPLETED)
        .ignoreOtherParameters();

    // download session destoryed as download completed
    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_DESTROYED)
        .ignoreOtherParameters();

    //Update session state to completed
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_STATE, EMD_PLANNER_PROP_MSP_SESSION_STATE, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_LIST_POSITION, EMD_PLANNER_PROP_MSP_LIST_POSITION, SQL_DATATYPE_INTEGER);

    ExpectOneCall_AuthLicResp(session_handle, HTTP_API_ASYNC_EVENT_ERROR, MDRM_API_STATUS_OK,
                              false, false, false, false, true);

    CHECK_EQUAL(MSP_STATUS_OK, MSP_DestroyContext(session_context_handle));
}

TEST(AbrVodDownload, license_request_max_retry_two_first_auth_token_req_timeout_but_second_retry_passed)
{
    MEDIA_SESSION_HANDLE session_handle;
    AVCU_API_CONTEXT_HANDLE p_context_handle;
    MEDIA_SESSION_EVENT session_event;
    AVCU_CDM_API_INSTANCE_HANDLE cdm_instance_handle;
    AVCU_API_SESSION_CREATION_INFO sessionInfo;
    MEDIA_SESSION_STATE session_state = E_SESSION_STATE_UNDEF;
    SESSION_CONTEXT_HANDLE session_context_handle;
    DBP_CONTENT_ELEMENT_Comparator content_element_comparator;
    AVCU_API_SESSION_CREATION_INFO_Copier avcu_api_session_creation_info_copier;
    ULONG retry_count = 2;

    mock().installCopier("AVCU_API_SESSION_CREATION_INFO", avcu_api_session_creation_info_copier);
    mock().installComparator("DBP_CONTENT_ELEMENT", content_element_comparator);

    MSP_SetProperty(E_MSP_PROP_RETRY_COUNT, &retry_count);

    XRCM_JOB_HANDLE  job_handle = 0xdeadbeef;
    ExpectOneCall_CreateSession(&session_handle, &p_context_handle, &cdm_instance_handle, &sessionInfo, &session_context_handle, &job_handle);

    CAbrVodDldSession *vodDldSession =  reinterpret_cast<CAbrVodDldSession*>(session_handle);

    //download progress notification handling
     ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 1%
     AVCU_API_STATISTICS statistics = {0};
     statistics.abr.downloadProgressPercentage = 1U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 5%
     statistics.abr.downloadProgressPercentage = 5U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 100%
     statistics.abr.downloadProgressPercentage = 100U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

    ExpectOneCall_AuthLicReq(session_handle, false, true);

    //auth request timeout
    ExpectOneCall_AuthLicResp(session_handle, HTTP_API_ASYNC_EVENT_ERROR, MDRM_API_STATUS_OK,
                             false, false, false, false, false);

    //expect authentication request due to retry.
    SYSTEMCONFIG_HANDLE cfg_handle = 0xddccbbaa;
    uint32_t vws_server_port = 8080;
    HTTP_API_Handle_t *http_session_handle;
    http_session_handle = (void*)0xaabbccdd;

    // expect vws server port read
    ExpectOneCall_GetVwsServerPort(&cfg_handle, &vws_server_port);
    // expect download ID property
    ExpectOneCall_GetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DOWNLOAD_ID);
    // expect file close
    mock()
        .expectOneCall("SYSTEMCONFIG_CloseFile")
        .withParameter("handle", cfg_handle)
        .andReturnValue(SYSTEMCONFIG_STATUS_OK);
    // expect http Init
    mock()
        .expectOneCall("HTTPCLIENT_API_Initialise")
        .andReturnValue(0);
    // expect http async request.
    mock()
        .expectOneCall("HTTPCLIENT_API_SendAsyncRequest")
        .withParameter("requestMethod", HTTP_REQUEST_METHOD_GET)
        .withParameter("user_data", (unsigned long long int)session_handle)
        .withParameter("req_header_options", (void*)NULL)
        .withParameter("req_header_options_len", 0)
        .withOutputParameterReturning("session_handle", &http_session_handle, sizeof(http_session_handle))
        .andReturnValue(0);

    // alarm fired
    CMediaSessionAlarmMgr::MSPAlarmCallback((void*)0xdeadbeef);

    //auth request passed
    ExpectOneCall_AuthLicResp(session_handle, HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED, MDRM_API_STATUS_OK,
                             true, true, true, false, true);
    // stop session handling.
    ExpectOneCall_StopSession(session_handle, p_context_handle, cdm_instance_handle, sessionInfo, session_context_handle);
}

TEST(AbrVodDownload, license_request_timeout_max_retry_zero_and_download_failed)
{
    MEDIA_SESSION_HANDLE session_handle;
    AVCU_API_CONTEXT_HANDLE p_context_handle;
    MEDIA_SESSION_EVENT session_event;
    AVCU_CDM_API_INSTANCE_HANDLE cdm_instance_handle;
    AVCU_API_SESSION_CREATION_INFO sessionInfo;
    MEDIA_SESSION_STATE session_state = E_SESSION_STATE_UNDEF;
    SESSION_CONTEXT_HANDLE session_context_handle;
    DBP_CONTENT_ELEMENT_Comparator content_element_comparator;
    AVCU_API_SESSION_CREATION_INFO_Copier avcu_api_session_creation_info_copier;
    ULONG retry_count = 0;

    mock().installCopier("AVCU_API_SESSION_CREATION_INFO", avcu_api_session_creation_info_copier);
    mock().installComparator("DBP_CONTENT_ELEMENT", content_element_comparator);

    MSP_SetProperty(E_MSP_PROP_RETRY_COUNT, &retry_count);

    XRCM_JOB_HANDLE  job_handle = 0xdeadbeef;
    ExpectOneCall_CreateSession(&session_handle, &p_context_handle, &cdm_instance_handle, &sessionInfo, &session_context_handle, &job_handle);

    CAbrVodDldSession *vodDldSession =  reinterpret_cast<CAbrVodDldSession*>(session_handle);

    //download progress notification handling
     ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 1%
     AVCU_API_STATISTICS statistics = {0};
     statistics.abr.downloadProgressPercentage = 1U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 5%
     statistics.abr.downloadProgressPercentage = 5U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 100%
     statistics.abr.downloadProgressPercentage = 100U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

    ExpectOneCall_AuthLicReq(session_handle, false, true);

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_AvcuCdmSessionContextDeletion(&p_context_handle, &cdm_instance_handle, sessionInfo.sessionHandle);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_LAST_ERROR, EMD_PLANNER_PROP_MSP_SESSION_LAST_ERROR, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_STRATEGY_RECORD, EMD_PLANNER_PROP_STRATEGY_RECORD, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_BOOKING_STATUS, EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS, EMD_PLANNER_PROP_CONTENT_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_REASON, EMD_PLANNER_PROP_RECORD_REASON, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_IS_FAILED, EMD_PLANNER_PROP_IS_FAILED, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_COMPLETION_STATUS, EMD_PLANNER_PROP_DOWNLOAD_COMPLETION_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_EVENT_STATUS, EMD_PLANNER_PROP_XTV_EVENT_STATUS, SQL_DATATYPE_INTEGER);

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_ERROR_OCCURED)
        .ignoreOtherParameters();

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_COMPLETED)
        .ignoreOtherParameters();

    // download session destoryed as download completed
    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_DESTROYED)
        .ignoreOtherParameters();

    //Update session state to completed
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_STATE, EMD_PLANNER_PROP_MSP_SESSION_STATE, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_LIST_POSITION, EMD_PLANNER_PROP_MSP_LIST_POSITION, SQL_DATATYPE_INTEGER);

    //license request timeout
    ExpectOneCall_AuthLicResp(session_handle, HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED, MDRM_API_STATUS_REQUEST_TIMEOUT,
                             true, true, true, false, true);

    CHECK_EQUAL(MSP_STATUS_OK, MSP_DestroyContext(session_context_handle));
}

TEST(AbrVodDownload, license_request_timeout_max_retry_two_and_download_failed)
{
    MEDIA_SESSION_HANDLE session_handle;
    AVCU_API_CONTEXT_HANDLE p_context_handle;
    MEDIA_SESSION_EVENT session_event;
    AVCU_CDM_API_INSTANCE_HANDLE cdm_instance_handle;
    AVCU_API_SESSION_CREATION_INFO sessionInfo;
    MEDIA_SESSION_STATE session_state = E_SESSION_STATE_UNDEF;
    SESSION_CONTEXT_HANDLE session_context_handle;
    DBP_CONTENT_ELEMENT_Comparator content_element_comparator;
    AVCU_API_SESSION_CREATION_INFO_Copier avcu_api_session_creation_info_copier;
    ULONG retry_count = 2;

    mock().installCopier("AVCU_API_SESSION_CREATION_INFO", avcu_api_session_creation_info_copier);
    mock().installComparator("DBP_CONTENT_ELEMENT", content_element_comparator);

    MSP_SetProperty(E_MSP_PROP_RETRY_COUNT, &retry_count);

    XRCM_JOB_HANDLE  job_handle = 0xdeadbeef;
    ExpectOneCall_CreateSession(&session_handle, &p_context_handle, &cdm_instance_handle, &sessionInfo, &session_context_handle, &job_handle);

    CAbrVodDldSession *vodDldSession =  reinterpret_cast<CAbrVodDldSession*>(session_handle);

    //download progress notification handling
     ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 1%
     AVCU_API_STATISTICS statistics = {0};
     statistics.abr.downloadProgressPercentage = 1U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 5%
     statistics.abr.downloadProgressPercentage = 5U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 100%
     statistics.abr.downloadProgressPercentage = 100U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

    ExpectOneCall_AuthLicReq(session_handle, false, true);

    //license request timeout
    ExpectOneCall_AuthLicResp(session_handle, HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED, MDRM_API_STATUS_REQUEST_TIMEOUT, 
    	                      true, true, true, false, false);

    //expect authentication and license request due to retry.
    SYSTEMCONFIG_HANDLE cfg_handle = 0xddccbbaa;
    uint32_t vws_server_port = 8080;
    HTTP_API_Handle_t *http_session_handle;
    http_session_handle = (void*)0xaabbccdd;

    // expect vws server port read
    ExpectOneCall_GetVwsServerPort(&cfg_handle, &vws_server_port);
    // expect download ID property
    ExpectOneCall_GetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DOWNLOAD_ID);
    // expect file close
    mock()
        .expectOneCall("SYSTEMCONFIG_CloseFile")
        .withParameter("handle", cfg_handle)
        .andReturnValue(SYSTEMCONFIG_STATUS_OK);
    // expect http Init
    mock()
        .expectOneCall("HTTPCLIENT_API_Initialise")
        .andReturnValue(0);
    // expect http async request.
    mock()
        .expectOneCall("HTTPCLIENT_API_SendAsyncRequest")
        .withParameter("requestMethod", HTTP_REQUEST_METHOD_GET)
        .withParameter("user_data", (unsigned long long int)session_handle)
        .withParameter("req_header_options", (void*)NULL)
        .withParameter("req_header_options_len", 0)
        .withOutputParameterReturning("session_handle", &http_session_handle, sizeof(http_session_handle))
        .andReturnValue(0);

    // Alarm fired
    CMediaSessionAlarmMgr::MSPAlarmCallback((void*)0xdeadbeef);

    //license request timeout
    ExpectOneCall_AuthLicResp(session_handle, HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED, MDRM_API_STATUS_REQUEST_TIMEOUT, 
    	                      true, true, true, false, false);

    //expect another authentication request due to retry.
    ExpectOneCall_GetVwsServerPort(&cfg_handle, &vws_server_port);
    // expect download ID property
    ExpectOneCall_GetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DOWNLOAD_ID);
    // expect file close
    mock()
        .expectOneCall("SYSTEMCONFIG_CloseFile")
        .withParameter("handle", cfg_handle)
        .andReturnValue(SYSTEMCONFIG_STATUS_OK);
    // expect http Init
    mock()
        .expectOneCall("HTTPCLIENT_API_Initialise")
        .andReturnValue(0);
    // expect http async request.
    mock()
        .expectOneCall("HTTPCLIENT_API_SendAsyncRequest")
        .withParameter("requestMethod", HTTP_REQUEST_METHOD_GET)
        .withParameter("user_data", (unsigned long long int)session_handle)
        .withParameter("req_header_options", (void*)NULL)
        .withParameter("req_header_options_len", 0)
        .withOutputParameterReturning("session_handle", &http_session_handle, sizeof(http_session_handle))
        .andReturnValue(0);

    // Alarm fired
    CMediaSessionAlarmMgr::MSPAlarmCallback((void*)0xdeadbeef);

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_AvcuCdmSessionContextDeletion(&p_context_handle, &cdm_instance_handle, sessionInfo.sessionHandle);

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_LAST_ERROR, EMD_PLANNER_PROP_MSP_SESSION_LAST_ERROR, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_STRATEGY_RECORD, EMD_PLANNER_PROP_STRATEGY_RECORD, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_BOOKING_STATUS, EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS, EMD_PLANNER_PROP_CONTENT_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_REASON, EMD_PLANNER_PROP_RECORD_REASON, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_IS_FAILED, EMD_PLANNER_PROP_IS_FAILED, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_COMPLETION_STATUS, EMD_PLANNER_PROP_DOWNLOAD_COMPLETION_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_EVENT_STATUS, EMD_PLANNER_PROP_XTV_EVENT_STATUS, SQL_DATATYPE_INTEGER);

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_ERROR_OCCURED)
        .ignoreOtherParameters();

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_COMPLETED)
        .ignoreOtherParameters();

    // download session destoryed as download completed
    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_DESTROYED)
        .ignoreOtherParameters();

    //Update session state to completed
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_STATE, EMD_PLANNER_PROP_MSP_SESSION_STATE, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_LIST_POSITION, EMD_PLANNER_PROP_MSP_LIST_POSITION, SQL_DATATYPE_INTEGER);

    // second retry also timeout
    ExpectOneCall_AuthLicResp(session_handle, HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED, MDRM_API_STATUS_REQUEST_TIMEOUT,
                             true, true, true, false, true);

    CHECK_EQUAL(MSP_STATUS_OK, MSP_DestroyContext(session_context_handle));
}

TEST(AbrVodDownload, download_pause_cancel_while_provisioning_request_retry_timer_in_progress)
{
    MEDIA_SESSION_HANDLE session_handle;
    AVCU_API_CONTEXT_HANDLE p_context_handle;
    MEDIA_SESSION_EVENT session_event;
    AVCU_CDM_API_INSTANCE_HANDLE cdm_instance_handle;
    AVCU_API_SESSION_CREATION_INFO sessionInfo;
    MEDIA_SESSION_STATE session_state = E_SESSION_STATE_UNDEF;
    SESSION_CONTEXT_HANDLE session_context_handle;
    DBP_CONTENT_ELEMENT_Comparator content_element_comparator;
    AVCU_API_SESSION_CREATION_INFO_Copier avcu_api_session_creation_info_copier;
    ULONG retry_count = 2U;

    mock().installCopier("AVCU_API_SESSION_CREATION_INFO", avcu_api_session_creation_info_copier);
    mock().installComparator("DBP_CONTENT_ELEMENT", content_element_comparator);

    MSP_SetProperty(E_MSP_PROP_RETRY_COUNT, &retry_count);

    XRCM_JOB_HANDLE  job_handle = 0xdeadbeef;
    ExpectOneCall_CreateSession(&session_handle, &p_context_handle, &cdm_instance_handle, &sessionInfo, &session_context_handle, &job_handle);

    CAbrVodDldSession *vodDldSession =  reinterpret_cast<CAbrVodDldSession*>(session_handle);

    //download progress notification handling
     ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 1%
     AVCU_API_STATISTICS statistics = {0};
     statistics.abr.downloadProgressPercentage = 1U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 5%
     statistics.abr.downloadProgressPercentage = 5U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 100%
     statistics.abr.downloadProgressPercentage = 100U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

    ExpectOneCall_ProvReq(session_handle, true);

    ExpectOneCall_ProvResp(session_handle, MDRM_API_STATUS_REQUEST_TIMEOUT, false, false);

    //download pause/cancel while retry timer is in progress.
    // expect one cancel alarm
    void *handle = (void*)0xdeadbeef;
    mock()
        .expectOneCall("CORE_CancelAlarm")
        .withParameter("handle", handle);

    // stop session handling.
    ExpectOneCall_StopSession(session_handle, p_context_handle, cdm_instance_handle, sessionInfo, session_context_handle);
}

TEST(AbrVodDownload, download_pause_cancel_while_auth_token_request_retry_timer_in_progress)
{
    MEDIA_SESSION_HANDLE session_handle;
    AVCU_API_CONTEXT_HANDLE p_context_handle;
    MEDIA_SESSION_EVENT session_event;
    AVCU_CDM_API_INSTANCE_HANDLE cdm_instance_handle;
    AVCU_API_SESSION_CREATION_INFO sessionInfo;
    MEDIA_SESSION_STATE session_state = E_SESSION_STATE_UNDEF;
    SESSION_CONTEXT_HANDLE session_context_handle;
    DBP_CONTENT_ELEMENT_Comparator content_element_comparator;
    AVCU_API_SESSION_CREATION_INFO_Copier avcu_api_session_creation_info_copier;
    ULONG retry_count = 2;

    mock().installCopier("AVCU_API_SESSION_CREATION_INFO", avcu_api_session_creation_info_copier);
    mock().installComparator("DBP_CONTENT_ELEMENT", content_element_comparator);

    MSP_SetProperty(E_MSP_PROP_RETRY_COUNT, &retry_count);

    XRCM_JOB_HANDLE  job_handle = 0xdeadbeef;
    ExpectOneCall_CreateSession(&session_handle, &p_context_handle, &cdm_instance_handle, &sessionInfo, &session_context_handle, &job_handle);

    CAbrVodDldSession *vodDldSession =  reinterpret_cast<CAbrVodDldSession*>(session_handle);

    //download progress notification handling
     ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 1%
     AVCU_API_STATISTICS statistics = {0};
     statistics.abr.downloadProgressPercentage = 1U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 5%
     statistics.abr.downloadProgressPercentage = 5U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 100%
     statistics.abr.downloadProgressPercentage = 100U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

    ExpectOneCall_AuthLicReq(session_handle, false, true);

    //auth request timeout
    ExpectOneCall_AuthLicResp(session_handle, HTTP_API_ASYNC_EVENT_ERROR, MDRM_API_STATUS_OK,
                              false, false, false, false, false);

    //download pause/cancel while retry timer is in progress.
    // expect one cancel alarm
    void *handle = (void*)0xdeadbeef;
    mock()
        .expectOneCall("CORE_CancelAlarm")
        .withParameter("handle", handle);

    // stop session handling.
    ExpectOneCall_StopSession(session_handle, p_context_handle, cdm_instance_handle, sessionInfo, session_context_handle);
}

TEST(AbrVodDownload, download_pause_cancel_while_license_request_retry_timer_in_prgoress)
{
    MEDIA_SESSION_HANDLE session_handle;
    AVCU_API_CONTEXT_HANDLE p_context_handle;
    MEDIA_SESSION_EVENT session_event;
    AVCU_CDM_API_INSTANCE_HANDLE cdm_instance_handle;
    AVCU_API_SESSION_CREATION_INFO sessionInfo;
    MEDIA_SESSION_STATE session_state = E_SESSION_STATE_UNDEF;
    SESSION_CONTEXT_HANDLE session_context_handle;
    DBP_CONTENT_ELEMENT_Comparator content_element_comparator;
    AVCU_API_SESSION_CREATION_INFO_Copier avcu_api_session_creation_info_copier;
    ULONG retry_count = 2;

    mock().installCopier("AVCU_API_SESSION_CREATION_INFO", avcu_api_session_creation_info_copier);
    mock().installComparator("DBP_CONTENT_ELEMENT", content_element_comparator);

    MSP_SetProperty(E_MSP_PROP_RETRY_COUNT, &retry_count);

    XRCM_JOB_HANDLE  job_handle = 0xdeadbeef;
    ExpectOneCall_CreateSession(&session_handle, &p_context_handle, &cdm_instance_handle, &sessionInfo, &session_context_handle, &job_handle);

    CAbrVodDldSession *vodDldSession =  reinterpret_cast<CAbrVodDldSession*>(session_handle);

    //download progress notification handling
     ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 1%
     AVCU_API_STATISTICS statistics = {0};
     statistics.abr.downloadProgressPercentage = 1U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 5%
     statistics.abr.downloadProgressPercentage = 5U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 100%
     statistics.abr.downloadProgressPercentage = 100U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

    ExpectOneCall_AuthLicReq(session_handle, false, true);

    //license request timeout
    ExpectOneCall_AuthLicResp(session_handle, HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED, MDRM_API_STATUS_REQUEST_TIMEOUT,
                              true, true, true, false, false);

    //download pause/cancel while retry timer is in progress.
    // expect one cancel alarm
    void *handle = (void*)0xdeadbeef;
    mock()
        .expectOneCall("CORE_CancelAlarm")
        .withParameter("handle", handle);

    // stop session handling.
    ExpectOneCall_StopSession(session_handle, p_context_handle, cdm_instance_handle, sessionInfo, session_context_handle);
}

TEST(AbrVodDownload, provisioning_request_internal_error)
{
    MEDIA_SESSION_HANDLE session_handle;
    AVCU_API_CONTEXT_HANDLE p_context_handle;
    MEDIA_SESSION_EVENT session_event;
    AVCU_CDM_API_INSTANCE_HANDLE cdm_instance_handle;
    AVCU_API_SESSION_CREATION_INFO sessionInfo;
    MEDIA_SESSION_STATE session_state = E_SESSION_STATE_UNDEF;
    SESSION_CONTEXT_HANDLE session_context_handle;
    DBP_CONTENT_ELEMENT_Comparator content_element_comparator;
    AVCU_API_SESSION_CREATION_INFO_Copier avcu_api_session_creation_info_copier;

    mock().installCopier("AVCU_API_SESSION_CREATION_INFO", avcu_api_session_creation_info_copier);
    mock().installComparator("DBP_CONTENT_ELEMENT", content_element_comparator);

    XRCM_JOB_HANDLE  job_handle = 0xdeadbeef;
    ExpectOneCall_CreateSession(&session_handle, &p_context_handle, &cdm_instance_handle, &sessionInfo, &session_context_handle, &job_handle);

    //download progress notification handling
     ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 1%
     AVCU_API_STATISTICS statistics = {0};
     statistics.abr.downloadProgressPercentage = 1U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 5%
     statistics.abr.downloadProgressPercentage = 5U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 100%
     statistics.abr.downloadProgressPercentage = 100U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

     // expect provisioning response with internal error.
     AVCU_CDM_API_DECRYPTER_HANDLE cdm_decrypter_handle = 0xaabbccdd;
     MDRM_API_REQUEST_HANDLE mdrm_request_handle = 0xbbccffee;

     mock()
        .expectOneCall("AVCU_CDM_API_ProvisionResponseUpdate")
        .withParameter("cdmDecrypterHandle", cdm_decrypter_handle)
        .withParameter("userData", (const void*)session_handle)
        .andReturnValue(AVCU_CDM_API_STATUS_OK);

    mock()
        .expectOneCall("MDRM_API_DestroyRequest")
        .withParameter("request_handle", mdrm_request_handle)
        .andReturnValue(MDRM_API_STATUS_OK);

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_AvcuCdmSessionContextDeletion(&p_context_handle, &cdm_instance_handle, sessionInfo.sessionHandle);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_LAST_ERROR, EMD_PLANNER_PROP_MSP_SESSION_LAST_ERROR, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_STRATEGY_RECORD, EMD_PLANNER_PROP_STRATEGY_RECORD, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_BOOKING_STATUS, EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS, EMD_PLANNER_PROP_CONTENT_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_REASON, EMD_PLANNER_PROP_RECORD_REASON, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_IS_FAILED, EMD_PLANNER_PROP_IS_FAILED, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_COMPLETION_STATUS, EMD_PLANNER_PROP_DOWNLOAD_COMPLETION_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_EVENT_STATUS, EMD_PLANNER_PROP_XTV_EVENT_STATUS, SQL_DATATYPE_INTEGER);

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_ERROR_OCCURED)
        .ignoreOtherParameters();

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_COMPLETED)
        .ignoreOtherParameters();

    // download session destoryed as download completed
    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_DESTROYED)
        .ignoreOtherParameters();

    //Update session state to completed
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_STATE, EMD_PLANNER_PROP_MSP_SESSION_STATE, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_LIST_POSITION, EMD_PLANNER_PROP_MSP_LIST_POSITION, SQL_DATATYPE_INTEGER);

    ExpectOneCall_ProvReq(session_handle, true, true);
 
    CHECK_EQUAL(MSP_STATUS_OK, MSP_DestroyContext(session_context_handle));
}

TEST(AbrVodDownload, auth_token_request_internal_error)
{
    MEDIA_SESSION_HANDLE session_handle;
    AVCU_API_CONTEXT_HANDLE p_context_handle;
    MEDIA_SESSION_EVENT session_event;
    AVCU_CDM_API_INSTANCE_HANDLE cdm_instance_handle;
    AVCU_API_SESSION_CREATION_INFO sessionInfo;
    MEDIA_SESSION_STATE session_state = E_SESSION_STATE_UNDEF;
    SESSION_CONTEXT_HANDLE session_context_handle;
    DBP_CONTENT_ELEMENT_Comparator content_element_comparator;
    AVCU_API_SESSION_CREATION_INFO_Copier avcu_api_session_creation_info_copier;

    mock().installCopier("AVCU_API_SESSION_CREATION_INFO", avcu_api_session_creation_info_copier);
    mock().installComparator("DBP_CONTENT_ELEMENT", content_element_comparator);

    XRCM_JOB_HANDLE  job_handle = 0xdeadbeef;
    ExpectOneCall_CreateSession(&session_handle, &p_context_handle, &cdm_instance_handle, &sessionInfo, &session_context_handle, &job_handle);

    CAbrVodDldSession *vodDldSession =  reinterpret_cast<CAbrVodDldSession*>(session_handle);

    //download progress notification handling
     ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 1%
     AVCU_API_STATISTICS statistics = {0};
     statistics.abr.downloadProgressPercentage = 1U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 5%
     statistics.abr.downloadProgressPercentage = 5U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 100%
     statistics.abr.downloadProgressPercentage = 100U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

     // expect license response with internal error.
     AVCU_CDM_API_DECRYPTER_HANDLE cdm_decrypter_handle = 0xaabbccdd;
     HTTP_API_Handle_t *http_session_handle = (void*)0xaabbccdd;

     mock()
        .expectOneCall("AVCU_CDM_API_MediaKeyUpdate")
        .withParameter("cdmDecrypterHandle", cdm_decrypter_handle)
        .withParameter("userData", (const void*)session_handle)
        .andReturnValue(AVCU_CDM_API_STATUS_OK);

    mock()
        .expectOneCall("HTTP_API_SessionDestroy")
        .withParameter("session_handle", http_session_handle);

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_AvcuCdmSessionContextDeletion(&p_context_handle, &cdm_instance_handle, sessionInfo.sessionHandle);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_LAST_ERROR, EMD_PLANNER_PROP_MSP_SESSION_LAST_ERROR, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_STRATEGY_RECORD, EMD_PLANNER_PROP_STRATEGY_RECORD, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_BOOKING_STATUS, EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS, EMD_PLANNER_PROP_CONTENT_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_REASON, EMD_PLANNER_PROP_RECORD_REASON, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_IS_FAILED, EMD_PLANNER_PROP_IS_FAILED, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_COMPLETION_STATUS, EMD_PLANNER_PROP_DOWNLOAD_COMPLETION_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_EVENT_STATUS, EMD_PLANNER_PROP_XTV_EVENT_STATUS, SQL_DATATYPE_INTEGER);

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_ERROR_OCCURED)
        .ignoreOtherParameters();

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_COMPLETED)
        .ignoreOtherParameters();

    // download session destoryed as download completed
    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_DESTROYED)
        .ignoreOtherParameters();

    //Update session state to completed
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_STATE, EMD_PLANNER_PROP_MSP_SESSION_STATE, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_LIST_POSITION, EMD_PLANNER_PROP_MSP_LIST_POSITION, SQL_DATATYPE_INTEGER);

    ExpectOneCall_AuthLicReq(session_handle, false, true, true);

    CHECK_EQUAL(MSP_STATUS_OK, MSP_DestroyContext(session_context_handle));
}

TEST(AbrVodDownload, license_request_internal_error)
{
    MEDIA_SESSION_HANDLE session_handle;
    AVCU_API_CONTEXT_HANDLE p_context_handle;
    MEDIA_SESSION_EVENT session_event;
    AVCU_CDM_API_INSTANCE_HANDLE cdm_instance_handle;
    AVCU_API_SESSION_CREATION_INFO sessionInfo;
    MEDIA_SESSION_STATE session_state = E_SESSION_STATE_UNDEF;
    SESSION_CONTEXT_HANDLE session_context_handle;
    DBP_CONTENT_ELEMENT_Comparator content_element_comparator;
    AVCU_API_SESSION_CREATION_INFO_Copier avcu_api_session_creation_info_copier;

    mock().installCopier("AVCU_API_SESSION_CREATION_INFO", avcu_api_session_creation_info_copier);
    mock().installComparator("DBP_CONTENT_ELEMENT", content_element_comparator);

    XRCM_JOB_HANDLE  job_handle = 0xdeadbeef;
    ExpectOneCall_CreateSession(&session_handle, &p_context_handle, &cdm_instance_handle, &sessionInfo, &session_context_handle, &job_handle);

    CAbrVodDldSession *vodDldSession =  reinterpret_cast<CAbrVodDldSession*>(session_handle);

    //download progress notification handling
     ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 1%
     AVCU_API_STATISTICS statistics = {0};
     statistics.abr.downloadProgressPercentage = 1U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 5%
     statistics.abr.downloadProgressPercentage = 5U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 100%
     statistics.abr.downloadProgressPercentage = 100U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

    ExpectOneCall_AuthLicReq(session_handle, false, true);

    MDRM_API_REQUEST_HANDLE mdrm_request_handle = 0xbbccffee;
    mock()
        .expectOneCall("MDRM_API_DestroyRequest")
        .withParameter("request_handle", mdrm_request_handle)
        .andReturnValue(MDRM_API_STATUS_OK);

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_AvcuCdmSessionContextDeletion(&p_context_handle, &cdm_instance_handle, sessionInfo.sessionHandle);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_LAST_ERROR, EMD_PLANNER_PROP_MSP_SESSION_LAST_ERROR, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_STRATEGY_RECORD, EMD_PLANNER_PROP_STRATEGY_RECORD, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_BOOKING_STATUS, EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS, EMD_PLANNER_PROP_CONTENT_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_REASON, EMD_PLANNER_PROP_RECORD_REASON, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_IS_FAILED, EMD_PLANNER_PROP_IS_FAILED, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_COMPLETION_STATUS, EMD_PLANNER_PROP_DOWNLOAD_COMPLETION_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_EVENT_STATUS, EMD_PLANNER_PROP_XTV_EVENT_STATUS, SQL_DATATYPE_INTEGER);

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_ERROR_OCCURED)
        .ignoreOtherParameters();

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_COMPLETED)
        .ignoreOtherParameters();

    // download session destoryed as download completed
    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_DESTROYED)
        .ignoreOtherParameters();

    //Update session state to completed
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_STATE, EMD_PLANNER_PROP_MSP_SESSION_STATE, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_LIST_POSITION, EMD_PLANNER_PROP_MSP_LIST_POSITION, SQL_DATATYPE_INTEGER);

    ExpectOneCall_AuthLicResp(session_handle, HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED, MDRM_API_STATUS_NOT_OK,
                             true, true, false, false, true, true);

    CHECK_EQUAL(MSP_STATUS_OK, MSP_DestroyContext(session_context_handle));
}


TEST(AbrVodDownload, provisioning_request_update_error_unexpected)
{
    MEDIA_SESSION_HANDLE session_handle;
    AVCU_API_CONTEXT_HANDLE p_context_handle;
    MEDIA_SESSION_EVENT session_event;
    AVCU_CDM_API_INSTANCE_HANDLE cdm_instance_handle;
    AVCU_API_SESSION_CREATION_INFO sessionInfo;
    MEDIA_SESSION_STATE session_state = E_SESSION_STATE_UNDEF;
    SESSION_CONTEXT_HANDLE session_context_handle;
    DBP_CONTENT_ELEMENT_Comparator content_element_comparator;
    AVCU_API_SESSION_CREATION_INFO_Copier avcu_api_session_creation_info_copier;

    mock().installCopier("AVCU_API_SESSION_CREATION_INFO", avcu_api_session_creation_info_copier);
    mock().installComparator("DBP_CONTENT_ELEMENT", content_element_comparator);

    XRCM_JOB_HANDLE  job_handle = 0xdeadbeef;
    ExpectOneCall_CreateSession(&session_handle, &p_context_handle, &cdm_instance_handle, &sessionInfo, &session_context_handle, &job_handle);

    CAbrVodDldSession *vodDldSession =  reinterpret_cast<CAbrVodDldSession*>(session_handle);

    //download progress notification handling
     ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 1%
     AVCU_API_STATISTICS statistics = {0};
     statistics.abr.downloadProgressPercentage = 1U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 5%
     statistics.abr.downloadProgressPercentage = 5U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 100%
     statistics.abr.downloadProgressPercentage = 100U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

    ExpectOneCall_ProvReq(session_handle, true);

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_AvcuCdmSessionContextDeletion(&p_context_handle, &cdm_instance_handle, sessionInfo.sessionHandle);

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_LAST_ERROR, EMD_PLANNER_PROP_MSP_SESSION_LAST_ERROR, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_STRATEGY_RECORD, EMD_PLANNER_PROP_STRATEGY_RECORD, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_BOOKING_STATUS, EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS, EMD_PLANNER_PROP_CONTENT_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_REASON, EMD_PLANNER_PROP_RECORD_REASON, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_IS_FAILED, EMD_PLANNER_PROP_IS_FAILED, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_COMPLETION_STATUS, EMD_PLANNER_PROP_DOWNLOAD_COMPLETION_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_EVENT_STATUS, EMD_PLANNER_PROP_XTV_EVENT_STATUS, SQL_DATATYPE_INTEGER);

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_ERROR_OCCURED)
        .ignoreOtherParameters();

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_COMPLETED)
        .ignoreOtherParameters();

    // download session destoryed as download completed
    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_DESTROYED)
        .ignoreOtherParameters();

    //Update session state to completed
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_STATE, EMD_PLANNER_PROP_MSP_SESSION_STATE, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_LIST_POSITION, EMD_PLANNER_PROP_MSP_LIST_POSITION, SQL_DATATYPE_INTEGER);

    // expect update provisioning error.
    addProvLicUpdateExpectation(true, 9999);

    ExpectOneCall_ProvResp(session_handle, MDRM_API_STATUS_OK, false, true);
 
    CHECK_EQUAL(MSP_STATUS_OK, MSP_DestroyContext(session_context_handle));

    addProvLicUpdateExpectation(false, 0);
}

TEST(AbrVodDownload, provisioning_request_update_error_session_not_found)
{
    MEDIA_SESSION_HANDLE session_handle;
    AVCU_API_CONTEXT_HANDLE p_context_handle;
    MEDIA_SESSION_EVENT session_event;
    AVCU_CDM_API_INSTANCE_HANDLE cdm_instance_handle;
    AVCU_API_SESSION_CREATION_INFO sessionInfo;
    MEDIA_SESSION_STATE session_state = E_SESSION_STATE_UNDEF;
    SESSION_CONTEXT_HANDLE session_context_handle;
    DBP_CONTENT_ELEMENT_Comparator content_element_comparator;
    AVCU_API_SESSION_CREATION_INFO_Copier avcu_api_session_creation_info_copier;

    mock().installCopier("AVCU_API_SESSION_CREATION_INFO", avcu_api_session_creation_info_copier);
    mock().installComparator("DBP_CONTENT_ELEMENT", content_element_comparator);

    XRCM_JOB_HANDLE  job_handle = 0xdeadbeef;
    ExpectOneCall_CreateSession(&session_handle, &p_context_handle, &cdm_instance_handle, &sessionInfo, &session_context_handle, &job_handle);

    CAbrVodDldSession *vodDldSession =  reinterpret_cast<CAbrVodDldSession*>(session_handle);

    //download progress notification handling
     ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 1%
     AVCU_API_STATISTICS statistics = {0};
     statistics.abr.downloadProgressPercentage = 1U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 5%
     statistics.abr.downloadProgressPercentage = 5U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 100%
     statistics.abr.downloadProgressPercentage = 100U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

    ExpectOneCall_ProvReq(session_handle, true);

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_AvcuCdmSessionContextDeletion(&p_context_handle, &cdm_instance_handle, sessionInfo.sessionHandle);

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_LAST_ERROR, EMD_PLANNER_PROP_MSP_SESSION_LAST_ERROR, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_STRATEGY_RECORD, EMD_PLANNER_PROP_STRATEGY_RECORD, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_BOOKING_STATUS, EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS, EMD_PLANNER_PROP_CONTENT_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_REASON, EMD_PLANNER_PROP_RECORD_REASON, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_IS_FAILED, EMD_PLANNER_PROP_IS_FAILED, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_COMPLETION_STATUS, EMD_PLANNER_PROP_DOWNLOAD_COMPLETION_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_EVENT_STATUS, EMD_PLANNER_PROP_XTV_EVENT_STATUS, SQL_DATATYPE_INTEGER);

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_ERROR_OCCURED)
        .ignoreOtherParameters();

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_COMPLETED)
        .ignoreOtherParameters();

    // download session destoryed as download completed
    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_DESTROYED)
        .ignoreOtherParameters();

    //Update session state to completed
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_STATE, EMD_PLANNER_PROP_MSP_SESSION_STATE, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_LIST_POSITION, EMD_PLANNER_PROP_MSP_LIST_POSITION, SQL_DATATYPE_INTEGER);

    // expect update provisioning error.
    addProvLicUpdateExpectation(true, 102);

    ExpectOneCall_ProvResp(session_handle, MDRM_API_STATUS_OK, false, true);
 
    CHECK_EQUAL(MSP_STATUS_OK, MSP_DestroyContext(session_context_handle));

    addProvLicUpdateExpectation(false, 0);
}

TEST(AbrVodDownload, license_request_update_error_unexpected)
{
    MEDIA_SESSION_HANDLE session_handle;
    AVCU_API_CONTEXT_HANDLE p_context_handle;
    MEDIA_SESSION_EVENT session_event;
    AVCU_CDM_API_INSTANCE_HANDLE cdm_instance_handle;
    AVCU_API_SESSION_CREATION_INFO sessionInfo;
    MEDIA_SESSION_STATE session_state = E_SESSION_STATE_UNDEF;
    SESSION_CONTEXT_HANDLE session_context_handle;
    DBP_CONTENT_ELEMENT_Comparator content_element_comparator;
    AVCU_API_SESSION_CREATION_INFO_Copier avcu_api_session_creation_info_copier;

    mock().installCopier("AVCU_API_SESSION_CREATION_INFO", avcu_api_session_creation_info_copier);
    mock().installComparator("DBP_CONTENT_ELEMENT", content_element_comparator);

    XRCM_JOB_HANDLE  job_handle = 0xdeadbeef;
    ExpectOneCall_CreateSession(&session_handle, &p_context_handle, &cdm_instance_handle, &sessionInfo, &session_context_handle, &job_handle);

    CAbrVodDldSession *vodDldSession =  reinterpret_cast<CAbrVodDldSession*>(session_handle);

    //download progress notification handling
     ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 1%
     AVCU_API_STATISTICS statistics = {0};
     statistics.abr.downloadProgressPercentage = 1U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 5%
     statistics.abr.downloadProgressPercentage = 5U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 100%
     statistics.abr.downloadProgressPercentage = 100U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

    ExpectOneCall_AuthLicReq(session_handle, false, true);

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_AvcuCdmSessionContextDeletion(&p_context_handle, &cdm_instance_handle, sessionInfo.sessionHandle);

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_LAST_ERROR, EMD_PLANNER_PROP_MSP_SESSION_LAST_ERROR, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_STRATEGY_RECORD, EMD_PLANNER_PROP_STRATEGY_RECORD, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_BOOKING_STATUS, EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS, EMD_PLANNER_PROP_CONTENT_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_REASON, EMD_PLANNER_PROP_RECORD_REASON, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_IS_FAILED, EMD_PLANNER_PROP_IS_FAILED, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_COMPLETION_STATUS, EMD_PLANNER_PROP_DOWNLOAD_COMPLETION_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_EVENT_STATUS, EMD_PLANNER_PROP_XTV_EVENT_STATUS, SQL_DATATYPE_INTEGER);

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_ERROR_OCCURED)
        .ignoreOtherParameters();

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_COMPLETED)
        .ignoreOtherParameters();

    // download session destoryed as download completed
    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_DESTROYED)
        .ignoreOtherParameters();

    //Update session state to completed
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_STATE, EMD_PLANNER_PROP_MSP_SESSION_STATE, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_LIST_POSITION, EMD_PLANNER_PROP_MSP_LIST_POSITION, SQL_DATATYPE_INTEGER);

    // expect update provisioning error.
    addProvLicUpdateExpectation(true, 9999);

    ExpectOneCall_AuthLicResp(session_handle, HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED, MDRM_API_STATUS_OK,
                             true, true, true, false, true);
 
    CHECK_EQUAL(MSP_STATUS_OK, MSP_DestroyContext(session_context_handle));

    addProvLicUpdateExpectation(false, 0);
}

TEST(AbrVodDownload, license_request_update_error_session_not_found)
{
    MEDIA_SESSION_HANDLE session_handle;
    AVCU_API_CONTEXT_HANDLE p_context_handle;
    MEDIA_SESSION_EVENT session_event;
    AVCU_CDM_API_INSTANCE_HANDLE cdm_instance_handle;
    AVCU_API_SESSION_CREATION_INFO sessionInfo;
    MEDIA_SESSION_STATE session_state = E_SESSION_STATE_UNDEF;
    SESSION_CONTEXT_HANDLE session_context_handle;
    DBP_CONTENT_ELEMENT_Comparator content_element_comparator;
    AVCU_API_SESSION_CREATION_INFO_Copier avcu_api_session_creation_info_copier;

    mock().installCopier("AVCU_API_SESSION_CREATION_INFO", avcu_api_session_creation_info_copier);
    mock().installComparator("DBP_CONTENT_ELEMENT", content_element_comparator);

    XRCM_JOB_HANDLE  job_handle = 0xdeadbeef;
    ExpectOneCall_CreateSession(&session_handle, &p_context_handle, &cdm_instance_handle, &sessionInfo, &session_context_handle, &job_handle);

    CAbrVodDldSession *vodDldSession =  reinterpret_cast<CAbrVodDldSession*>(session_handle);

    //download progress notification handling
     ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 1%
     AVCU_API_STATISTICS statistics = {0};
     statistics.abr.downloadProgressPercentage = 1U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 5%
     statistics.abr.downloadProgressPercentage = 5U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 100%
     statistics.abr.downloadProgressPercentage = 100U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

    ExpectOneCall_AuthLicReq(session_handle, false, true);

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_AvcuCdmSessionContextDeletion(&p_context_handle, &cdm_instance_handle, sessionInfo.sessionHandle);

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_LAST_ERROR, EMD_PLANNER_PROP_MSP_SESSION_LAST_ERROR, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_STRATEGY_RECORD, EMD_PLANNER_PROP_STRATEGY_RECORD, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_BOOKING_STATUS, EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS, EMD_PLANNER_PROP_CONTENT_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_REASON, EMD_PLANNER_PROP_RECORD_REASON, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_IS_FAILED, EMD_PLANNER_PROP_IS_FAILED, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_COMPLETION_STATUS, EMD_PLANNER_PROP_DOWNLOAD_COMPLETION_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_EVENT_STATUS, EMD_PLANNER_PROP_XTV_EVENT_STATUS, SQL_DATATYPE_INTEGER);

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_ERROR_OCCURED)
        .ignoreOtherParameters();

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_COMPLETED)
        .ignoreOtherParameters();

    // download session destoryed as download completed
    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_DESTROYED)
        .ignoreOtherParameters();

    //Update session state to completed
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_STATE, EMD_PLANNER_PROP_MSP_SESSION_STATE, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_LIST_POSITION, EMD_PLANNER_PROP_MSP_LIST_POSITION, SQL_DATATYPE_INTEGER);

    // expect update provisioning error.
    addProvLicUpdateExpectation(true, 102);

    ExpectOneCall_AuthLicResp(session_handle, HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED, MDRM_API_STATUS_OK,
                             true, true, true, false, true);
 
    CHECK_EQUAL(MSP_STATUS_OK, MSP_DestroyContext(session_context_handle));

    addProvLicUpdateExpectation(false, 0);
}

TEST(AbrVodDownload, key_generation_error_during_download_of_license)
{
    MEDIA_SESSION_HANDLE session_handle;
    AVCU_API_CONTEXT_HANDLE p_context_handle;
    MEDIA_SESSION_EVENT session_event;
    AVCU_CDM_API_INSTANCE_HANDLE cdm_instance_handle;
    AVCU_API_SESSION_CREATION_INFO sessionInfo;
    MEDIA_SESSION_STATE session_state = E_SESSION_STATE_UNDEF;
    SESSION_CONTEXT_HANDLE session_context_handle;
    DBP_CONTENT_ELEMENT_Comparator content_element_comparator;
    AVCU_API_SESSION_CREATION_INFO_Copier avcu_api_session_creation_info_copier;

    mock().installCopier("AVCU_API_SESSION_CREATION_INFO", avcu_api_session_creation_info_copier);
    mock().installComparator("DBP_CONTENT_ELEMENT", content_element_comparator);

    XRCM_JOB_HANDLE  job_handle = 0xdeadbeef;
    ExpectOneCall_CreateSession(&session_handle, &p_context_handle, &cdm_instance_handle, &sessionInfo, &session_context_handle, &job_handle);

    CAbrVodDldSession *vodDldSession =  reinterpret_cast<CAbrVodDldSession*>(session_handle);

    // expect calls to destory AVCU/CDM session.
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_AvcuCdmSessionContextDeletion(&p_context_handle, &cdm_instance_handle, sessionInfo.sessionHandle);

    // expect setting of error status.
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_LAST_ERROR, EMD_PLANNER_PROP_MSP_SESSION_LAST_ERROR, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_STRATEGY_RECORD, EMD_PLANNER_PROP_STRATEGY_RECORD, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_BOOKING_STATUS, EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS, EMD_PLANNER_PROP_CONTENT_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_REASON, EMD_PLANNER_PROP_RECORD_REASON, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_IS_FAILED, EMD_PLANNER_PROP_IS_FAILED, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_COMPLETION_STATUS, EMD_PLANNER_PROP_DOWNLOAD_COMPLETION_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_EVENT_STATUS, EMD_PLANNER_PROP_XTV_EVENT_STATUS, SQL_DATATYPE_INTEGER);

    // expect download error notification
    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_ERROR_OCCURED)
        .ignoreOtherParameters();

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_COMPLETED)
        .ignoreOtherParameters();

    // update session state to completed
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_STATE, EMD_PLANNER_PROP_MSP_SESSION_STATE, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_LIST_POSITION, EMD_PLANNER_PROP_MSP_LIST_POSITION, SQL_DATATYPE_INTEGER);

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_DESTROYED)
        .ignoreOtherParameters();

    // Notify download error
    CAbrVodDldSession::AvcuDownloadEventNotifyHandler((void *)session_handle, p_context_handle , AVCU_API_DOWNLOAD_EVENT_TYPE_KEY_GENERATION_FAILED, 0);

    CHECK_EQUAL(MSP_STATUS_OK, MSP_DestroyContext(session_context_handle));
}

TEST(AbrVodDownload, decrypter_creation_error_during_download_of_license)
{
    MEDIA_SESSION_HANDLE session_handle;
    AVCU_API_CONTEXT_HANDLE p_context_handle;
    MEDIA_SESSION_EVENT session_event;
    AVCU_CDM_API_INSTANCE_HANDLE cdm_instance_handle;
    AVCU_API_SESSION_CREATION_INFO sessionInfo;
    MEDIA_SESSION_STATE session_state = E_SESSION_STATE_UNDEF;
    SESSION_CONTEXT_HANDLE session_context_handle;
    DBP_CONTENT_ELEMENT_Comparator content_element_comparator;
    AVCU_API_SESSION_CREATION_INFO_Copier avcu_api_session_creation_info_copier;

    mock().installCopier("AVCU_API_SESSION_CREATION_INFO", avcu_api_session_creation_info_copier);
    mock().installComparator("DBP_CONTENT_ELEMENT", content_element_comparator);

    XRCM_JOB_HANDLE  job_handle = 0xdeadbeef;
    ExpectOneCall_CreateSession(&session_handle, &p_context_handle, &cdm_instance_handle, &sessionInfo, &session_context_handle, &job_handle);

    CAbrVodDldSession *vodDldSession =  reinterpret_cast<CAbrVodDldSession*>(session_handle);

    // expect calls to destory AVCU/CDM session.
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_AvcuCdmSessionContextDeletion(&p_context_handle, &cdm_instance_handle, sessionInfo.sessionHandle);

    // expect setting of error status.
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_LAST_ERROR, EMD_PLANNER_PROP_MSP_SESSION_LAST_ERROR, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_STRATEGY_RECORD, EMD_PLANNER_PROP_STRATEGY_RECORD, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_BOOKING_STATUS, EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS, EMD_PLANNER_PROP_CONTENT_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_REASON, EMD_PLANNER_PROP_RECORD_REASON, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_IS_FAILED, EMD_PLANNER_PROP_IS_FAILED, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_COMPLETION_STATUS, EMD_PLANNER_PROP_DOWNLOAD_COMPLETION_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_EVENT_STATUS, EMD_PLANNER_PROP_XTV_EVENT_STATUS, SQL_DATATYPE_INTEGER);

    // expect download error notification
    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_ERROR_OCCURED)
        .ignoreOtherParameters();

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_COMPLETED)
        .ignoreOtherParameters();

    // update session state to completed
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_STATE, EMD_PLANNER_PROP_MSP_SESSION_STATE, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_LIST_POSITION, EMD_PLANNER_PROP_MSP_LIST_POSITION, SQL_DATATYPE_INTEGER);

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_DESTROYED)
        .ignoreOtherParameters();

    // Notify download error
    CAbrVodDldSession::AvcuDownloadEventNotifyHandler((void *)session_handle, p_context_handle , AVCU_API_DOWNLOAD_EVENT_TYPE_DECRYPTER_CREATION_FAILED, 0);

    CHECK_EQUAL(MSP_STATUS_OK, MSP_DestroyContext(session_context_handle));
}

TEST(AbrVodDownload, switch_to_tlc_and_connected_mode_during_download)
{
    MEDIA_SESSION_HANDLE session_handle;
    AVCU_API_CONTEXT_HANDLE p_context_handle;
    MEDIA_SESSION_EVENT session_event;
    AVCU_CDM_API_INSTANCE_HANDLE cdm_instance_handle;
    AVCU_API_SESSION_CREATION_INFO sessionInfo;
    MEDIA_SESSION_STATE session_state = E_SESSION_STATE_UNDEF;
    SESSION_CONTEXT_HANDLE session_context_handle;
    DBP_CONTENT_ELEMENT_Comparator content_element_comparator;
    AVCU_API_SESSION_CREATION_INFO_Copier avcu_api_session_creation_info_copier;

    mock().installCopier("AVCU_API_SESSION_CREATION_INFO", avcu_api_session_creation_info_copier);
    mock().installComparator("DBP_CONTENT_ELEMENT", content_element_comparator);

    XRCM_JOB_HANDLE  job_handle = 0xdeadbeef;
    ExpectOneCall_CreateSession(&session_handle, &p_context_handle, &cdm_instance_handle, &sessionInfo, &session_context_handle, &job_handle);

    CAbrVodDldSession *vodDldSession =  reinterpret_cast<CAbrVodDldSession*>(session_handle);

    // switch to tlc mode
    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", INVALID_HANDLE_VALUE)
        .withParameter("reason", E_MSP_NOTIFY_MSP_ABR_VOD_DOWNLOAD_SESSIONS_DISABLED)
        .ignoreOtherParameters();

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON, EMD_PLANNER_PROP_SUSPENDED_REASON_CODE, SQL_DATATYPE_INTEGER);

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_AvcuCdmSessionContextDeletion(&p_context_handle, &cdm_instance_handle, sessionInfo.sessionHandle);

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_STOPPED)
        .ignoreOtherParameters();

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_STATE, EMD_PLANNER_PROP_MSP_SESSION_STATE, SQL_DATATYPE_INTEGER);

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_RESUME_ORDER, EMD_PLANNER_PROP_MSP_SESSION_RESUME_ORDER, SQL_DATATYPE_INTEGER);

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_RESUME_ORDER, EMD_PLANNER_PROP_MSP_SESSION_RESUME_ORDER, SQL_DATATYPE_INTEGER);

    // Notify connectivity status
    VWS_NWM_SetConnectionState(VWS_NWM_CONN_STATUS_DISCONNECTED);

    // check session is queued.
    CHECK_EQUAL(MSP_STATUS_OK, vodDldSession->GetProperty(E_SESSION_PROP_STATE, (void*)&session_state));
    CHECK_EQUAL(session_state, E_SESSION_STATE_QUEUED);

   // Session enable handling.
    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", INVALID_HANDLE_VALUE)
        .withParameter("reason", E_MSP_NOTIFY_MSP_ABR_VOD_DOWNLOAD_SESSIONS_ENABLED)
        .ignoreOtherParameters();

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_RESUME_ORDER, EMD_PLANNER_PROP_MSP_SESSION_RESUME_ORDER, SQL_DATATYPE_INTEGER);

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED, EMD_PLANNER_PROP_MSP_IS_SESSION_TO_BE_STARTED, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED, EMD_PLANNER_PROP_MSP_IS_SESSION_TO_BE_STARTED, SQL_DATATYPE_INTEGER);

    ExpectOneCall_GetDPProperty(E_XCATALOG_PROP_CONTENT_SRC_URL, EMD_PLANNER_PROP_CONTENT_SRC_URL);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_BOOKING_STATUS, EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);

    SYSTEMLOCATOR_Handle handle = 0x12345678;

    ExpectOneCall_AvcuSessionCreation(&handle, &sessionInfo);

    ExpectOneCall_CdmInstanceCreation(&cdm_instance_handle, sessionInfo.sessionHandle);

    ExpectOneCall_AvcuContextCreation(&p_context_handle);

   //update session state to active
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_STATE, EMD_PLANNER_PROP_MSP_SESSION_STATE, SQL_DATATYPE_INTEGER);

   //update suspended reason to unknown
   ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON, EMD_PLANNER_PROP_SUSPENDED_REASON_CODE, SQL_DATATYPE_INTEGER);

    // Notify connectivity status
    VWS_NWM_SetConnectionState(VWS_NWM_CONN_STATUS_CONNECTED);

    session_state = E_SESSION_STATE_UNDEF;
    vodDldSession =  reinterpret_cast<CAbrVodDldSession*>(session_handle);

    // check session is active.
    CHECK_EQUAL(MSP_STATUS_OK, vodDldSession->GetProperty(E_SESSION_PROP_STATE, (void*)&session_state));
    CHECK_EQUAL(session_state, E_SESSION_STATE_ACTIVE);

    // properties updated in session started notification.
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_BOOKING_STATUS, EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);

    // handle session started notification.
    CAbrVodDldSession::AvcuDownloadEventNotifyHandler((void*)session_handle, p_context_handle, AVCU_API_DOWNLOAD_EVENT_TYPE_STARTED, 0);

    // download complete handling.
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_AvcuCdmSessionContextDeletion(&p_context_handle, &cdm_instance_handle, sessionInfo.sessionHandle);

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_STRATEGY_RECORD, EMD_PLANNER_PROP_STRATEGY_RECORD, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_BOOKING_STATUS, EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS, EMD_PLANNER_PROP_CONTENT_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_REASON, EMD_PLANNER_PROP_RECORD_REASON, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_IS_FAILED, EMD_PLANNER_PROP_IS_FAILED, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_COMPLETION_STATUS, EMD_PLANNER_PROP_DOWNLOAD_COMPLETION_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_EVENT_STATUS, EMD_PLANNER_PROP_XTV_EVENT_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);
    ExpectOneCall_GetDPProperty(E_XCATALOG_PROP_DURATION, EMD_PLANNER_PROP_DURATION);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DURATION_REAL, EMD_PLANNER_PROP_RECORD_DURATION, SQL_DATATYPE_INTEGER);

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_COMPLETED)
        .ignoreOtherParameters();

    //Update session state to completed
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_STATE, EMD_PLANNER_PROP_MSP_SESSION_STATE, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_LIST_POSITION, EMD_PLANNER_PROP_MSP_LIST_POSITION, SQL_DATATYPE_INTEGER);

    // download session destoryed as download completed
    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_DESTROYED)
        .ignoreOtherParameters();

    // notify download completed
    CAbrVodDldSession::AvcuDownloadEventNotifyHandler((void*)session_handle, p_context_handle, AVCU_API_DOWNLOAD_EVENT_TYPE_COMPLETED, 0);

    CHECK_EQUAL(MSP_STATUS_OK, MSP_DestroyContext(session_context_handle));
}

TEST(AbrVodDownload, switch_to_tlc_and_connected_mode_during_provisioning_request)
{
    MEDIA_SESSION_HANDLE session_handle;
    AVCU_API_CONTEXT_HANDLE p_context_handle;
    MEDIA_SESSION_EVENT session_event;
    AVCU_CDM_API_INSTANCE_HANDLE cdm_instance_handle;
    AVCU_API_SESSION_CREATION_INFO sessionInfo;
    MEDIA_SESSION_STATE session_state = E_SESSION_STATE_UNDEF;
    SESSION_CONTEXT_HANDLE session_context_handle;
    DBP_CONTENT_ELEMENT_Comparator content_element_comparator;
    AVCU_API_SESSION_CREATION_INFO_Copier avcu_api_session_creation_info_copier;

    mock().installCopier("AVCU_API_SESSION_CREATION_INFO", avcu_api_session_creation_info_copier);
    mock().installComparator("DBP_CONTENT_ELEMENT", content_element_comparator);

    XRCM_JOB_HANDLE  job_handle = 0xdeadbeef;
    ExpectOneCall_CreateSession(&session_handle, &p_context_handle, &cdm_instance_handle, &sessionInfo, &session_context_handle, &job_handle);

    CAbrVodDldSession *vodDldSession =  reinterpret_cast<CAbrVodDldSession*>(session_handle);

    //download progress notification handling
     ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 1%
     AVCU_API_STATISTICS statistics = {0};
     statistics.abr.downloadProgressPercentage = 1U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 5%
     statistics.abr.downloadProgressPercentage = 5U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 100%
     statistics.abr.downloadProgressPercentage = 100U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

    ExpectOneCall_ProvReq(session_handle, true);

    // switch to tlc mode
    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", INVALID_HANDLE_VALUE)
        .withParameter("reason", E_MSP_NOTIFY_MSP_ABR_VOD_DOWNLOAD_SESSIONS_DISABLED)
        .ignoreOtherParameters();

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON, EMD_PLANNER_PROP_SUSPENDED_REASON_CODE, SQL_DATATYPE_INTEGER);

    MDRM_API_REQUEST_HANDLE mdrm_request_handle = 0xbbccffee;
    mock()
        .expectOneCall("MDRM_API_DestroyRequest")
        .withParameter("request_handle", mdrm_request_handle)
        .andReturnValue(MDRM_API_STATUS_OK);

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_AvcuCdmSessionContextDeletion(&p_context_handle, &cdm_instance_handle, sessionInfo.sessionHandle);

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_STOPPED)
        .ignoreOtherParameters();

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_STATE, EMD_PLANNER_PROP_MSP_SESSION_STATE, SQL_DATATYPE_INTEGER);

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_RESUME_ORDER, EMD_PLANNER_PROP_MSP_SESSION_RESUME_ORDER, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_RESUME_ORDER, EMD_PLANNER_PROP_MSP_SESSION_RESUME_ORDER, SQL_DATATYPE_INTEGER);

    // Notify connectivity status
    VWS_NWM_SetConnectionState(VWS_NWM_CONN_STATUS_DISCONNECTED);

    // check session is queued.
    CHECK_EQUAL(MSP_STATUS_OK, vodDldSession->GetProperty(E_SESSION_PROP_STATE, (void*)&session_state));
    CHECK_EQUAL(session_state, E_SESSION_STATE_QUEUED);

   // Session enable handling.
    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", INVALID_HANDLE_VALUE)
        .withParameter("reason", E_MSP_NOTIFY_MSP_ABR_VOD_DOWNLOAD_SESSIONS_ENABLED)
        .ignoreOtherParameters();

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_RESUME_ORDER, EMD_PLANNER_PROP_MSP_SESSION_RESUME_ORDER, SQL_DATATYPE_INTEGER);

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED, EMD_PLANNER_PROP_MSP_IS_SESSION_TO_BE_STARTED, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED, EMD_PLANNER_PROP_MSP_IS_SESSION_TO_BE_STARTED, SQL_DATATYPE_INTEGER);

    ExpectOneCall_GetDPProperty(E_XCATALOG_PROP_CONTENT_SRC_URL, EMD_PLANNER_PROP_CONTENT_SRC_URL);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_BOOKING_STATUS, EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);

    SYSTEMLOCATOR_Handle handle = 0x12345678;

    ExpectOneCall_AvcuSessionCreation(&handle, &sessionInfo);

    ExpectOneCall_CdmInstanceCreation(&cdm_instance_handle, sessionInfo.sessionHandle);

    ExpectOneCall_AvcuContextCreation(&p_context_handle);

   //update session state to active
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_STATE, EMD_PLANNER_PROP_MSP_SESSION_STATE, SQL_DATATYPE_INTEGER);

   //update suspended reason to unknown
   ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON, EMD_PLANNER_PROP_SUSPENDED_REASON_CODE, SQL_DATATYPE_INTEGER);

    // Notify connectivity status
    VWS_NWM_SetConnectionState(VWS_NWM_CONN_STATUS_CONNECTED);

    session_state = E_SESSION_STATE_UNDEF;
    vodDldSession =  reinterpret_cast<CAbrVodDldSession*>(session_handle);

    // check session is active.
    CHECK_EQUAL(MSP_STATUS_OK, vodDldSession->GetProperty(E_SESSION_PROP_STATE, (void*)&session_state));
    CHECK_EQUAL(session_state, E_SESSION_STATE_ACTIVE);

    // properties updated in session started notification.
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_BOOKING_STATUS, EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);

    // handle session started notification.
    CAbrVodDldSession::AvcuDownloadEventNotifyHandler((void*)session_handle, p_context_handle, AVCU_API_DOWNLOAD_EVENT_TYPE_STARTED, 0);

    // download complete handling.
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_AvcuCdmSessionContextDeletion(&p_context_handle, &cdm_instance_handle, sessionInfo.sessionHandle);

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_STRATEGY_RECORD, EMD_PLANNER_PROP_STRATEGY_RECORD, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_BOOKING_STATUS, EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS, EMD_PLANNER_PROP_CONTENT_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_REASON, EMD_PLANNER_PROP_RECORD_REASON, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_IS_FAILED, EMD_PLANNER_PROP_IS_FAILED, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_COMPLETION_STATUS, EMD_PLANNER_PROP_DOWNLOAD_COMPLETION_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_EVENT_STATUS, EMD_PLANNER_PROP_XTV_EVENT_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);
    ExpectOneCall_GetDPProperty(E_XCATALOG_PROP_DURATION, EMD_PLANNER_PROP_DURATION);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DURATION_REAL, EMD_PLANNER_PROP_RECORD_DURATION, SQL_DATATYPE_INTEGER);

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_COMPLETED)
        .ignoreOtherParameters();

    //Update session state to completed
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_STATE, EMD_PLANNER_PROP_MSP_SESSION_STATE, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_LIST_POSITION, EMD_PLANNER_PROP_MSP_LIST_POSITION, SQL_DATATYPE_INTEGER);

    // download session destoryed as download completed
    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_DESTROYED)
        .ignoreOtherParameters();

    // notify download completed
    CAbrVodDldSession::AvcuDownloadEventNotifyHandler((void*)session_handle, p_context_handle, AVCU_API_DOWNLOAD_EVENT_TYPE_COMPLETED, 0);

    CHECK_EQUAL(MSP_STATUS_OK, MSP_DestroyContext(session_context_handle));
}

TEST(AbrVodDownload, switch_to_tlc_and_connected_mode_during_provisioning_request_and_wait_for_prov_resp)
{
    MEDIA_SESSION_HANDLE session_handle;
    AVCU_API_CONTEXT_HANDLE p_context_handle;
    MEDIA_SESSION_EVENT session_event;
    AVCU_CDM_API_INSTANCE_HANDLE cdm_instance_handle;
    AVCU_API_SESSION_CREATION_INFO sessionInfo;
    MEDIA_SESSION_STATE session_state = E_SESSION_STATE_UNDEF;
    SESSION_CONTEXT_HANDLE session_context_handle;
    DBP_CONTENT_ELEMENT_Comparator content_element_comparator;
    AVCU_API_SESSION_CREATION_INFO_Copier avcu_api_session_creation_info_copier;

    mock().installCopier("AVCU_API_SESSION_CREATION_INFO", avcu_api_session_creation_info_copier);
    mock().installComparator("DBP_CONTENT_ELEMENT", content_element_comparator);

    XRCM_JOB_HANDLE  job_handle = 0xdeadbeef;
    ExpectOneCall_CreateSession(&session_handle, &p_context_handle, &cdm_instance_handle, &sessionInfo, &session_context_handle, &job_handle);

    CAbrVodDldSession *vodDldSession =  reinterpret_cast<CAbrVodDldSession*>(session_handle);

    //download progress notification handling
    ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 1%
     AVCU_API_STATISTICS statistics = {0};
     statistics.abr.downloadProgressPercentage = 1U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 5%
     statistics.abr.downloadProgressPercentage = 5U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 100%
     statistics.abr.downloadProgressPercentage = 100U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

    ExpectOneCall_ProvReq(session_handle, true);

    // switch to tlc mode
    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", INVALID_HANDLE_VALUE)
        .withParameter("reason", E_MSP_NOTIFY_MSP_ABR_VOD_DOWNLOAD_SESSIONS_DISABLED)
        .ignoreOtherParameters();

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON, EMD_PLANNER_PROP_SUSPENDED_REASON_CODE, SQL_DATATYPE_INTEGER);

    // request can't be destroyed, wait for the provisioning callback.
    MDRM_API_REQUEST_HANDLE mdrm_request_handle = 0xbbccffee;

    mock()
        .expectOneCall("MDRM_API_DestroyRequest")
        .withParameter("request_handle", mdrm_request_handle)
        .andReturnValue(MDRM_API_STATUS_NOT_OK);

    // Notify connectivity status
    VWS_NWM_SetConnectionState(VWS_NWM_CONN_STATUS_DISCONNECTED);

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_AvcuCdmSessionContextDeletion(&p_context_handle, &cdm_instance_handle, sessionInfo.sessionHandle);

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_STOPPED)
        .ignoreOtherParameters();

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_STATE, EMD_PLANNER_PROP_MSP_SESSION_STATE, SQL_DATATYPE_INTEGER);

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_RESUME_ORDER, EMD_PLANNER_PROP_MSP_SESSION_RESUME_ORDER, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_RESUME_ORDER, EMD_PLANNER_PROP_MSP_SESSION_RESUME_ORDER, SQL_DATATYPE_INTEGER);

    ExpectOneCall_ProvResp(session_handle, MDRM_API_STATUS_OK, false, false);

    // check session is queued.
    CHECK_EQUAL(MSP_STATUS_OK, vodDldSession->GetProperty(E_SESSION_PROP_STATE, (void*)&session_state));
    CHECK_EQUAL(session_state, E_SESSION_STATE_QUEUED);

   // Session enable handling.
    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", INVALID_HANDLE_VALUE)
        .withParameter("reason", E_MSP_NOTIFY_MSP_ABR_VOD_DOWNLOAD_SESSIONS_ENABLED)
        .ignoreOtherParameters();

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_RESUME_ORDER, EMD_PLANNER_PROP_MSP_SESSION_RESUME_ORDER, SQL_DATATYPE_INTEGER);

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED, EMD_PLANNER_PROP_MSP_IS_SESSION_TO_BE_STARTED, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED, EMD_PLANNER_PROP_MSP_IS_SESSION_TO_BE_STARTED, SQL_DATATYPE_INTEGER);

    ExpectOneCall_GetDPProperty(E_XCATALOG_PROP_CONTENT_SRC_URL, EMD_PLANNER_PROP_CONTENT_SRC_URL);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_BOOKING_STATUS, EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);

    SYSTEMLOCATOR_Handle handle = 0x12345678;

    ExpectOneCall_AvcuSessionCreation(&handle, &sessionInfo);

    ExpectOneCall_CdmInstanceCreation(&cdm_instance_handle, sessionInfo.sessionHandle);

    ExpectOneCall_AvcuContextCreation(&p_context_handle);

   //update session state to active
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_STATE, EMD_PLANNER_PROP_MSP_SESSION_STATE, SQL_DATATYPE_INTEGER);

   //update suspended reason to unknown
   ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON, EMD_PLANNER_PROP_SUSPENDED_REASON_CODE, SQL_DATATYPE_INTEGER);

    // Notify connectivity status
    VWS_NWM_SetConnectionState(VWS_NWM_CONN_STATUS_CONNECTED);

    session_state = E_SESSION_STATE_UNDEF;
    vodDldSession =  reinterpret_cast<CAbrVodDldSession*>(session_handle);

    // check session is active.
    CHECK_EQUAL(MSP_STATUS_OK, vodDldSession->GetProperty(E_SESSION_PROP_STATE, (void*)&session_state));
    CHECK_EQUAL(session_state, E_SESSION_STATE_ACTIVE);

    // properties updated in session started notification.
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_BOOKING_STATUS, EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);

    // handle session started notification.
    CAbrVodDldSession::AvcuDownloadEventNotifyHandler((void*)session_handle, p_context_handle, AVCU_API_DOWNLOAD_EVENT_TYPE_STARTED, 0);

    // download complete handling.
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_AvcuCdmSessionContextDeletion(&p_context_handle, &cdm_instance_handle, sessionInfo.sessionHandle);

    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_STRATEGY_RECORD, EMD_PLANNER_PROP_STRATEGY_RECORD, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_BOOKING_STATUS, EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS, EMD_PLANNER_PROP_CONTENT_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_REASON, EMD_PLANNER_PROP_RECORD_REASON, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_IS_FAILED, EMD_PLANNER_PROP_IS_FAILED, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_COMPLETION_STATUS, EMD_PLANNER_PROP_DOWNLOAD_COMPLETION_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_EVENT_STATUS, EMD_PLANNER_PROP_XTV_EVENT_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);
    ExpectOneCall_GetDPProperty(E_XCATALOG_PROP_DURATION, EMD_PLANNER_PROP_DURATION);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DURATION_REAL, EMD_PLANNER_PROP_RECORD_DURATION, SQL_DATATYPE_INTEGER);

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_COMPLETED)
        .ignoreOtherParameters();

    //Update session state to completed
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_STATE, EMD_PLANNER_PROP_MSP_SESSION_STATE, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_LIST_POSITION, EMD_PLANNER_PROP_MSP_LIST_POSITION, SQL_DATATYPE_INTEGER);

    // download session destoryed as download completed
    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_DESTROYED)
        .ignoreOtherParameters();

    // notify download completed
    CAbrVodDldSession::AvcuDownloadEventNotifyHandler((void*)session_handle, p_context_handle, AVCU_API_DOWNLOAD_EVENT_TYPE_COMPLETED, 0);

    CHECK_EQUAL(MSP_STATUS_OK, MSP_DestroyContext(session_context_handle));
}

TEST(AbrVodDownload, ReserveDiskSpace)
{
    MEDIA_SESSION_HANDLE session_handle;
    AVCU_API_CONTEXT_HANDLE p_context_handle;
    MEDIA_SESSION_EVENT session_event;
    AVCU_CDM_API_INSTANCE_HANDLE cdm_instance_handle;
    AVCU_API_SESSION_CREATION_INFO sessionInfo;
    MEDIA_SESSION_STATE session_state = E_SESSION_STATE_UNDEF;
    SESSION_CONTEXT_HANDLE session_context_handle;
    DBP_CONTENT_ELEMENT_Comparator content_element_comparator;
    AVCU_API_SESSION_CREATION_INFO_Copier avcu_api_session_creation_info_copier;

    mock().installCopier("AVCU_API_SESSION_CREATION_INFO", avcu_api_session_creation_info_copier);
    mock().installComparator("DBP_CONTENT_ELEMENT", content_element_comparator);

    XRCM_JOB_HANDLE  job_handle = 0xdeadbeef;
    ExpectOneCall_CreateSession(&session_handle, &p_context_handle, &cdm_instance_handle, &sessionInfo, &session_context_handle, &job_handle);

    CAbrVodDldSession *vodDldSession =  reinterpret_cast<CAbrVodDldSession*>(session_handle);

    // asset info handling
    AVCU_API_ASSET_INFO asset_info;
    // asset duration = 30 mins
    asset_info.abr.assetDurationMs = 30 * 60 * 1000;
    CAbrVodDldSession::AvcuDownloadAssetInfoNotifyHandler((void*)vodDldSession, p_context_handle, &asset_info);

    //abr statistics notification handling
     ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

     AVCU_API_STATISTICS statistics = {0};
     int indx = 0;
     statistics.abr.downloadProgressPercentage = 1U;
     // consider one video, one audio and one subtitle stream.
     statistics.abr.subChannelListLength = 3;
     AVCU_API_ABR_SUBCHANNEL sub_channel[3];
     statistics.abr.subChannelList = &sub_channel[0];

     for (; indx < 3; indx++)
     {
         sub_channel[indx].bitrateKbps = 512 + (100 * indx);
         sub_channel[indx].canBeSelected = false;
     }
     sub_channel[indx - 1].canBeSelected = true;

    AVCU_API_SetStreamInfo(1, 1);

     RCM_BATCH_UPDATE_HANDLE rcm_batch_handle = 0xdeadbeef;
     ExpectOneCall_ReserveDiskSpace(&rcm_batch_handle, job_handle, false);

     // disk space to be reserved = 3 * ((512/8*1024) * (30 *60)) = 337 MB.
     ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB, EMD_PLANNER_PROP_PROGRAM_EXPECTED_SIZE_KB, SQL_DATATYPE_INTEGER);

     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

    // stop session handling.
    ExpectOneCall_StopSession(session_handle, p_context_handle, cdm_instance_handle, sessionInfo, session_context_handle);
}

TEST(AbrVodDownload, Increase_In_ReservedDiskSpace)
{
    MEDIA_SESSION_HANDLE session_handle;
    AVCU_API_CONTEXT_HANDLE p_context_handle;
    MEDIA_SESSION_EVENT session_event;
    AVCU_CDM_API_INSTANCE_HANDLE cdm_instance_handle;
    AVCU_API_SESSION_CREATION_INFO sessionInfo;
    MEDIA_SESSION_STATE session_state = E_SESSION_STATE_UNDEF;
    SESSION_CONTEXT_HANDLE session_context_handle;
    DBP_CONTENT_ELEMENT_Comparator content_element_comparator;
    AVCU_API_SESSION_CREATION_INFO_Copier avcu_api_session_creation_info_copier;

    mock().installCopier("AVCU_API_SESSION_CREATION_INFO", avcu_api_session_creation_info_copier);
    mock().installComparator("DBP_CONTENT_ELEMENT", content_element_comparator);

    XRCM_JOB_HANDLE  job_handle = 0xdeadbeef;
    ExpectOneCall_CreateSession(&session_handle, &p_context_handle, &cdm_instance_handle, &sessionInfo, &session_context_handle, &job_handle);

    CAbrVodDldSession *vodDldSession =  reinterpret_cast<CAbrVodDldSession*>(session_handle);

    // asset info handling
    AVCU_API_ASSET_INFO asset_info;
    // asset duration = 30 mins
    asset_info.abr.assetDurationMs = 30 * 60 * 1000;
    CAbrVodDldSession::AvcuDownloadAssetInfoNotifyHandler((void*)vodDldSession, p_context_handle, &asset_info);

    //abr statistics notification handling
     AVCU_API_STATISTICS statistics = {0};
     int indx = 0;
     statistics.abr.downloadProgressPercentage = 1U;
     // consider one video, one audio and one subtitle stream.
     statistics.abr.subChannelListLength = 3;
     AVCU_API_ABR_SUBCHANNEL sub_channel[4] = {{0}};
     statistics.abr.subChannelList = &sub_channel[0];

     for (; indx < 3; indx++)
     {
         sub_channel[indx].bitrateKbps = 512 + (100 * indx);
         sub_channel[indx].canBeSelected = false;
     }
     sub_channel[indx - 1].canBeSelected = true;

     AVCU_API_SetStreamInfo(1, 1);

     ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

     RCM_BATCH_UPDATE_HANDLE rcm_batch_handle = 0xdeadbeef;
     ExpectOneCall_ReserveDiskSpace(&rcm_batch_handle, job_handle, false);

     // disk space to be reserved = 3 * ((512/8*1024) * (30 *60)) = 337 MB.
     ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB, EMD_PLANNER_PROP_PROGRAM_EXPECTED_SIZE_KB, SQL_DATATYPE_INTEGER);

     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

     // increase in reserved disk space
     statistics.abr.downloadProgressPercentage = 5U;
     // consider one video, one audio and one subtitle stream.
     statistics.abr.subChannelListLength = 4;
     statistics.abr.subChannelList = &sub_channel[0];

     for (; indx < 3; indx++)
     {
         sub_channel[indx].bitrateKbps = 512 + (100 * indx);
         sub_channel[indx].canBeSelected = false;
     }
     sub_channel[indx - 1].canBeSelected = true;

     // increase in audio streams
     AVCU_API_SetStreamInfo(2, 1);

     ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

     // expect free disk space
     ExpectOneCall_FreeDiskSpace(&rcm_batch_handle, job_handle, false);

     // expect reserve disk space
     ExpectOneCall_ReserveDiskSpace(&rcm_batch_handle, job_handle, false);

     // disk space to be reserved = 4 * ((512/8*1024) * (30 *60)) = 450 MB.
     ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB, EMD_PLANNER_PROP_PROGRAM_EXPECTED_SIZE_KB, SQL_DATATYPE_INTEGER);

     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

    // stop session handling.
    ExpectOneCall_StopSession(session_handle, p_context_handle, cdm_instance_handle, sessionInfo, session_context_handle);
}

TEST(AbrVodDownload, Decrease_In_ReservedDiskSpace)
{
    MEDIA_SESSION_HANDLE session_handle;
    AVCU_API_CONTEXT_HANDLE p_context_handle;
    MEDIA_SESSION_EVENT session_event;
    AVCU_CDM_API_INSTANCE_HANDLE cdm_instance_handle;
    AVCU_API_SESSION_CREATION_INFO sessionInfo;
    MEDIA_SESSION_STATE session_state = E_SESSION_STATE_UNDEF;
    SESSION_CONTEXT_HANDLE session_context_handle;
    DBP_CONTENT_ELEMENT_Comparator content_element_comparator;
    AVCU_API_SESSION_CREATION_INFO_Copier avcu_api_session_creation_info_copier;

    mock().installCopier("AVCU_API_SESSION_CREATION_INFO", avcu_api_session_creation_info_copier);
    mock().installComparator("DBP_CONTENT_ELEMENT", content_element_comparator);

    XRCM_JOB_HANDLE  job_handle = 0xdeadbeef;
    ExpectOneCall_CreateSession(&session_handle, &p_context_handle, &cdm_instance_handle, &sessionInfo, &session_context_handle, &job_handle);

    CAbrVodDldSession *vodDldSession =  reinterpret_cast<CAbrVodDldSession*>(session_handle);

    // asset info handling
    AVCU_API_ASSET_INFO asset_info;
    // asset duration = 30 mins
    asset_info.abr.assetDurationMs = 30 * 60 * 1000;
    CAbrVodDldSession::AvcuDownloadAssetInfoNotifyHandler((void*)vodDldSession, p_context_handle, &asset_info);

    //abr statistics notification handling
     AVCU_API_STATISTICS statistics = {0};
     int indx = 0;
     statistics.abr.downloadProgressPercentage = 1U;
     // consider one video, one audio and one subtitle stream.
     statistics.abr.subChannelListLength = 3;
     AVCU_API_ABR_SUBCHANNEL sub_channel[4] = {{0}};
     statistics.abr.subChannelList = &sub_channel[0];

     for (; indx < 3; indx++)
     {
         sub_channel[indx].bitrateKbps = 512 + (100 * indx);
         sub_channel[indx].canBeSelected = false;
     }
     sub_channel[indx - 1].canBeSelected = true;

     AVCU_API_SetStreamInfo(1, 1);

     ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

     RCM_BATCH_UPDATE_HANDLE rcm_batch_handle = 0xdeadbeef;
     ExpectOneCall_ReserveDiskSpace(&rcm_batch_handle, job_handle, false);

     // disk space to be reserved = 3 * ((512/8*1024) * (30 *60)) = 337 MB.
     ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB, EMD_PLANNER_PROP_PROGRAM_EXPECTED_SIZE_KB, SQL_DATATYPE_INTEGER);

     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

     // decrease in reserved disk space
     statistics.abr.downloadProgressPercentage = 5U;
     // consider one video, one audio and one subtitle stream.
     statistics.abr.subChannelListLength = 2;
     statistics.abr.subChannelList = &sub_channel[0];

     for (; indx < statistics.abr.subChannelListLength; indx++)
     {
         sub_channel[indx].bitrateKbps = 512 + (100 * indx);
         sub_channel[indx].canBeSelected = false;
     }
     sub_channel[indx - 1].canBeSelected = true;

     // decrease in disk requirement
     AVCU_API_SetStreamInfo(1, 0);

     ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

    // stop session handling.
    ExpectOneCall_StopSession(session_handle, p_context_handle, cdm_instance_handle, sessionInfo, session_context_handle);
}

// Test case to make sure that reserved disk is not updated if disk space requirements remains same.
TEST(AbrVodDownload, NoChange_In_ReservedDiskSpace)
{
    MEDIA_SESSION_HANDLE session_handle;
    AVCU_API_CONTEXT_HANDLE p_context_handle;
    MEDIA_SESSION_EVENT session_event;
    AVCU_CDM_API_INSTANCE_HANDLE cdm_instance_handle;
    AVCU_API_SESSION_CREATION_INFO sessionInfo;
    MEDIA_SESSION_STATE session_state = E_SESSION_STATE_UNDEF;
    SESSION_CONTEXT_HANDLE session_context_handle;
    DBP_CONTENT_ELEMENT_Comparator content_element_comparator;
    AVCU_API_SESSION_CREATION_INFO_Copier avcu_api_session_creation_info_copier;

    mock().installCopier("AVCU_API_SESSION_CREATION_INFO", avcu_api_session_creation_info_copier);
    mock().installComparator("DBP_CONTENT_ELEMENT", content_element_comparator);

    XRCM_JOB_HANDLE  job_handle = 0xdeadbeef;
    ExpectOneCall_CreateSession(&session_handle, &p_context_handle, &cdm_instance_handle, &sessionInfo, &session_context_handle, &job_handle);

    CAbrVodDldSession *vodDldSession =  reinterpret_cast<CAbrVodDldSession*>(session_handle);

    // asset info handling
    AVCU_API_ASSET_INFO asset_info;
    // asset duration = 30 mins
    asset_info.abr.assetDurationMs = 30 * 60 * 1000;
    CAbrVodDldSession::AvcuDownloadAssetInfoNotifyHandler((void*)vodDldSession, p_context_handle, &asset_info);

    //abr statistics notification handling
     AVCU_API_STATISTICS statistics = {0};
     int indx = 0;
     statistics.abr.downloadProgressPercentage = 1U;
     // consider one video, one audio and one subtitle stream.
     statistics.abr.subChannelListLength = 3;
     AVCU_API_ABR_SUBCHANNEL sub_channel[4] = {{0}};
     statistics.abr.subChannelList = &sub_channel[0];

     for (; indx < 3; indx++)
     {
         sub_channel[indx].bitrateKbps = 512 + (100 * indx);
         sub_channel[indx].canBeSelected = false;
     }
     sub_channel[indx - 1].canBeSelected = true;

     AVCU_API_SetStreamInfo(1, 1);

     ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

     RCM_BATCH_UPDATE_HANDLE rcm_batch_handle = 0xdeadbeef;
     ExpectOneCall_ReserveDiskSpace(&rcm_batch_handle, job_handle, false);

     // disk space to be reserved = 3 * ((512/8*1024) * (30 *60)) = 337 MB.
     ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB, EMD_PLANNER_PROP_PROGRAM_EXPECTED_SIZE_KB, SQL_DATATYPE_INTEGER);

     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

     // increase in reserved disk space
     statistics.abr.downloadProgressPercentage = 5U;
     // consider one video, one audio and one subtitle stream.
     statistics.abr.subChannelListLength = 3;
     statistics.abr.subChannelList = &sub_channel[0];

     for (; indx < 3; indx++)
     {
         sub_channel[indx].bitrateKbps = 512 + (100 * indx);
         sub_channel[indx].canBeSelected = false;
     }
     sub_channel[indx - 1].canBeSelected = true;

     AVCU_API_SetStreamInfo(1, 1);

     ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

    // stop session handling.
    ExpectOneCall_StopSession(session_handle, p_context_handle, cdm_instance_handle, sessionInfo, session_context_handle);
}

TEST(AbrVodDownload, eror_during_free_reserve_disk_space)
{
    MEDIA_SESSION_HANDLE session_handle;
    AVCU_API_CONTEXT_HANDLE p_context_handle;
    MEDIA_SESSION_EVENT session_event;
    AVCU_CDM_API_INSTANCE_HANDLE cdm_instance_handle;
    AVCU_API_SESSION_CREATION_INFO sessionInfo;
    MEDIA_SESSION_STATE session_state = E_SESSION_STATE_UNDEF;
    SESSION_CONTEXT_HANDLE session_context_handle;
    DBP_CONTENT_ELEMENT_Comparator content_element_comparator;
    AVCU_API_SESSION_CREATION_INFO_Copier avcu_api_session_creation_info_copier;

    mock().installCopier("AVCU_API_SESSION_CREATION_INFO", avcu_api_session_creation_info_copier);
    mock().installComparator("DBP_CONTENT_ELEMENT", content_element_comparator);

    XRCM_JOB_HANDLE  job_handle = 0xdeadbeef;

    ExpectOneCall_CreateSession(&session_handle, &p_context_handle, &cdm_instance_handle, &sessionInfo, &session_context_handle, &job_handle);

    CAbrVodDldSession *vodDldSession =  reinterpret_cast<CAbrVodDldSession*>(session_handle);

    // asset info handling
    AVCU_API_ASSET_INFO asset_info;
    // asset duration = 30 mins
    asset_info.abr.assetDurationMs = 30 * 60 * 1000;

    CAbrVodDldSession::AvcuDownloadAssetInfoNotifyHandler((void*)vodDldSession, p_context_handle, &asset_info);

    //abr statistics notification handling
     AVCU_API_STATISTICS statistics = {0};
     int indx = 0;
     statistics.abr.downloadProgressPercentage = 1U;
     // consider one video, one audio and one subtitle stream.
     statistics.abr.subChannelListLength = 3;
     AVCU_API_ABR_SUBCHANNEL sub_channel[4] = {{0}};
     statistics.abr.subChannelList = &sub_channel[0];

     for (; indx < 3; indx++)
     {
         sub_channel[indx].bitrateKbps = 512 + (100 * indx);
         sub_channel[indx].canBeSelected = false;
     }
     sub_channel[indx - 1].canBeSelected = true;

     AVCU_API_SetStreamInfo(1, 1);

     ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

     RCM_BATCH_UPDATE_HANDLE rcm_batch_handle = 0xdeadbeef;

     ExpectOneCall_ReserveDiskSpace(&rcm_batch_handle, job_handle, false);

     // disk space to be reserved = 3 * ((512/8*1024) * (30 *60)) = 337 MB.
     ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB, EMD_PLANNER_PROP_PROGRAM_EXPECTED_SIZE_KB, SQL_DATATYPE_INTEGER);

     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

     // increase in reserved disk space
     statistics.abr.downloadProgressPercentage = 5U;
     // consider one video, one audio and one subtitle stream.
     statistics.abr.subChannelListLength = 3;
     statistics.abr.subChannelList = &sub_channel[0];

     for (; indx < 3; indx++)
     {
         sub_channel[indx].bitrateKbps = 512 + (100 * indx);
         sub_channel[indx].canBeSelected = false;
     }
     sub_channel[indx - 1].canBeSelected = true;

     AVCU_API_SetStreamInfo(1, 2);

     ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

     // expect free disk space
     ExpectOneCall_FreeDiskSpace(&rcm_batch_handle, job_handle, true);

    // expect calls to destory AVCU/CDM session.
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_AvcuCdmSessionContextDeletion(&p_context_handle, &cdm_instance_handle, sessionInfo.sessionHandle);

    // expect setting of error status.
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_LAST_ERROR, EMD_PLANNER_PROP_MSP_SESSION_LAST_ERROR, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_STRATEGY_RECORD, EMD_PLANNER_PROP_STRATEGY_RECORD, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_BOOKING_STATUS, EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS, EMD_PLANNER_PROP_CONTENT_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_REASON, EMD_PLANNER_PROP_RECORD_REASON, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_IS_FAILED, EMD_PLANNER_PROP_IS_FAILED, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_COMPLETION_STATUS, EMD_PLANNER_PROP_DOWNLOAD_COMPLETION_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_EVENT_STATUS, EMD_PLANNER_PROP_XTV_EVENT_STATUS, SQL_DATATYPE_INTEGER);


    // expect download error notification
    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_ERROR_OCCURED)
        .ignoreOtherParameters();

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_COMPLETED)
        .ignoreOtherParameters();

    // update session state to completed
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_STATE, EMD_PLANNER_PROP_MSP_SESSION_STATE, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_LIST_POSITION, EMD_PLANNER_PROP_MSP_LIST_POSITION, SQL_DATATYPE_INTEGER);

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_DESTROYED)
        .ignoreOtherParameters();

     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

    CHECK_EQUAL(MSP_STATUS_OK, MSP_DestroyContext(session_context_handle));
}

TEST(AbrVodDownload, eror_during_reserve_disk_space)
{
    MEDIA_SESSION_HANDLE session_handle;
    AVCU_API_CONTEXT_HANDLE p_context_handle;
    MEDIA_SESSION_EVENT session_event;
    AVCU_CDM_API_INSTANCE_HANDLE cdm_instance_handle;
    AVCU_API_SESSION_CREATION_INFO sessionInfo;
    MEDIA_SESSION_STATE session_state = E_SESSION_STATE_UNDEF;
    SESSION_CONTEXT_HANDLE session_context_handle;
    DBP_CONTENT_ELEMENT_Comparator content_element_comparator;
    AVCU_API_SESSION_CREATION_INFO_Copier avcu_api_session_creation_info_copier;

    mock().installCopier("AVCU_API_SESSION_CREATION_INFO", avcu_api_session_creation_info_copier);
    mock().installComparator("DBP_CONTENT_ELEMENT", content_element_comparator);

    XRCM_JOB_HANDLE  job_handle = 0xdeadbeef;

    ExpectOneCall_CreateSession(&session_handle, &p_context_handle, &cdm_instance_handle, &sessionInfo, &session_context_handle, &job_handle);

    CAbrVodDldSession *vodDldSession =  reinterpret_cast<CAbrVodDldSession*>(session_handle);

    // asset info handling
    AVCU_API_ASSET_INFO asset_info;
    // asset duration = 30 mins
    asset_info.abr.assetDurationMs = 30 * 60 * 1000;

    CAbrVodDldSession::AvcuDownloadAssetInfoNotifyHandler((void*)vodDldSession, p_context_handle, &asset_info);

    //abr statistics notification handling
     AVCU_API_STATISTICS statistics = {0};
     int indx = 0;
     statistics.abr.downloadProgressPercentage = 1U;
     // consider one video, one audio and one subtitle stream.
     statistics.abr.subChannelListLength = 3;
     AVCU_API_ABR_SUBCHANNEL sub_channel[4] = {{0}};
     statistics.abr.subChannelList = &sub_channel[0];

     for (; indx < 3; indx++)
     {
         sub_channel[indx].bitrateKbps = 512 + (100 * indx);
         sub_channel[indx].canBeSelected = false;
     }
     sub_channel[indx - 1].canBeSelected = true;

     AVCU_API_SetStreamInfo(1, 1);

     ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

     RCM_BATCH_UPDATE_HANDLE rcm_batch_handle = 0xdeadbeef;

     ExpectOneCall_ReserveDiskSpace(&rcm_batch_handle, job_handle, true);

     // disk space to be reserved = 3 * ((512/8*1024) * (30 *60)) = 337 MB.
     ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB, EMD_PLANNER_PROP_PROGRAM_EXPECTED_SIZE_KB, SQL_DATATYPE_INTEGER);

    // expect calls to destory AVCU/CDM session.
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_AvcuCdmSessionContextDeletion(&p_context_handle, &cdm_instance_handle, sessionInfo.sessionHandle);

    // expect setting of error status.
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_LAST_ERROR, EMD_PLANNER_PROP_MSP_SESSION_LAST_ERROR, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_STRATEGY_RECORD, EMD_PLANNER_PROP_STRATEGY_RECORD, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_BOOKING_STATUS, EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS, EMD_PLANNER_PROP_CONTENT_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_RECORD_REASON, EMD_PLANNER_PROP_RECORD_REASON, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_IS_FAILED, EMD_PLANNER_PROP_IS_FAILED, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_DOWNLOAD_COMPLETION_STATUS, EMD_PLANNER_PROP_DOWNLOAD_COMPLETION_STATUS, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_EVENT_STATUS, EMD_PLANNER_PROP_XTV_EVENT_STATUS, SQL_DATATYPE_INTEGER);


    // expect download error notification
    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_ERROR_OCCURED)
        .ignoreOtherParameters();

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_COMPLETED)
        .ignoreOtherParameters();

    // update session state to completed
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_SESSION_STATE, EMD_PLANNER_PROP_MSP_SESSION_STATE, SQL_DATATYPE_INTEGER);
    ExpectOneCall_SetDPProperty(E_XCATALOG_PROP_MSP_LIST_POSITION, EMD_PLANNER_PROP_MSP_LIST_POSITION, SQL_DATATYPE_INTEGER);

    mock()
        .expectOneCall("TEST_SessionNotificationClBk")
        .withParameter("identifier", session_handle)
        .withParameter("reason", E_MSP_NOTIFY_SESSION_DESTROYED)
        .ignoreOtherParameters();

     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

    CHECK_EQUAL(MSP_STATUS_OK, MSP_DestroyContext(session_context_handle));
}


IGNORE_TEST(AbrVodDownload, AuthTokenRequest)
{
    MEDIA_SESSION_HANDLE session_handle;
    AVCU_API_CONTEXT_HANDLE p_context_handle;
    MEDIA_SESSION_EVENT session_event;
    AVCU_CDM_API_INSTANCE_HANDLE cdm_instance_handle;
    AVCU_API_SESSION_CREATION_INFO sessionInfo;
    MEDIA_SESSION_STATE session_state = E_SESSION_STATE_UNDEF;
    SESSION_CONTEXT_HANDLE session_context_handle;
    DBP_CONTENT_ELEMENT_Comparator content_element_comparator;
    AVCU_API_SESSION_CREATION_INFO_Copier avcu_api_session_creation_info_copier;

    mock().installCopier("AVCU_API_SESSION_CREATION_INFO", avcu_api_session_creation_info_copier);
    mock().installComparator("DBP_CONTENT_ELEMENT", content_element_comparator);

    XRCM_JOB_HANDLE  job_handle = 0xdeadbeef;
    ExpectOneCall_CreateSession(&session_handle, &p_context_handle, &cdm_instance_handle, &sessionInfo, &session_context_handle, &job_handle);

    CAbrVodDldSession *vodDldSession =  reinterpret_cast<CAbrVodDldSession*>(session_handle);

    //download progress notification handling
     ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 1%
     AVCU_API_STATISTICS statistics = {0};
     statistics.abr.downloadProgressPercentage = 1U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 5%
     statistics.abr.downloadProgressPercentage = 5U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

   ExpectOneCall_SetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, SQL_DATATYPE_INTEGER);

    // download progress notification 100%
     statistics.abr.downloadProgressPercentage = 100U;
     CAbrVodDldSession::AvcuDownloadStatisticsNotifyHandler((void *)session_handle, p_context_handle, &statistics);

    // Auth token request.
    const char* lic_request_data = "This is license request data";
    unsigned char *payload = (unsigned char*)malloc(strlen(lic_request_data) + 1);
    memset(payload, 0, strlen(lic_request_data) + 1);
    uint32_t payload_size = strlen(lic_request_data) + 1;

    memcpy(payload, lic_request_data, strlen(lic_request_data));

    // expect vws server port read
    SYSTEMCONFIG_HANDLE cfg_handle = 0xddccbbaa;

    uint32_t vws_server_port = 8080;
    ExpectOneCall_GetVwsServerPort(&cfg_handle, &vws_server_port);

    // expect download ID property
    ExpectOneCall_GetDPProperty(XCATALOG_PROP_ILLEGAL, EMD_PLANNER_PROP_DOWNLOAD_ID);

    // expect file close
    mock()
        .expectOneCall("SYSTEMCONFIG_CloseFile")
        .withParameter("handle", cfg_handle)
        .andReturnValue(SYSTEMCONFIG_STATUS_OK);

    // expect http Init
    mock()
        .expectOneCall("HTTPCLIENT_API_Initialise")
        .andReturnValue(0);

    // expect http async request.
    HTTP_API_Handle_t *http_session_handle = (void*)0xaabbccdd;
    mock()
        .expectOneCall("HTTPCLIENT_API_SendAsyncRequest")
        .withParameter("requestMethod", HTTP_REQUEST_METHOD_GET)
        .withParameter("user_data", (unsigned long long int)session_handle)
        .withParameter("req_header_options", (void*)NULL)
        .withParameter("req_header_options_len", 0)
        .withOutputParameterReturning("session_handle", &http_session_handle, sizeof(http_session_handle))
        .andReturnValue(0);

    AVCU_CDM_API_DECRYPTER_HANDLE cdm_decrypter_handle = 0xaabbccdd;
    CAbrVodDldSession::AvcuDownloadCdmEventCallback(cdm_decrypter_handle,
                                                (const void *)session_handle, AVCU_CDM_API_EventType_KeyMessage, (const uint8_t *)payload, (payload_size-1));


   // trigger http write call back with drm token data - chunk 1
    const char* drm_token1 = "This is drm_token part 1";
    const char* drm_token2 = "~This is drm_token part 2";

    payload = (unsigned char*)malloc(strlen(drm_token1));
    payload_size = strlen(drm_token1);

    memcpy(payload, drm_token1, strlen(drm_token1));

    CAbrVodDldSession::HttpWriteCallback((const char *)payload, size_t (payload_size), 1, (void *)session_handle);

    // trigger http write call back with drm token data - chunk 2
    payload = (unsigned char*)malloc(strlen(drm_token2));
    payload_size = strlen(drm_token2);

    memcpy(payload, drm_token2, strlen(drm_token2));

    CAbrVodDldSession::HttpWriteCallback((const char *)payload, size_t (payload_size), 1, (void *)session_handle);

    // download complete
    // expect http session destory

    mock()
        .expectOneCall("HTTP_API_GetInfo")
        .withParameter("handle", http_session_handle)
        .withParameter("info", HTTP_API_INFO_RESPONSE_CODE)
        .andReturnValue(HTTP_API_E_OK);

    mock()
        .expectOneCall("HTTP_API_SessionDestroy")
        .withParameter("session_handle", http_session_handle);

    CAbrVodDldSession::HttpAsyncNotificationCallback((HTTP_API_Handle_t *)http_session_handle,
                                                  HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED, 0, (void *)session_handle);

    // stop session handling.
    ExpectOneCall_StopSession(session_handle, p_context_handle, cdm_instance_handle, sessionInfo, session_context_handle);
}

