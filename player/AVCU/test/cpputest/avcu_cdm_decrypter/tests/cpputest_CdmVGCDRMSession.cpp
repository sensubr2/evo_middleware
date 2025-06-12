#include "CppUTest/TestHarness.h"
#include "CppUTestExt/MockSupport.h"
#include <string>
#include <cstring>
#include <iostream>

extern "C"
{
    /* Add c only include files here */
    #include "avcu_api.h"
    #include "systemstring.h"
    #include "systemlang.h"
    #include "vg_cadrm_api.fff.h"
    #include "vgc_drm_content.fff.h"
    #include "vgc_drm.fff.h"
}

#include "avcu_cdm_decrypter.hpp"
#include "avcu_cdm_vgcdrm.hpp"
#include "ABR.h"

#define CDM_INSTANCE_HANDLE_VALID   0x01
#define CDM_INSTANCE_HANDLE_INVALID 0xFF

void TestCDMSessionCallback(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                            const void *userData,
                            AVCU_CDM_API_EventType eventType,
                            const uint8_t *eventData,
                            uint32_t eventLen)
{
}

static VGC_SESSION_NOTIFICATION *vgc_client_cb = NULL;

static VG_STATUS custom_VGC_SESSION_RegisterClient (VGC_SESSION_NOTIFICATION *client_notifcation_callback, VG_ULONG *client_id)
{
    vgc_client_cb = client_notifcation_callback;

    return VGC_SESSION_STATUS_OK;
}

static VG_STATUS session_open(uint32_t operation_status, bool status_only)
{
    VG_UBYTE buffer[14 + 28] = { 0 };
    size_t size = 0u;

    /* Start with operation status - 14 bytes.
     */
    buffer[0] = VG_SESSION_OPERATION_STATUS_DESC_TAG;
    buffer[1] = 12;

    std::memcpy(&buffer[2], &operation_status, 4);

    size += 14;

    if (!status_only)
    {
        if (operation_status == VG_SESSION_OPERATION_STATUS_OK)
        {
            uint16_t license_identifier_length = 24;

            buffer[14] = VG_SESSION_LICENSE_IDENTIFIER_DESC_TAG;
            buffer[15] = 26;

            buffer[16] = (license_identifier_length >> 8) & 0xff;
            buffer[17] = license_identifier_length & 0xff;

            std::memcpy(&buffer[18], "HERE-IS-YOUR-LICENCE-ID", license_identifier_length);

            size += 28;
        }
        else
        {
            uint16_t blob_length = 18;

            buffer[14] = VG_SESSION_DRM_RESPONSE_BLOB_DESC_TAG;
            buffer[15] = 20;

            buffer[16] = (blob_length >> 8) & 0xff;
            buffer[17] = blob_length & 0xff;

            std::memcpy(&buffer[18], "HERE-IS-YOUR-BLOB", blob_length);

            size += 22;
        }
    }

    VG_STATUS status = vgc_client_cb(0u /*client_id*/, 0u /*session_handle*/, VG_SESSION_NOTIFICATION_COMMON, size, buffer);
    if (!status_only)
    {
        CHECK_EQUAL(VG_STATUS_OK, status);
    }
    else
    {
        CHECK_EQUAL(VG_STATUS_FAIL, status);
    }

    return VGC_SESSION_STATUS_OK;
}

static VG_STATUS custom_VGC_SESSION_Open(VG_ULONG client_id, VG_ULONG desc_list_length, VG_UBYTE *desc_list, VG_ULONG *session_handle)
{
    mock().actualCall("VGC_SESSION_Open").withParameter("desc_list_length", desc_list_length);

    return session_open(VG_SESSION_OPERATION_STATUS_OK, false);
}

static VG_STATUS custom_VGC_SESSION_Open_Error(VG_ULONG client_id, VG_ULONG desc_list_length, VG_UBYTE *desc_list, VG_ULONG *session_handle)
{
    return session_open(VG_SESSION_OPERATION_STATUS_FAILURE, false);
}

static VG_STATUS custom_VGC_SESSION_Open_ErrorNoBlob(VG_ULONG client_id, VG_ULONG desc_list_length, VG_UBYTE *desc_list, VG_ULONG *session_handle)
{
    return session_open(VG_SESSION_OPERATION_STATUS_FAILURE, true);
}

static VG_STATUS custom_VGC_SESSION_Close(VG_ULONG session_handle)
{
    VG_STATUS status = vgc_client_cb(0u /*client_id*/, 0u /*session_handle*/, VG_SESSION_NOTIFICATION_CLOSE_ACK, 0u, NULL);
    CHECK_EQUAL(VG_STATUS_OK, status);

    return VGC_SESSION_STATUS_OK;
}

VGC_DRM_STATUS custom_VGC_DRM_CONTENT_SetOperationNotify(VGC_DRM_HANDLE handle, VGC_DRM_CONTENT_OperationNotify * operationNotifyCallback)
{
    operationNotifyCallback(handle, VGC_DRM_CONTENT_OPERATION_ID_PROCESS_CHUNK, VGC_DRM_CONTENT_OPERATION_STATUS_FAILED, 0u, 0u, NULL);

    return VGC_DRM_STATUS_OK;
}

TEST_GROUP(CdmVGCDRMSession)
{
    CDMCPP::CdmVGCDRMSession m_session;
    CDMCPP::CdmInstance m_cdmInstance = CDMCPP::CdmInstance(0u, NULL, NULL);

    void setup()
    {
        FFF_RESET;
    }

    void teardown()
    {
        mock().checkExpectations();

        mock().clear();
    }

    SYSTEMSTRING_Handle SysStringFromStdString(std::string stdString)
    {

        SYSTEMSTRING_Handle handle;

        CHECK_TRUE(SYSTEM_STATUS_IS_OK(SYSTEMSTRING_Create((const uint8_t *)stdString.c_str(),
                        stdString.length(),
                        SYSTEMSTRING_ENCODING_ISO_8859_1,
                        SYSTEMLANG_ISO639_any,
                        true,
                        &handle)));

        return handle;
    }
};

TEST(CdmVGCDRMSession, create_a_session_with_valid_params)
{
    std::string initData = "random init data";
    std::string appData = "I don't know what this is for";

    CHECK_TRUE(SYSTEM_STATUS_IS_OK(m_session.CreateSession(0,
                                                           (const uint8_t *) initData.c_str(),
                                                           initData.length(),
                                                           SysStringFromStdString(appData))));

    CHECK_TRUE(SYSTEM_STATUS_IS_OK(m_session.CloseDecrypter()));
    CHECK_TRUE(SYSTEM_STATUS_IS_OK(m_session.RemoveDecrypter()));
}

TEST(CdmVGCDRMSession, create_multiple_sessions_with_valid_params)
{
    std::string initData = "random init data";
    std::string appData = "I don't know what this is for";

    CHECK_TRUE(SYSTEM_STATUS_IS_OK(m_session.CreateSession(0,
                                                           (const uint8_t *) initData.c_str(),
                                                           initData.length(),
                                                           SysStringFromStdString(appData))));

    initData.assign("new init data");

    CDMCPP::CdmVGCDRMSession session2;
    CHECK_TRUE(SYSTEM_STATUS_IS_OK(session2.CreateSession(0,
                                                          (const uint8_t *) initData.c_str(),
                                                          initData.length(),
                                                          SysStringFromStdString(appData))));

    CHECK_TRUE(SYSTEM_STATUS_IS_OK(m_session.CloseDecrypter()));
    CHECK_TRUE(SYSTEM_STATUS_IS_OK(m_session.RemoveDecrypter()));

    CHECK_TRUE(SYSTEM_STATUS_IS_OK(session2.CloseDecrypter()));
    CHECK_TRUE(SYSTEM_STATUS_IS_OK(session2.RemoveDecrypter()));
}

TEST(CdmVGCDRMSession, create_a_session_with_invalid_params)
{
    std::string initData = "random init data";
    std::string appData = "I don't know what this is for";

    CHECK_FALSE(SYSTEM_STATUS_IS_OK(m_session.CreateSession(0, NULL, 0, SysStringFromStdString(appData))));
}

TEST(CdmVGCDRMSession, request_licence_invalid_params)
{
    AVCU_CDM_API_EventType eventType;
    ACVU_CDM_RAW_DATA licenceRequestHandle;

    CHECK_FALSE(SYSTEM_STATUS_IS_OK(m_session.RequestLicense(0, NULL, NULL, NULL)));
    CHECK_FALSE(SYSTEM_STATUS_IS_OK(m_session.RequestLicense(0, TestCDMSessionCallback, &eventType, NULL)));
    CHECK_EQUAL(AVCU_CDM_API_EventType_KeyError, eventType);
    CHECK_FALSE(SYSTEM_STATUS_IS_OK(m_session.RequestLicense(0, TestCDMSessionCallback, NULL, &licenceRequestHandle)));
    CHECK_FALSE(SYSTEM_STATUS_IS_OK(m_session.RequestLicense(0, NULL, &eventType, &licenceRequestHandle)));
    CHECK_EQUAL(AVCU_CDM_API_EventType_KeyError, eventType);
}

TEST(CdmVGCDRMSession, request_licence_valid_params)
{
    std::string initData = "random init data";
    std::string appData = "I don't know what this is for";
    AVCU_CDM_API_EventType eventType;
    ACVU_CDM_RAW_DATA licenceRequestHandle;

    /* Configure fakes */
    VGC_SESSION_RegisterClient_fake.custom_fake = custom_VGC_SESSION_RegisterClient;
    VGC_SESSION_Open_fake.custom_fake = custom_VGC_SESSION_Open;
    VGC_SESSION_Close_fake.custom_fake = custom_VGC_SESSION_Close;

    VGC_SESSION_UnregisterClient_fake.return_val = VGC_SESSION_STATUS_OK;

    /* Fakes for successful Decryption Object Creation */
    VGC_DRM_CONTENT_CreateObject_fake.custom_fake = VGC_DRM_CONTENT_CreateObject_Successfully;
    VGC_DRM_CONTENT_SetOperationNotify_fake.custom_fake = VGC_DRM_CONTENT_SetOperationNotify_Successfully;
    VGC_DRM_CONTENT_SetOperation_fake.return_val = VGC_DRM_STATUS_OK;
    VGC_DRM_CONTENT_AssignLicenseByIdentifier_fake.return_val = VGC_DRM_STATUS_OK;
    VGC_DRM_CONTENT_Prepare_fake.custom_fake = VGC_DRM_CONTENT_Prepare_Successfully;
    VGC_DRM_GetObjectClientData_fake.return_val = VGC_DRM_STATUS_OK;
    VGC_DRM_CONTENT_GetStatus_fake.return_val = VGC_DRM_STATUS_OK;
    VGC_DRM_CONTENT_GetDrmParameters_fake.return_val = VGC_DRM_STATUS_OK;

    CHECK_TRUE(SYSTEM_STATUS_IS_OK(m_session.CreateSession(0,
                                                           (uint8_t *) initData.c_str(),
                                                           initData.length(),
                                                           SysStringFromStdString(appData))));

    // RequestLicense ends up calling VGC_SESSION_Open
    // See CADRM-ICD-001 for details of descriptors
    uint32_t expected_desc_list_length = 2 + 5 + // OPERATION DESCRIPTOR
                                         2 + 1 + // CONTENT TYPE DESCRIPTOR
                                         2 + initData.length() + 1 + // ASSET DESCRIPTOR + terminating null byte
                                         2 + appData.length() + // LICENSE AUTH TOKEN DESCRIPTOR
                                         2 + 2; // SSID DESCRIPTOR

    mock().expectOneCall("VGC_SESSION_Open").withParameter("desc_list_length", expected_desc_list_length);
    CHECK_TRUE(SYSTEM_STATUS_IS_OK(m_session.RequestLicense(0, TestCDMSessionCallback, &eventType, &licenceRequestHandle)));
    CHECK_EQUAL(AVCU_CDM_API_EventType_KeyMessage, eventType);

    CHECK_TRUE(SYSTEM_STATUS_IS_OK(m_session.CloseDecrypter()));
    CHECK_TRUE(SYSTEM_STATUS_IS_OK(m_session.RemoveDecrypter()));

    // Verify that the license identifier length was decoded correctly.
    LONGS_EQUAL(24, VGC_DRM_CONTENT_AssignLicenseByIdentifier_fake.arg2_history[0]);

    // The session as not been created, so licence handle will be NULL
    //CHECK_EQUAL(SYSTEMSTRING_NULL_HANDLE, licenceHandle);
}


TEST(CdmVGCDRMSession, update_decrypter_device_instance)
{
    std::string initData = "random init data";
    std::string appData = "I don't know what this is for";
    AVCU_CDM_API_EventType eventType;
    ACVU_CDM_RAW_DATA licenceRequestHandle;
    uint32_t device_instance = 0x123u;

    /* Configure fakes */
    VGC_SESSION_RegisterClient_fake.custom_fake = custom_VGC_SESSION_RegisterClient;
    VGC_SESSION_Open_fake.custom_fake = custom_VGC_SESSION_Open;
    VGC_SESSION_Close_fake.custom_fake = custom_VGC_SESSION_Close;

    VGC_SESSION_UnregisterClient_fake.return_val = VGC_SESSION_STATUS_OK;

    /* Fakes for successful Decryption Object Creation */
    VGC_DRM_CONTENT_CreateObject_fake.custom_fake = VGC_DRM_CONTENT_CreateObject_Successfully;
    VGC_DRM_CONTENT_SetOperationNotify_fake.custom_fake = VGC_DRM_CONTENT_SetOperationNotify_Successfully;
    VGC_DRM_CONTENT_SetOperation_fake.return_val = VGC_DRM_STATUS_OK;
    VGC_DRM_CONTENT_AssignLicenseByIdentifier_fake.return_val = VGC_DRM_STATUS_OK;
    VGC_DRM_CONTENT_Prepare_fake.custom_fake = VGC_DRM_CONTENT_Prepare_Successfully;
    VGC_DRM_GetObjectClientData_fake.return_val = VGC_DRM_STATUS_OK;
    VGC_DRM_CONTENT_GetStatus_fake.return_val = VGC_DRM_STATUS_OK;
    VGC_DRM_CONTENT_GetDrmParameters_fake.return_val = VGC_DRM_STATUS_OK;

    CHECK_TRUE(SYSTEM_STATUS_IS_OK(m_session.CreateSession(0,
                                                           (uint8_t *) initData.c_str(),
                                                           initData.length(),
                                                           SysStringFromStdString(appData))));
    // RequestLicense ends up calling VGC_SESSION_Open
    // See CADRM-ICD-001 for details of descriptors
    uint32_t expected_desc_list_length = 2 + 5 + // OPERATION DESCRIPTOR
                                         2 + 1 + // CONTENT TYPE DESCRIPTOR
                                         2 + initData.length() + 1 + // ASSET DESCRIPTOR + terminating null byte
                                         2 + appData.length() + // LICENSE AUTH TOKEN DESCRIPTOR
                                         2 + 2; // SSID DESCRIPTOR

    mock().expectOneCall("VGC_SESSION_Open").withParameter("desc_list_length", expected_desc_list_length);
    CHECK_TRUE(SYSTEM_STATUS_IS_OK(m_session.RequestLicense(0, TestCDMSessionCallback, &eventType, &licenceRequestHandle)));
    CHECK_EQUAL(AVCU_CDM_API_EventType_KeyMessage, eventType);


    // Verify that the license identifier length was decoded correctly.
    LONGS_EQUAL(24, VGC_DRM_CONTENT_AssignLicenseByIdentifier_fake.arg2_history[0]);

    // Update Decrypter with device instance
    mock().expectOneCall("VGC_DRM_CONTENT_SetChunksProperties")
          .withParameter("src_device_instance", 0x123u)
          .withParameter("dest_device_instance", 0x123u)
          .withParameter("valid_mask", 0x00000005u)
          .withParameter("chunk_flags", 0u);
    CHECK_TRUE(SYSTEM_STATUS_IS_OK(m_session.UpdateDecrypterDeviceInstance(device_instance)));

    //Set Decrypter with different params
    device_instance = 0x8765u;
    mock().expectOneCall("VGC_DRM_CONTENT_SetChunksProperties")
          .withParameter("src_device_instance", 0x8765u)
          .withParameter("dest_device_instance", 0x8765u)
          .withParameter("valid_mask", 0x00000005u)
          .withParameter("chunk_flags", 0u);
    CHECK_TRUE(SYSTEM_STATUS_IS_OK(m_session.UpdateDecrypterDeviceInstance(device_instance)));

    CHECK_TRUE(SYSTEM_STATUS_IS_OK(m_session.CloseDecrypter()));
    CHECK_TRUE(SYSTEM_STATUS_IS_OK(m_session.RemoveDecrypter()));
}


TEST(CdmVGCDRMSession, request_licence_failing_vgc_session_open)
{
    std::string initData = "random init data";
    std::string appData = "I don't know what this is for";
    AVCU_CDM_API_EventType eventType;
    ACVU_CDM_RAW_DATA licenceRequestHandle;

    /* Configure fakes */
    VGC_SESSION_RegisterClient_fake.return_val = VGC_SESSION_STATUS_FAIL;
    VGC_SESSION_Open_fake.return_val = VGC_SESSION_STATUS_OK;

    CHECK_TRUE(SYSTEM_STATUS_IS_OK(m_session.CreateSession(0,
                                                           (uint8_t *) initData.c_str(),
                                                           initData.length(),
                                                           SysStringFromStdString(appData))));

    CHECK_TRUE(!SYSTEM_STATUS_IS_OK(m_session.RequestLicense(0, TestCDMSessionCallback, &eventType, &licenceRequestHandle)));
    CHECK_EQUAL(AVCU_CDM_API_EventType_KeyError, eventType);

    CHECK_TRUE(SYSTEM_STATUS_IS_OK(m_session.CloseDecrypter()));
    CHECK_TRUE(SYSTEM_STATUS_IS_OK(m_session.RemoveDecrypter()));
}

TEST(CdmVGCDRMSession, request_licence_failing_vgc_register_client)
{
    std::string initData = "random init data";
    std::string appData = "I don't know what this is for";
    AVCU_CDM_API_EventType eventType;
    ACVU_CDM_RAW_DATA licenceRequestHandle;

    /* Configure fakes */
    VGC_SESSION_RegisterClient_fake.return_val = VGC_SESSION_STATUS_OK;
    VGC_SESSION_Open_fake.return_val = VGC_SESSION_STATUS_FAIL;

    CHECK_TRUE(SYSTEM_STATUS_IS_OK(m_session.CreateSession(0,
                                                           (uint8_t *) initData.c_str(),
                                                           initData.length(),
                                                           SysStringFromStdString(appData))));

    CHECK_TRUE(!SYSTEM_STATUS_IS_OK(m_session.RequestLicense(0, TestCDMSessionCallback, &eventType, &licenceRequestHandle)));
    CHECK_EQUAL(AVCU_CDM_API_EventType_KeyError, eventType);

    CHECK_TRUE(SYSTEM_STATUS_IS_OK(m_session.CloseDecrypter()));
    CHECK_TRUE(SYSTEM_STATUS_IS_OK(m_session.RemoveDecrypter()));
}

TEST(CdmVGCDRMSession, RequestLicence_VgcReturnsFailure_ServerSendsFailureNotification)
{
    std::string initData = "random init data";
    std::string appData = "I don't know what this is for";
    AVCU_CDM_API_EventType eventType;
    ACVU_CDM_RAW_DATA licenceRequestHandle;

    /* Configure fakes */
    VGC_SESSION_RegisterClient_fake.custom_fake = custom_VGC_SESSION_RegisterClient;
    VGC_SESSION_Open_fake.custom_fake = custom_VGC_SESSION_Open_Error;

    mock("decrypter").expectOneCall("GetCdmInstance").withParameter("cdmInstanceHandle", 1).andReturnValue(&m_cdmInstance);
    mock().expectOneCall("SYSTEMOBJECT_Create").withParameter("type", SYSTEMOBJECT_TYPE_DRMVI);
    mock().expectOneCall("SYSTEMOBJECT_SetByteArray").withParameter("property", SYSTEMOBJECT_DRMVI_PROPID_BA_DATA);
    mock().expectOneCall("SYSTEMOBJECT_Delete");
    mock().expectOneCall("CdmInstance::HandleErrorNotification").withParameter("exception", SYSTEM_EXCEPTION_TYPE_LICENSE_SERVICE_UNAVAILABLE);

    CHECK_TRUE(SYSTEM_STATUS_IS_OK(m_session.CreateSession(1, (uint8_t *) initData.c_str(),
                                                           initData.length(),
                                                           SysStringFromStdString(appData))));
    CHECK_FALSE(SYSTEM_STATUS_IS_OK(m_session.RequestLicense(0, TestCDMSessionCallback, &eventType, &licenceRequestHandle)));
    CHECK_EQUAL(AVCU_CDM_API_EventType_KeyError, eventType);

    CHECK_TRUE(SYSTEM_STATUS_IS_OK(m_session.CloseDecrypter()));
    CHECK_TRUE(SYSTEM_STATUS_IS_OK(m_session.RemoveDecrypter()));
}

TEST(CdmVGCDRMSession, RequestLicence_VgcReturnsFailure_SystemObjectCreationFailure)
{
    std::string initData = "random init data";
    std::string appData = "I don't know what this is for";
    AVCU_CDM_API_EventType eventType;
    ACVU_CDM_RAW_DATA licenceRequestHandle;

    /* Configure fakes */
    VGC_SESSION_RegisterClient_fake.custom_fake = custom_VGC_SESSION_RegisterClient;
    VGC_SESSION_Open_fake.custom_fake = custom_VGC_SESSION_Open_Error;

    mock().expectOneCall("SYSTEMOBJECT_Create").withParameter("type", SYSTEMOBJECT_TYPE_DRMVI).andReturnValue((int)SYSTEMOBJECT_STATUS_NOT_OK);
    mock().expectNoCall("SYSTEMOBJECT_SetByteArray");
    mock().expectNoCall("SYSTEMOBJECT_Delete");
    mock().expectNoCall("CdmInstance::HandleErrorNotification");

    CHECK_TRUE(SYSTEM_STATUS_IS_OK(m_session.CreateSession(1, (uint8_t *) initData.c_str(),
                                                           initData.length(),
                                                           SysStringFromStdString(appData))));
    CHECK_FALSE(SYSTEM_STATUS_IS_OK(m_session.RequestLicense(0, TestCDMSessionCallback, &eventType, &licenceRequestHandle)));
    CHECK_EQUAL(AVCU_CDM_API_EventType_KeyError, eventType);

    CHECK_TRUE(SYSTEM_STATUS_IS_OK(m_session.CloseDecrypter()));
    CHECK_TRUE(SYSTEM_STATUS_IS_OK(m_session.RemoveDecrypter()));
}

TEST(CdmVGCDRMSession, RequestLicence_VgcReturnsFailure_SystemObjectSetPropertyFailure)
{
    std::string initData = "random init data";
    std::string appData = "I don't know what this is for";
    AVCU_CDM_API_EventType eventType;
    ACVU_CDM_RAW_DATA licenceRequestHandle;

    /* Configure fakes */
    VGC_SESSION_RegisterClient_fake.custom_fake = custom_VGC_SESSION_RegisterClient;
    VGC_SESSION_Open_fake.custom_fake = custom_VGC_SESSION_Open_Error;

    mock().expectOneCall("SYSTEMOBJECT_Create").withParameter("type", SYSTEMOBJECT_TYPE_DRMVI);
    mock().expectOneCall("SYSTEMOBJECT_SetByteArray").withParameter("property", SYSTEMOBJECT_DRMVI_PROPID_BA_DATA).andReturnValue((int)SYSTEMOBJECT_STATUS_NOT_OK);
    mock().expectOneCall("SYSTEMOBJECT_Delete");
    mock().expectNoCall("CdmInstance::HandleErrorNotification");

    CHECK_TRUE(SYSTEM_STATUS_IS_OK(m_session.CreateSession(1, (uint8_t *) initData.c_str(),
                                                           initData.length(),
                                                           SysStringFromStdString(appData))));
    CHECK_FALSE(SYSTEM_STATUS_IS_OK(m_session.RequestLicense(0, TestCDMSessionCallback, &eventType, &licenceRequestHandle)));
    CHECK_EQUAL(AVCU_CDM_API_EventType_KeyError, eventType);

    CHECK_TRUE(SYSTEM_STATUS_IS_OK(m_session.CloseDecrypter()));
    CHECK_TRUE(SYSTEM_STATUS_IS_OK(m_session.RemoveDecrypter()));
}

TEST(CdmVGCDRMSession, RequestLicence_VgcReturnsFailure_InvalidCdmInstanceHandle)
{
    std::string initData = "random init data";
    std::string appData = "I don't know what this is for";
    AVCU_CDM_API_EventType eventType;
    ACVU_CDM_RAW_DATA licenceRequestHandle;

    /* Configure fakes */
    VGC_SESSION_RegisterClient_fake.custom_fake = custom_VGC_SESSION_RegisterClient;
    VGC_SESSION_Open_fake.custom_fake = custom_VGC_SESSION_Open_Error;

    mock("decrypter").expectOneCall("GetCdmInstance").withParameter("cdmInstanceHandle", 1);
    mock().expectOneCall("SYSTEMOBJECT_Create").withParameter("type", SYSTEMOBJECT_TYPE_DRMVI);
    mock().expectOneCall("SYSTEMOBJECT_SetByteArray").withParameter("property", SYSTEMOBJECT_DRMVI_PROPID_BA_DATA);
    mock().expectOneCall("SYSTEMOBJECT_Delete");

    mock().expectNoCall("CdmInstance::HandleVgcErrorNotification");

    CHECK_TRUE(SYSTEM_STATUS_IS_OK(m_session.CreateSession(1, (uint8_t *) initData.c_str(),
                                                           initData.length(),
                                                           SysStringFromStdString(appData))));
    CHECK_FALSE(SYSTEM_STATUS_IS_OK(m_session.RequestLicense(0, TestCDMSessionCallback, &eventType, &licenceRequestHandle)));
    CHECK_EQUAL(AVCU_CDM_API_EventType_KeyError, eventType);

    CHECK_TRUE(SYSTEM_STATUS_IS_OK(m_session.CloseDecrypter()));
    CHECK_TRUE(SYSTEM_STATUS_IS_OK(m_session.RemoveDecrypter()));
}

TEST(CdmVGCDRMSession, RequestLicence_VgcReturnsFailure_ResponseWithoutVgcBlob)
{
    std::string initData = "random init data";
    std::string appData = "I don't know what this is for";
    AVCU_CDM_API_EventType eventType;
    ACVU_CDM_RAW_DATA licenceRequestHandle;

    /* Configure fakes */
    VGC_SESSION_RegisterClient_fake.custom_fake = custom_VGC_SESSION_RegisterClient;
    VGC_SESSION_Open_fake.custom_fake = custom_VGC_SESSION_Open_ErrorNoBlob;

    mock().expectNoCall("CdmInstance::HandleVgcErrorNotification");

    CHECK_TRUE(SYSTEM_STATUS_IS_OK(m_session.CreateSession(1, (uint8_t *) initData.c_str(),
                                                           initData.length(),
                                                           SysStringFromStdString(appData))));
    CHECK_FALSE(SYSTEM_STATUS_IS_OK(m_session.RequestLicense(0, TestCDMSessionCallback, &eventType, &licenceRequestHandle)));
    CHECK_EQUAL(AVCU_CDM_API_EventType_KeyError, eventType);

    CHECK_TRUE(SYSTEM_STATUS_IS_OK(m_session.CloseDecrypter()));
    CHECK_TRUE(SYSTEM_STATUS_IS_OK(m_session.RemoveDecrypter()));
}

TEST(CdmVGCDRMSession, update_decrypter_invalid_params)
{
    AVCU_CDM_API_EventType eventType;
    std::string licenceData = "something secret";
    uint32_t cdmStatus;

    // Event type is not checked for being NULL so I guess must always be valid...
    CHECK_FALSE(SYSTEM_STATUS_IS_OK(m_session.UpdateDecrypter(NULL, 0, NULL, &eventType, NULL, &cdmStatus)));
    CHECK_EQUAL(AVCU_CDM_API_EventType_KeyError, eventType);
    CHECK_FALSE(SYSTEM_STATUS_IS_OK(m_session.UpdateDecrypter(
                    NULL,
                    licenceData.length(),
                    TestCDMSessionCallback,
                    &eventType,
                    NULL, &cdmStatus)));
    CHECK_EQUAL(AVCU_CDM_API_EventType_KeyError, eventType);
    CHECK_FALSE(SYSTEM_STATUS_IS_OK(m_session.UpdateDecrypter(
                    (uint8_t*)licenceData.c_str(),
                    0,
                    TestCDMSessionCallback,
                    &eventType,
                    NULL, &cdmStatus)));
    CHECK_EQUAL(AVCU_CDM_API_EventType_KeyError, eventType);
    CHECK_FALSE(SYSTEM_STATUS_IS_OK(m_session.UpdateDecrypter(
                    (uint8_t*)licenceData.c_str(),
                    licenceData.length(),
                    NULL,
                    &eventType,
                    NULL, &cdmStatus)));
    CHECK_EQUAL(AVCU_CDM_API_EventType_KeyError, eventType);
}

TEST(CdmVGCDRMSession, update_decrypter_valid_params)
{
    AVCU_CDM_API_EventType eventType;
    std::string licenceData = "something secret";
    uint32_t cdmStatus;

    CHECK_TRUE(SYSTEM_STATUS_IS_OK(m_session.UpdateDecrypter(
                    (uint8_t*)licenceData.c_str(),
                    licenceData.length(),
                    TestCDMSessionCallback,
                    &eventType,
                    NULL, &cdmStatus)));
    CHECK_EQUAL(AVCU_CDM_API_EventType_KeyReady, eventType);
}

TEST(CdmVGCDRMSession, update_decrypter_valid_params_multiple_times)
{
    AVCU_CDM_API_EventType eventType;
    std::string licenceData = "something secret";
    uint32_t cdmStatus;

    CHECK_TRUE(SYSTEM_STATUS_IS_OK(m_session.UpdateDecrypter(
                    (uint8_t*)licenceData.c_str(),
                    licenceData.length(),
                    TestCDMSessionCallback,
                    &eventType,
                    NULL, &cdmStatus)));
    CHECK_EQUAL(AVCU_CDM_API_EventType_KeyReady, eventType);

    licenceData.assign("another secret");
    CHECK_TRUE(SYSTEM_STATUS_IS_OK(m_session.UpdateDecrypter(
                    (uint8_t*)licenceData.c_str(),
                    licenceData.length(),
                    TestCDMSessionCallback,
                    &eventType,
                    NULL, &cdmStatus)));
    CHECK_EQUAL(AVCU_CDM_API_EventType_KeyReady, eventType);
}

TEST(CdmVGCDRMSession, close_decrypter)
{
    VGC_SESSION_Close_fake.return_val = VGC_SESSION_STATUS_OK;
    VGC_SESSION_UnregisterClient_fake.return_val = VGC_SESSION_STATUS_OK;

    CHECK_TRUE(SYSTEM_STATUS_IS_OK(m_session.CloseDecrypter()));
}

TEST(CdmVGCDRMSession, remove_decrypter_when_not_initialised)
{
    CHECK_TRUE(SYSTEM_STATUS_IS_OK(m_session.RemoveDecrypter()));
}

TEST(CdmVGCDRMSession, remove_decrypter_when_initialised)
{
    std::string initData = "random init data";
    std::string appData = "I don't know what this is for";

    std::string licenceData = "something secret";
    AVCU_CDM_API_EventType eventType;
    uint32_t cdmStatus;

    // Create session
    CHECK_TRUE(SYSTEM_STATUS_IS_OK(m_session.CreateSession(0,
                                                           (uint8_t *) initData.c_str(),
                                                           initData.length(),
                                                           SysStringFromStdString(appData))));

    // Update to assign licence
    CHECK_TRUE(SYSTEM_STATUS_IS_OK(m_session.UpdateDecrypter(
                    (uint8_t*)licenceData.c_str(),
                    licenceData.length(),
                    TestCDMSessionCallback,
                    &eventType,
                    NULL, &cdmStatus)));
    CHECK_EQUAL(AVCU_CDM_API_EventType_KeyReady, eventType);

    // Now remove decrypter
    CHECK_TRUE(SYSTEM_STATUS_IS_OK(m_session.RemoveDecrypter()));

    // TODO - check that private members have been reset
    // and memory has been freed.
}

TEST(CdmVGCDRMSession, handle_event_invalid_state)
{
    uint8_t eventData[32];

    mock().expectOneCall("AVCU_CDM_StateMachine_SendStatusToClient").withParameter("err_status", AVCU_CDM_API_STATUS_ERROR);
    m_session.handleEvent(CDMCPP::CdmDecrypterSessionEvent_RequestLicense, eventData, 32);
    mock().checkExpectations();
}

TEST_GROUP(CdmVGCDRMSessionDecryptionObjectCreation)
{
    CDMCPP::CdmVGCDRMSession m_session;
    CDMCPP::CdmInstance m_cdmInstance = CDMCPP::CdmInstance(0u, NULL, NULL);

    uint8_t m_licenseIdBuffer[64];

    void setup()
    {
        FFF_RESET;

        /* Initialise the license id to some fixed pattern. */
        for (uint32_t i = 0; i < sizeof(m_licenseIdBuffer); ++i)
        {
            m_licenseIdBuffer[i] = i;
        }
        m_session.handleVgcLicenseIdUpdate(VG_SESSION_OPERATION_STATUS_OK, m_licenseIdBuffer, sizeof(m_licenseIdBuffer));
    }

    void teardown()
    {
        mock().checkExpectations();
        mock().clear();
    }
};

TEST(CdmVGCDRMSessionDecryptionObjectCreation, test_vgc_drm_content_create_object_failure)
{
    VGC_DRM_CONTENT_CreateObject_fake.return_val = VGC_DRM_STATUS_OUT_OF_RESOURCES;

    UNSIGNED_LONGS_EQUAL(AVCU_CDM_API_STATUS_ERROR, m_session.CreateDecryptionObject());
    CHECK_EQUAL(1, VGC_DRM_CONTENT_CreateObject_fake.call_count);
}

TEST(CdmVGCDRMSessionDecryptionObjectCreation, test_vgc_drm_content_set_operation_notify_failure)
{
    VGC_DRM_CONTENT_CreateObject_fake.custom_fake = VGC_DRM_CONTENT_CreateObject_Successfully;
    VGC_DRM_CONTENT_SetOperationNotify_fake.return_val = VGC_DRM_STATUS_FAIL;

    UNSIGNED_LONGS_EQUAL(AVCU_CDM_API_STATUS_ERROR, m_session.CreateDecryptionObject());

    CHECK_EQUAL(1, VGC_DRM_CONTENT_CreateObject_fake.call_count);
    CHECK_EQUAL(1, VGC_DRM_CONTENT_SetOperationNotify_fake.call_count);

    UNSIGNED_LONGS_EQUAL(DEFAULT_VGC_DRM_HANDLE, VGC_DRM_CONTENT_SetOperationNotify_fake.arg0_history[0]);
    CHECK(VGC_DRM_CONTENT_SetOperationNotify_fake.arg1_history[0] != NULL);
    UNSIGNED_LONGS_EQUAL(AVCU_CDM_API_STATUS_OK, m_session.DestroyDecryptionObject());
}

TEST(CdmVGCDRMSessionDecryptionObjectCreation, test_vgc_drm_content_set_operation_failure)
{
    VGC_DRM_CONTENT_CreateObject_fake.custom_fake = VGC_DRM_CONTENT_CreateObject_Successfully;
    VGC_DRM_CONTENT_SetOperationNotify_fake.return_val = VGC_DRM_STATUS_OK;
    VGC_DRM_CONTENT_SetOperation_fake.return_val = VGC_DRM_STATUS_FAIL;

    UNSIGNED_LONGS_EQUAL(AVCU_CDM_API_STATUS_ERROR, m_session.CreateDecryptionObject());

    CHECK_EQUAL(1, VGC_DRM_CONTENT_CreateObject_fake.call_count);
    CHECK_EQUAL(1, VGC_DRM_CONTENT_SetOperationNotify_fake.call_count);
    CHECK_EQUAL(1, VGC_DRM_CONTENT_SetOperation_fake.call_count);

    UNSIGNED_LONGS_EQUAL(DEFAULT_VGC_DRM_HANDLE, VGC_DRM_CONTENT_SetOperation_fake.arg0_history[0]);
    LONGS_EQUAL(VGC_DRM_CONTENT_OPERATION_DECRYPT, VGC_DRM_CONTENT_SetOperation_fake.arg1_history[0]);
    UNSIGNED_LONGS_EQUAL(AVCU_CDM_API_STATUS_OK, m_session.DestroyDecryptionObject());
}

TEST(CdmVGCDRMSessionDecryptionObjectCreation, test_vgc_drm_content_assign_license_by_identifier_failure)
{
    VGC_DRM_CONTENT_CreateObject_fake.custom_fake = VGC_DRM_CONTENT_CreateObject_Successfully;
    VGC_DRM_CONTENT_SetOperationNotify_fake.return_val = VGC_DRM_STATUS_OK;
    VGC_DRM_CONTENT_SetOperation_fake.return_val = VGC_DRM_STATUS_OK;
    VGC_DRM_CONTENT_AssignLicenseByIdentifier_fake.return_val = VGC_DRM_STATUS_FAIL;

    UNSIGNED_LONGS_EQUAL(AVCU_CDM_API_STATUS_ERROR, m_session.CreateDecryptionObject());

    CHECK_EQUAL(1, VGC_DRM_CONTENT_CreateObject_fake.call_count);
    CHECK_EQUAL(0, VGC_DRM_CONTENT_SetOperationNotify_fake.call_count);
    CHECK_EQUAL(0, VGC_DRM_CONTENT_SetOperation_fake.call_count);
    CHECK_EQUAL(1, VGC_DRM_CONTENT_AssignLicenseByIdentifier_fake.call_count);

    UNSIGNED_LONGS_EQUAL(DEFAULT_VGC_DRM_HANDLE, VGC_DRM_CONTENT_AssignLicenseByIdentifier_fake.arg0_history[0]);
    MEMCMP_EQUAL(m_licenseIdBuffer, VGC_DRM_CONTENT_AssignLicenseByIdentifier_fake.arg1_history[0], sizeof(m_licenseIdBuffer));
    UNSIGNED_LONGS_EQUAL(sizeof(m_licenseIdBuffer), VGC_DRM_CONTENT_AssignLicenseByIdentifier_fake.arg2_history[0]);
    UNSIGNED_LONGS_EQUAL(AVCU_CDM_API_STATUS_OK, m_session.DestroyDecryptionObject());
}

TEST(CdmVGCDRMSessionDecryptionObjectCreation, test_vgc_drm_content_prepare_failure)
{
    VGC_DRM_CONTENT_CreateObject_fake.custom_fake = VGC_DRM_CONTENT_CreateObject_Successfully;
    VGC_DRM_CONTENT_SetOperationNotify_fake.return_val = VGC_DRM_STATUS_OK;
    VGC_DRM_CONTENT_SetOperation_fake.return_val = VGC_DRM_STATUS_OK;
    VGC_DRM_CONTENT_AssignLicenseByIdentifier_fake.return_val = VGC_DRM_STATUS_OK;
    VGC_DRM_CONTENT_Prepare_fake.return_val = VGC_DRM_STATUS_FAIL;

    UNSIGNED_LONGS_EQUAL(AVCU_CDM_API_STATUS_ERROR, m_session.CreateDecryptionObject());
    CHECK_EQUAL(1, VGC_DRM_CONTENT_CreateObject_fake.call_count);
    CHECK_EQUAL(1, VGC_DRM_CONTENT_SetOperationNotify_fake.call_count);
    CHECK_EQUAL(1, VGC_DRM_CONTENT_SetOperation_fake.call_count);
    CHECK_EQUAL(1, VGC_DRM_CONTENT_AssignLicenseByIdentifier_fake.call_count);
    CHECK_EQUAL(1, VGC_DRM_CONTENT_Prepare_fake.call_count);

    UNSIGNED_LONGS_EQUAL(DEFAULT_VGC_DRM_HANDLE, VGC_DRM_CONTENT_Prepare_fake.arg0_history[0]);
    UNSIGNED_LONGS_EQUAL(AVCU_CDM_API_STATUS_OK, m_session.DestroyDecryptionObject());
}

TEST(CdmVGCDRMSessionDecryptionObjectCreation, test_vgc_drm_content_prepare_failure_op_status_failed)
{
    VGC_DRM_CONTENT_CreateObject_fake.custom_fake = VGC_DRM_CONTENT_CreateObject_Successfully;
    VGC_DRM_CONTENT_SetOperationNotify_fake.return_val = VGC_DRM_STATUS_OK;
    VGC_DRM_CONTENT_SetOperation_fake.return_val = VGC_DRM_STATUS_OK;
    VGC_DRM_CONTENT_AssignLicenseByIdentifier_fake.return_val = VGC_DRM_STATUS_OK;
    VGC_DRM_CONTENT_Prepare_fake.custom_fake = VGC_DRM_CONTENT_Prepare_Unsuccessfully;

    mock("decrypter").expectOneCall("GetCdmInstance").ignoreOtherParameters().andReturnValue(&m_cdmInstance);
    mock().expectOneCall("CdmInstance::HandleErrorNotification").withParameter("exception", SYSTEM_EXCEPTION_TYPE_HARDWARE_FAILURE);

    UNSIGNED_LONGS_EQUAL(AVCU_CDM_API_STATUS_ERROR, m_session.CreateDecryptionObject());
    CHECK_EQUAL(1, VGC_DRM_CONTENT_CreateObject_fake.call_count);
    CHECK_EQUAL(1, VGC_DRM_CONTENT_SetOperationNotify_fake.call_count);
    CHECK_EQUAL(1, VGC_DRM_CONTENT_SetOperation_fake.call_count);
    CHECK_EQUAL(1, VGC_DRM_CONTENT_AssignLicenseByIdentifier_fake.call_count);
    CHECK_EQUAL(1, VGC_DRM_CONTENT_Prepare_fake.call_count);

    UNSIGNED_LONGS_EQUAL(DEFAULT_VGC_DRM_HANDLE, VGC_DRM_CONTENT_Prepare_fake.arg0_history[0]);
    UNSIGNED_LONGS_EQUAL(AVCU_CDM_API_STATUS_OK, m_session.DestroyDecryptionObject());
}

TEST(CdmVGCDRMSessionDecryptionObjectCreation, test_vgc_drm_content_get_status_failure)
{
    VGC_DRM_CONTENT_CreateObject_fake.custom_fake = VGC_DRM_CONTENT_CreateObject_Successfully;
    VGC_DRM_CONTENT_SetOperationNotify_fake.custom_fake = VGC_DRM_CONTENT_SetOperationNotify_Successfully;
    VGC_DRM_CONTENT_SetOperation_fake.return_val = VGC_DRM_STATUS_OK;
    VGC_DRM_CONTENT_AssignLicenseByIdentifier_fake.return_val = VGC_DRM_STATUS_OK;
    VGC_DRM_CONTENT_Prepare_fake.custom_fake = VGC_DRM_CONTENT_Prepare_Successfully;
    VGC_DRM_GetObjectClientData_fake.return_val = VGC_DRM_STATUS_OK;
    VGC_DRM_CONTENT_GetStatus_fake.return_val = VGC_DRM_STATUS_FAIL;

    UNSIGNED_LONGS_EQUAL(AVCU_CDM_API_STATUS_ERROR, m_session.CreateDecryptionObject());
    CHECK_EQUAL(1, VGC_DRM_CONTENT_CreateObject_fake.call_count);
    CHECK_EQUAL(1, VGC_DRM_CONTENT_SetOperationNotify_fake.call_count);
    CHECK_EQUAL(1, VGC_DRM_CONTENT_SetOperation_fake.call_count);
    CHECK_EQUAL(1, VGC_DRM_CONTENT_AssignLicenseByIdentifier_fake.call_count);
    CHECK_EQUAL(1, VGC_DRM_CONTENT_Prepare_fake.call_count);
    CHECK_EQUAL(1, VGC_DRM_CONTENT_GetStatus_fake.call_count);

    UNSIGNED_LONGS_EQUAL(DEFAULT_VGC_DRM_HANDLE, VGC_DRM_CONTENT_GetStatus_fake.arg0_history[0]);
    UNSIGNED_LONGS_EQUAL(AVCU_CDM_API_STATUS_OK, m_session.DestroyDecryptionObject());
}

TEST(CdmVGCDRMSessionDecryptionObjectCreation, test_vgc_drm_content_get_drm_parameters_failure)
{
    VGC_DRM_CONTENT_CreateObject_fake.custom_fake = VGC_DRM_CONTENT_CreateObject_Successfully;
    VGC_DRM_CONTENT_SetOperationNotify_fake.custom_fake = VGC_DRM_CONTENT_SetOperationNotify_Successfully;
    VGC_DRM_CONTENT_SetOperation_fake.return_val = VGC_DRM_STATUS_OK;
    VGC_DRM_CONTENT_AssignLicenseByIdentifier_fake.return_val = VGC_DRM_STATUS_OK;
    VGC_DRM_CONTENT_Prepare_fake.custom_fake = VGC_DRM_CONTENT_Prepare_Successfully;
    VGC_DRM_GetObjectClientData_fake.return_val = VGC_DRM_STATUS_OK;
    VGC_DRM_CONTENT_GetStatus_fake.return_val = VGC_DRM_STATUS_OK;
    VGC_DRM_CONTENT_GetDrmParameters_fake.return_val = VGC_DRM_STATUS_FAIL;

    UNSIGNED_LONGS_EQUAL(AVCU_CDM_API_STATUS_ERROR, m_session.CreateDecryptionObject());
    CHECK_EQUAL(1, VGC_DRM_CONTENT_CreateObject_fake.call_count);
    CHECK_EQUAL(1, VGC_DRM_CONTENT_SetOperationNotify_fake.call_count);
    CHECK_EQUAL(1, VGC_DRM_CONTENT_SetOperation_fake.call_count);
    CHECK_EQUAL(1, VGC_DRM_CONTENT_AssignLicenseByIdentifier_fake.call_count);
    CHECK_EQUAL(1, VGC_DRM_CONTENT_Prepare_fake.call_count);
    CHECK_EQUAL(1, VGC_DRM_CONTENT_GetStatus_fake.call_count);
    CHECK_EQUAL(1, VGC_DRM_CONTENT_GetDrmParameters_fake.call_count);

    UNSIGNED_LONGS_EQUAL(DEFAULT_VGC_DRM_HANDLE, VGC_DRM_CONTENT_GetDrmParameters_fake.arg0_history[0]);
    UNSIGNED_LONGS_EQUAL(AVCU_CDM_API_STATUS_OK, m_session.DestroyDecryptionObject());
}

TEST(CdmVGCDRMSessionDecryptionObjectCreation, test_success)
{
    VGC_DRM_CONTENT_CreateObject_fake.custom_fake = VGC_DRM_CONTENT_CreateObject_Successfully;
    VGC_DRM_CONTENT_SetOperationNotify_fake.custom_fake = VGC_DRM_CONTENT_SetOperationNotify_Successfully;
    VGC_DRM_CONTENT_SetOperation_fake.return_val = VGC_DRM_STATUS_OK;
    VGC_DRM_CONTENT_AssignLicenseByIdentifier_fake.return_val = VGC_DRM_STATUS_OK;
    VGC_DRM_CONTENT_Prepare_fake.custom_fake = VGC_DRM_CONTENT_Prepare_Successfully;
    VGC_DRM_GetObjectClientData_fake.return_val = VGC_DRM_STATUS_OK;
    VGC_DRM_CONTENT_GetStatus_fake.return_val = VGC_DRM_STATUS_OK;
    VGC_DRM_CONTENT_GetDrmParameters_fake.return_val = VGC_DRM_STATUS_OK;

    UNSIGNED_LONGS_EQUAL(AVCU_CDM_API_STATUS_OK, m_session.CreateDecryptionObject());
    CHECK_EQUAL(1, VGC_DRM_CONTENT_CreateObject_fake.call_count);
    CHECK_EQUAL(1, VGC_DRM_CONTENT_SetOperationNotify_fake.call_count);
    CHECK_EQUAL(1, VGC_DRM_CONTENT_SetOperation_fake.call_count);
    CHECK_EQUAL(1, VGC_DRM_CONTENT_AssignLicenseByIdentifier_fake.call_count);
    CHECK_EQUAL(1, VGC_DRM_CONTENT_Prepare_fake.call_count);
    CHECK_EQUAL(1, VGC_DRM_CONTENT_GetStatus_fake.call_count);
    CHECK_EQUAL(1, VGC_DRM_CONTENT_GetDrmParameters_fake.call_count);

    UNSIGNED_LONGS_EQUAL(AVCU_CDM_API_STATUS_OK, m_session.DestroyDecryptionObject());
}

TEST_GROUP(CdmVGCDRMSessionDecryptionObjectDestruction)
{
    CDMCPP::CdmVGCDRMSession m_session;

    uint8_t m_licenseIdBuffer[64];

    void setup()
    {
        FFF_RESET;

        /* Initialise the license id to some fixed pattern. */
        for (uint32_t i = 0; i < sizeof(m_licenseIdBuffer); ++i)
        {
            m_licenseIdBuffer[i] = i;
        }
        m_session.handleVgcLicenseIdUpdate(VG_SESSION_OPERATION_STATUS_OK, m_licenseIdBuffer, sizeof(m_licenseIdBuffer));
    }

    void teardown()
    {
        mock().clear();
    }
};

// TODO: Add test case for VGC_DRM_CONTENT_Free failure

// TODO: Add test case for VGC_DRM_CONTENT_Free failure notified by callback

// TODO: Add test case for VGC_DRM_CONTENT_DestroyObject failure

TEST(CdmVGCDRMSessionDecryptionObjectDestruction, test_success)
{
    VGC_DRM_CONTENT_CreateObject_fake.custom_fake = VGC_DRM_CONTENT_CreateObject_Successfully;
    VGC_DRM_CONTENT_SetOperationNotify_fake.custom_fake = VGC_DRM_CONTENT_SetOperationNotify_Successfully;
    VGC_DRM_CONTENT_SetOperation_fake.return_val = VGC_DRM_STATUS_OK;
    VGC_DRM_CONTENT_AssignLicenseByIdentifier_fake.return_val = VGC_DRM_STATUS_OK;
    VGC_DRM_CONTENT_Prepare_fake.custom_fake = VGC_DRM_CONTENT_Prepare_Successfully;
    VGC_DRM_GetObjectClientData_fake.return_val = VGC_DRM_STATUS_OK;
    VGC_DRM_CONTENT_GetStatus_fake.return_val = VGC_DRM_STATUS_OK;
    VGC_DRM_CONTENT_GetDrmParameters_fake.return_val = VGC_DRM_STATUS_OK;
    VGC_DRM_CONTENT_Free_fake.custom_fake = VGC_DRM_CONTENT_Free_Successfully;
    VGC_DRM_CONTENT_DestroyObject_fake.return_val = VGC_DRM_STATUS_OK;

    UNSIGNED_LONGS_EQUAL(AVCU_CDM_API_STATUS_OK, m_session.CreateDecryptionObject());

    UNSIGNED_LONGS_EQUAL(AVCU_CDM_API_STATUS_OK, m_session.DestroyDecryptionObject());

    CHECK_EQUAL(1, VGC_DRM_CONTENT_Free_fake.call_count);
    CHECK_EQUAL(1, VGC_DRM_CONTENT_DestroyObject_fake.call_count);

    UNSIGNED_LONGS_EQUAL(DEFAULT_VGC_DRM_HANDLE, VGC_DRM_CONTENT_Free_fake.arg0_history[0]);
    UNSIGNED_LONGS_EQUAL(DEFAULT_VGC_DRM_HANDLE, VGC_DRM_CONTENT_DestroyObject_fake.arg0_history[0]);
}





TEST_GROUP(CdmVGCDRMSessionDecrypt)
{
    CDMCPP::CdmVGCDRMSession m_session;

    uint8_t m_licenseIdBuffer[64];

    void setup()
    {
        FFF_RESET;

        /* Initialise the license id to some fixed pattern. */
        for (uint32_t i = 0; i < sizeof(m_licenseIdBuffer); ++i)
        {
            m_licenseIdBuffer[i] = i;
        }
        m_session.handleVgcLicenseIdUpdate(VG_SESSION_OPERATION_STATUS_OK, m_licenseIdBuffer, sizeof(m_licenseIdBuffer));

        VGC_DRM_CONTENT_CreateObject_fake.custom_fake = VGC_DRM_CONTENT_CreateObject_Successfully;
        VGC_DRM_CONTENT_SetOperationNotify_fake.custom_fake = VGC_DRM_CONTENT_SetOperationNotify_Successfully;
        VGC_DRM_CONTENT_SetOperation_fake.return_val = VGC_DRM_STATUS_OK;
        VGC_DRM_CONTENT_AssignLicenseByIdentifier_fake.return_val = VGC_DRM_STATUS_OK;
        VGC_DRM_CONTENT_Prepare_fake.custom_fake = VGC_DRM_CONTENT_Prepare_Successfully;
        VGC_DRM_GetObjectClientData_fake.return_val = VGC_DRM_STATUS_OK;
        VGC_DRM_CONTENT_GetStatus_fake.return_val = VGC_DRM_STATUS_OK;
        VGC_DRM_CONTENT_GetDrmParameters_fake.custom_fake = VGC_DRM_CONTENT_GetDrmParameters_Default;
        VGC_DRM_CONTENT_Free_fake.custom_fake = VGC_DRM_CONTENT_Free_Successfully;
        VGC_DRM_CONTENT_DestroyObject_fake.return_val = VGC_DRM_STATUS_OK;
    }

    void teardown()
    {
        mock().checkExpectations();
        mock().clear();
    }
};

TEST(CdmVGCDRMSessionDecrypt, get_decryption_params_ok)
{
    UNSIGNED_LONGS_EQUAL(AVCU_CDM_API_STATUS_OK, m_session.CreateDecryptionObject());

    AVCU_CDM_API_SESSION_DECRYPTION_PARAMS decryptionParams;

    UNSIGNED_LONGS_EQUAL(AVCU_CDM_API_STATUS_OK, m_session.GetDecryptionParams(&decryptionParams));

    // Parameters should match the defaults used by VGC_DRM_CONTENT_GetDrmParameters_Default()
    CHECK_EQUAL(1, decryptionParams.inPlaceSupported);
    UNSIGNED_LONGS_EQUAL(32, decryptionParams.blockSizeMin);
    UNSIGNED_LONGS_EQUAL(0xffffffff, decryptionParams.blockSizeMax);
    UNSIGNED_LONGS_EQUAL(32, decryptionParams.blockSizeStep);
    UNSIGNED_LONGS_EQUAL(32, decryptionParams.blockAddressAlignment);
    UNSIGNED_LONGS_EQUAL(AVCU_CDM_API_STATUS_OK, m_session.DestroyDecryptionObject());
}

TEST(CdmVGCDRMSessionDecrypt, get_decryption_params_failure)
{
    UNSIGNED_LONGS_EQUAL(AVCU_CDM_API_STATUS_OK, m_session.CreateDecryptionObject());

    UNSIGNED_LONGS_EQUAL(AVCU_CDM_API_STATUS_ERROR, m_session.GetDecryptionParams(NULL));
    UNSIGNED_LONGS_EQUAL(AVCU_CDM_API_STATUS_OK, m_session.DestroyDecryptionObject());
}

TEST(CdmVGCDRMSessionDecrypt, test_decryption_with_invalid_params_fails)
{
    UNSIGNED_LONGS_EQUAL(AVCU_CDM_API_STATUS_OK, m_session.CreateDecryptionObject());

    uint32_t sectionInfoFlag = 0xdeadbeef;
    uint8_t buffer[1024];
    const uint8_t keyId[] = { 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28, 30, 32 };
    uint8_t iv[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 };

    // Invalid buffer pointer
    LONGS_EQUAL(AVCU_CDM_API_STATUS_ERROR, m_session.Decrypt(sectionInfoFlag, NULL, sizeof(buffer), keyId, sizeof(keyId), iv));
    CHECK_EQUAL(0, VGC_DRM_CONTENT_ProcessChunk_fake.call_count);

    // Invalid bufferLen
    LONGS_EQUAL(AVCU_CDM_API_STATUS_ERROR, m_session.Decrypt(sectionInfoFlag, buffer, 0, keyId, sizeof(keyId), iv));
    CHECK_EQUAL(0, VGC_DRM_CONTENT_ProcessChunk_fake.call_count);

    // Invalid keyId
    LONGS_EQUAL(AVCU_CDM_API_STATUS_ERROR, m_session.Decrypt(sectionInfoFlag, buffer, sizeof(buffer), NULL, sizeof(keyId), iv));
    CHECK_EQUAL(0, VGC_DRM_CONTENT_ProcessChunk_fake.call_count);

    // Invalid keyIdLen
    LONGS_EQUAL(AVCU_CDM_API_STATUS_ERROR, m_session.Decrypt(sectionInfoFlag, buffer, sizeof(buffer), keyId, 0, iv));
    CHECK_EQUAL(0, VGC_DRM_CONTENT_ProcessChunk_fake.call_count);

    // Invalid iv
    LONGS_EQUAL(AVCU_CDM_API_STATUS_ERROR, m_session.Decrypt(sectionInfoFlag, buffer, sizeof(buffer), keyId, sizeof(keyId), NULL));
    CHECK_EQUAL(0, VGC_DRM_CONTENT_ProcessChunk_fake.call_count);

    UNSIGNED_LONGS_EQUAL(AVCU_CDM_API_STATUS_OK, m_session.DestroyDecryptionObject());
}

TEST(CdmVGCDRMSessionDecrypt, test_successful_decryption)
{
    VGC_DRM_CONTENT_ProcessChunk_fake.custom_fake = VGC_DRM_CONTENT_ProcessChunk_Successfully;

    UNSIGNED_LONGS_EQUAL(AVCU_CDM_API_STATUS_OK, m_session.CreateDecryptionObject());

    uint32_t sectionInfoFlag = ABR_FIRST_ENCRYPTED_SECTION;
    uint8_t buffer[1024];
    const uint8_t keyId[] = { 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28, 30, 32 };
    uint8_t iv[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 };

    mock().expectOneCall("VGC_DRM_CONTENT_SetChunksProperties")
          .withParameter("chunk_flags", VGC_DRM_CONTENT_CHUNK_FLAG_FIRST)
          .withParameter("valid_mask", VGC_DRM_CONTENT_VALID_CHUNK_PARAMS_FLAGS)
          .withParameter("src_device_instance", 0u)
          .withParameter("dest_device_instance", 0u);

    // These are the parameters that we expect to be passed to VGC_DRM_CONTENT_SetLicenseInfoByType
    const uint32_t expectedLengthList[] = { 16 };
    const uint8_t *expectedInfoList[] = { keyId };

    mock().expectOneCall("VGC_DRM_CONTENT_SetLicenseInfoByType")
          .withParameter("info_type", VGC_DRM_CONTENT_LIC_INFO_TYPE_PSSH_KEYID)
          .withMemoryBufferParameter("info_body_list", (const unsigned char *) expectedInfoList, sizeof(expectedInfoList))
          .withMemoryBufferParameter("length_list", (const unsigned char *) expectedLengthList, sizeof(expectedLengthList))
          .withParameter("num_list_items", 1);

    LONGS_EQUAL(AVCU_CDM_API_STATUS_OK, m_session.Decrypt(sectionInfoFlag,
                                                          buffer,
                                                          sizeof(buffer),
                                                          keyId,
                                                          sizeof(keyId),
                                                          iv));

    CHECK_EQUAL(1, VGC_DRM_CONTENT_ProcessChunk_fake.call_count);

    // This matches default_next_iv in vgc_drm_content.fff.c as used by
    // VGC_DRM_CONTENT_ProcessChunkSuccessfully
    uint8_t expected_next_iv[] = { 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0 };

    // Verify that iv is now set to the correct value.
    MEMCMP_EQUAL(expected_next_iv, iv, sizeof(expected_next_iv));

    mock().checkExpectations();

    UNSIGNED_LONGS_EQUAL(AVCU_CDM_API_STATUS_OK, m_session.DestroyDecryptionObject());
}

TEST(CdmVGCDRMSessionDecrypt, test_content_operation_failure)
{
    VGC_DRM_CONTENT_ProcessChunk_fake.custom_fake = VGC_DRM_CONTENT_ProcessChunk_OpStatusFailed;

    UNSIGNED_LONGS_EQUAL(AVCU_CDM_API_STATUS_OK, m_session.CreateDecryptionObject());

    uint32_t sectionInfoFlag = ABR_FIRST_ENCRYPTED_SECTION;
    uint8_t buffer[1024];
    const uint8_t keyId[] = { 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28, 30, 32 };
    uint8_t iv[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 };

    mock("decrypter").expectOneCall("GetCdmInstance").ignoreOtherParameters();

    mock().expectOneCall("VGC_DRM_CONTENT_SetChunksProperties")
          .withParameter("chunk_flags", VGC_DRM_CONTENT_CHUNK_FLAG_FIRST)
          .withParameter("valid_mask", VGC_DRM_CONTENT_VALID_CHUNK_PARAMS_FLAGS)
          .withParameter("src_device_instance", 0u)
          .withParameter("dest_device_instance", 0u);

    // These are the parameters that we expect to be passed to VGC_DRM_CONTENT_SetLicenseInfoByType
    const uint8_t *expectedInfoList[] = { keyId };
    const uint32_t expectedLengthList[] = { 16 };

    mock().expectOneCall("VGC_DRM_CONTENT_SetLicenseInfoByType")
          .withParameter("info_type", VGC_DRM_CONTENT_LIC_INFO_TYPE_PSSH_KEYID)
          .withMemoryBufferParameter("info_body_list", (const unsigned char *) expectedInfoList, sizeof(expectedInfoList))
          .withMemoryBufferParameter("length_list", (const unsigned char *) expectedLengthList, sizeof(expectedLengthList))
          .withParameter("num_list_items", 1);

    LONGS_EQUAL(AVCU_CDM_API_STATUS_ERROR, m_session.Decrypt(sectionInfoFlag,
                                                             buffer,
                                                             sizeof(buffer),
                                                             keyId,
                                                             sizeof(keyId),
                                                             iv));


    CHECK_EQUAL(1, VGC_DRM_CONTENT_ProcessChunk_fake.call_count);

    UNSIGNED_LONGS_EQUAL(AVCU_CDM_API_STATUS_OK, m_session.DestroyDecryptionObject());;
}


TEST_GROUP(EncodeSessionDescriptorList)
{
    CDMCPP::CdmVGCDRMSession m_session;

    void setup()
    {

    }

    void teardown()
    {
        mock().clear();
    }
};

TEST(EncodeSessionDescriptorList, test_success)
{
    uint8_t asset_id[] = { '1', 0 };
    uint8_t token_id[] = { '1', '2', '3', '4', '5', '6', '7', '8', 0 };

    uint8_t descriptor_list[128];
    uint32_t descriptor_list_length = 0;

    CHECK_TRUE(SYSTEM_STATUS_IS_OK(m_session.EncodeSessionDescriptorList(descriptor_list,
                                                                         sizeof(descriptor_list),
                                                                         asset_id,
                                                                         sizeof(asset_id),
                                                                         token_id,
                                                                         sizeof(token_id),
                                                                         &descriptor_list_length)));

    uint8_t expected_descriptor_list[] = { 0x14, 0x05, 0x01, 0x01, 0x03, 0x02, 0x01,
                                           0x2e, 0x01, 0x03,
                                           0x19, 0x03, 0x31, 0x00, 0x00,
                                           0x32, 0x09, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x00,
                                           0x18, 0x02, 0x02, 0x00 };

    CHECK_EQUAL(sizeof(expected_descriptor_list), descriptor_list_length);
    MEMCMP_EQUAL(expected_descriptor_list, descriptor_list, sizeof(expected_descriptor_list));
}

TEST(EncodeSessionDescriptorList, test_failure_buffer_too_small)
{
    uint8_t asset_id[] = { '1', 0 };
    uint8_t token_id[] = { '1', '2', '3', '4', '5', '6', '7', '8', 0 };

    uint8_t descriptor_list[2];
    uint32_t descriptor_list_length = 0;

    CHECK_FALSE(SYSTEM_STATUS_IS_OK(m_session.EncodeSessionDescriptorList(descriptor_list,
                                                                          sizeof(descriptor_list),
                                                                          asset_id,
                                                                          sizeof(asset_id),
                                                                          token_id,
                                                                          sizeof(token_id),
                                                                          &descriptor_list_length)));
}

TEST(EncodeSessionDescriptorList, test_failure_invalid_params)
{
    uint8_t asset_id[] = { '1', 0 };
    uint8_t token_id[] = { '1', '2', '3', '4', '5', '6', '7', '8', 0 };

    uint8_t descriptor_list[2];
    uint32_t descriptor_list_length = 0;

    CHECK_FALSE(SYSTEM_STATUS_IS_OK(m_session.EncodeSessionDescriptorList(NULL,
                                                                          sizeof(descriptor_list),
                                                                          asset_id,
                                                                          sizeof(asset_id),
                                                                          token_id,
                                                                          sizeof(token_id),
                                                                          &descriptor_list_length)));

    CHECK_FALSE(SYSTEM_STATUS_IS_OK(m_session.EncodeSessionDescriptorList(descriptor_list,
                                                                          sizeof(descriptor_list),
                                                                          NULL,
                                                                          sizeof(asset_id),
                                                                          token_id,
                                                                          sizeof(token_id),
                                                                          &descriptor_list_length)));

    CHECK_FALSE(SYSTEM_STATUS_IS_OK(m_session.EncodeSessionDescriptorList(descriptor_list,
                                                                          sizeof(descriptor_list),
                                                                          asset_id,
                                                                          sizeof(asset_id),
                                                                          NULL,
                                                                          sizeof(token_id),
                                                                          &descriptor_list_length)));

    CHECK_FALSE(SYSTEM_STATUS_IS_OK(m_session.EncodeSessionDescriptorList(descriptor_list,
                                                                          sizeof(descriptor_list),
                                                                          asset_id,
                                                                          sizeof(asset_id),
                                                                          token_id,
                                                                          sizeof(token_id),
                                                                          NULL)));
}

TEST_GROUP(CdmVGCDRMSessionVgcDrmStatusTranslation)
{
    CDMCPP::CdmVGCDRMSession m_session;

    void setup()
    {
        FFF_RESET;
    }

    void teardown()
    {
        mock().checkExpectations();
        mock().clear();
    }
};

TEST(CdmVGCDRMSessionVgcDrmStatusTranslation, test_translations)
{
    CHECK_EQUAL(SYSTEM_EXCEPTION_TYPE_HARDWARE_FAILURE, m_session.vgcDrmOpStatusToSysException(VGC_DRM_CONTENT_OPERATION_STATUS_FAILED));
    CHECK_EQUAL(SYSTEM_EXCEPTION_TYPE_HARDWARE_FAILURE, m_session.vgcDrmOpStatusToSysException(VGC_DRM_CONTENT_OPERATION_STATUS_DEVICE_ERROR));
    CHECK_EQUAL(SYSTEM_EXCEPTION_TYPE_HARDWARE_FAILURE, m_session.vgcDrmOpStatusToSysException(VGC_DRM_CONTENT_OPERATION_STATUS_DEVICE_ERROR_NEW_INFO));
    CHECK_EQUAL(SYSTEM_EXCEPTION_TYPE_HARDWARE_FAILURE, m_session.vgcDrmOpStatusToSysException(VGC_DRM_CONTENT_OPERATION_STATUS_FAILED_NEW_INFO));

    CHECK_EQUAL(SYSTEM_EXCEPTION_TYPE_LICENSE_SERVICE_UNAVAILABLE, m_session.vgcDrmOpStatusToSysException(VGC_DRM_CONTENT_OPERATION_STATUS_AUTH_ERROR));
    CHECK_EQUAL(SYSTEM_EXCEPTION_TYPE_LICENSE_SERVICE_UNAVAILABLE, m_session.vgcDrmOpStatusToSysException(VGC_DRM_CONTENT_OPERATION_STATUS_AUTH_ERROR_NEW_INFO));
}
