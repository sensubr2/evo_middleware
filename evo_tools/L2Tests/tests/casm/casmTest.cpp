/*
 * Copyright (c) Synamedia Limited 2026
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * casm L2 component test implementation.
 * MultiMock, fixture, linker stubs, and test cases for the casm component.
 * Functions under test: CA_Initialise, CASM_TimeAvailable (init.c).
 */

#include "casmTest.h"
#include <cstring>
#include <stdarg.h>
#include "n3t009.h"
#include "casm_ev.h"

using namespace testing;

/* ============================================================ */
/* MultiMock implementation                                      */
/* ============================================================ */

CasmMultiMock::CasmMultiMock()
    : Core_4_0CommonMock(), ucos_wrapCommonMock() {}

CasmMultiMock::~CasmMultiMock() {}

/* ============================================================ */
/* Fixture implementation                                        */
/* ============================================================ */

Core_4_0CommonMock& CasmComponentTest::GetCoreMock()
{
    return GetInstance<CasmMultiMock>();
}

ucos_wrapCommonMock& CasmComponentTest::GetOSMock()
{
    return GetInstance<CasmMultiMock>();
}

void CasmComponentTest::SetUp()
{
    /* Default OS semaphore expectations so ENTER_PROTECTED_* macros work */
    EXPECT_CALL(GetOSMock(), OSSemCreate(_))
        .Times(AnyNumber())
        .WillRepeatedly(Return(nullptr));
    EXPECT_CALL(GetOSMock(), OSSemPend(_, _, _))
        .Times(AnyNumber())
        .WillRepeatedly(DoAll(SetArgPointee<2>((UBYTE)0)));
    EXPECT_CALL(GetOSMock(), OSSemPost(_))
        .Times(AnyNumber())
        .WillRepeatedly(Return((OS_STATUS)0));
}

void CasmComponentTest::TearDown()
{
}

/* ============================================================ */
/* Test cases                                                    */
/* ============================================================ */

/**
 * @Test Case Number: 1
 * @brief: CA_Initialise with CA_WRAPPER_V_1_0 creates the CA semaphore,
 *         starts the CASM task, and returns NOT_OK when verifier init fails.
 * @details: When core_version equals CA_WRAPPER_V_1_0, CA_Initialise creates
 *           the service descrambling semaphore via OSSemCreate and creates the
 *           CASM interface task via CreateCasmTask (which calls OSAddTask).
 *           Because X_InitVerifier is stubbed to return STATUS_FAIL, ca_version
 *           is set to 0 and the function returns NOT_OK.
 * @param[in]    : core_version = CA_WRAPPER_V_1_0, ca_version initialised to 0xFFFFFFFF
 * @return       : NOT_OK; ca_version set to 0
 **/
TEST_F(CasmComponentTest,
       CA_Initialise_ValidVersionVerifierInitFailsTestNegative)
{
    ULONG ca_version = 0xFFFFFFFFUL;

    /* OSSemCreate must be called once to create the CA semaphore */
    EXPECT_CALL(GetOSMock(), OSSemCreate(1))
        .Times(1)
        .WillOnce(Return(nullptr));

    /* CreateCasmTask calls OSAddTask once to start the CASM interface task */
    EXPECT_CALL(GetOSMock(), OSAddTask(_, _, _, _))
        .Times(1)
        .WillOnce(Return(OS_NO_ERR));

    int result = CA_Initialise(CA_WRAPPER_V_1_0, &ca_version);

    /* X_InitVerifier stub returns STATUS_FAIL so ca_version is set to 0 */
    EXPECT_EQ(result, (int)NOT_OK);
    EXPECT_EQ(ca_version, (ULONG)0);
}

/**
 * @Test Case Number: 2
 * @brief: CA_Initialise with an invalid core version skips initialisation
 *         and returns NOT_OK with ca_version unchanged.
 * @details: When core_version does not equal CA_WRAPPER_V_1_0, the entire
 *           initialisation block is skipped.  No semaphore is created and no
 *           CASM task is started.  The function returns NOT_OK and ca_version
 *           is left at its original value.
 * @param[in]    : core_version = 0 (invalid), ca_version initialised to 0xFFFFFFFF
 * @return       : NOT_OK; ca_version unchanged
 **/
TEST_F(CasmComponentTest,
       CA_Initialise_InvalidCoreVersionTestNegative)
{
    ULONG ca_version = 0xFFFFFFFFUL;

    int result = CA_Initialise(0, &ca_version);

    EXPECT_EQ(result, (int)NOT_OK);
    EXPECT_EQ(ca_version, (ULONG)0xFFFFFFFFUL);
}

/**
 * @Test Case Number: 3
 * @brief: CASM_TimeAvailable posts the TDT-available event to the CASM queue.
 * @details: CASM_TimeAvailable ignores the nds_time argument and calls
 *           OSQEasyPost exactly once to post CA_EV_TDT_AVAILABLE to the
 *           CASM_EV_QUEUE.  OSGetTaskID is called once to supply the source
 *           task identifier passed to OSQEasyPost.
 * @param[in]    : valid NDS_TIME pointer (contents are ignored by the function)
 * @return       : void; OSQEasyPost called once with CA_EV_TDT_AVAILABLE
 **/
TEST_F(CasmComponentTest,
       CASM_TimeAvailable_PostsEventToQueueTestPositive)
{
    NDS_TIME nds_time;
    memset(&nds_time, 0, sizeof(nds_time));

    /* OSGetTaskID is called once to obtain the source task ID for the post */
    EXPECT_CALL(GetCoreMock(), OSGetTaskID())
        .Times(1)
        .WillOnce(Return((UBYTE)1));

    /* OSQEasyPost must be called once to post the TDT available event */
    EXPECT_CALL(GetCoreMock(),
                OSQEasyPost(NULL, 0, _, (UBYTE)1, (UBYTE)CASM_TASK, (ULONG)CA_EV_TDT_AVAILABLE))
        .Times(1)
        .WillOnce(Return(OS_NO_ERR));

    CASM_TimeAvailable(&nds_time);
}

/* ============================================================ */
/* Linker-resolution stubs                                       */
/*                                                               */
/* These stubs were rechecked against the casm src.mk inputs and */
/* current shared mocks. They are kept only for unresolved       */
/* external dependencies (verifier/NVRAM/OS/network glue).       */
/* All component-internal functions are compiled from src.mk —   */
/* do NOT stub them here.                                        */
/* ============================================================ */

extern "C" {

/* ---- Verifier API callbacks (external binary, not compiled) ---- */
NDS_STATUS FingerprintCanceled(REASON reason)
{
    (void)reason;
    return STATUS_OK;
}

NDS_STATUS GetFingerprintDelay(NDS_BYTE algorithm_id, NDS_USHORT *delay)
{
    (void)algorithm_id;
    if (delay != NULL)
    {
        *delay = 0;
    }
    return STATUS_OK;
}

/* ---- Verifier API card functions (external binary) ---- */
NDS_STATUS CaApi_IssueSmartCardCommand(void *data_to_card,
                                        int data_to_card_length,
                                        void *data_from_card,
                                        int *data_from_card_length,
                                        unsigned char data_direction,
                                        int timeout)
{
    (void)data_to_card;
    (void)data_to_card_length;
    (void)data_from_card;
    (void)data_from_card_length;
    (void)data_direction;
    (void)timeout;
    return STATUS_FAIL;
}

NDS_STATUS CaApi_CaCardStatus(NDS_BYTE *card_status)
{
    (void)card_status;
    return STATUS_FAIL;
}

/* ---- Verifier initialization stubs ---- */
NDS_STATUS CaApi_Init(void)
{
    return STATUS_FAIL;
}

NDS_STATUS CaApi_Shut(void)
{
    return STATUS_FAIL;
}

/* ---- HDI stubs for NVRAM access (used by mem.c) ---- */
NDS_STATUS NDS_NvramRead(NDS_ULONG addr, NDS_BYTE *data, NDS_USHORT len)
{
    (void)addr;
    (void)data;
    (void)len;
    return STATUS_FAIL;
}

NDS_STATUS NDS_NvramWrite(NDS_ULONG addr, NDS_BYTE *data, NDS_USHORT len)
{
    (void)addr;
    (void)data;
    (void)len;
    return STATUS_FAIL;
}

/* ---- Verifier API PIN / hash stubs (external binary) ---- */
NDS_STATUS CaApi_GetNumPinTriesLeft(NDS_BYTE *num_pin)
{
    (void)num_pin;
    return STATUS_FAIL;
}

NDS_STATUS CalculateSHAHash(NDS_BYTE *data, NDS_ULONG data_len,
                             NDS_BYTE *result, ALGORITHM_ID algorithm_type)
{
    (void)data;
    (void)data_len;
    (void)result;
    (void)algorithm_type;
    return STATUS_FAIL;
}

/* ---- Remaining CaApi_* stubs (CA verifier API, external binary) ---- */
NDS_STATUS CaApi_CancelMessage(unsigned long message_handle)
{
    (void)message_handle;
    return STATUS_FAIL;
}

NDS_STATUS CaApi_CancelPurchase(unsigned char *card_id,
                                 unsigned char *ippv_record_handle_descriptor)
{
    (void)card_id;
    (void)ippv_record_handle_descriptor;
    return STATUS_FAIL;
}

NDS_STATUS CaApi_CardChaining(void)
{
    return STATUS_FAIL;
}

NDS_STATUS CaApi_DeleteEmail(unsigned short email_id)
{
    (void)email_id;
    return STATUS_FAIL;
}

NDS_STATUS CaApi_DoCallback(unsigned long request_tag, unsigned char callback_type,
                             int data_length, void *data)
{
    (void)request_tag;
    (void)callback_type;
    (void)data_length;
    (void)data;
    return STATUS_FAIL;
}

NDS_STATUS CaApi_EnumerateCaEventStatus(unsigned char *app_id, int *num_events)
{
    (void)app_id;
    (void)num_events;
    return STATUS_FAIL;
}

NDS_STATUS CaApi_GetCaApiVersion(unsigned short *ca_api_version)
{
    (void)ca_api_version;
    return STATUS_FAIL;
}

NDS_STATUS CaApi_GetCaDiagData(unsigned char *diag_data, unsigned short *card_sw_version)
{
    (void)diag_data;
    (void)card_sw_version;
    return STATUS_FAIL;
}

NDS_STATUS CaApi_GetCaEventPayloadLength(unsigned long event_id, unsigned long payload_handle,
                                          int *data_length)
{
    (void)event_id;
    (void)payload_handle;
    (void)data_length;
    return STATUS_FAIL;
}

NDS_STATUS CaApi_GetCaEventPayload(unsigned long event_id, unsigned long payload_handle,
                                    int buf_size, int *data_length, unsigned char *data_buffer)
{
    (void)event_id;
    (void)payload_handle;
    (void)buf_size;
    (void)data_length;
    (void)data_buffer;
    return STATUS_FAIL;
}

NDS_STATUS CaApi_GetCurrentLanguage(unsigned char *ca_ird_language)
{
    (void)ca_ird_language;
    return STATUS_FAIL;
}

NDS_STATUS CaApi_GetEmailProperties(unsigned long request_handle, int message_index,
                                     char *email_record_size, char *email_record)
{
    (void)request_handle;
    (void)message_index;
    (void)email_record_size;
    (void)email_record;
    return STATUS_FAIL;
}

NDS_STATUS CaApi_GetEmailText(unsigned long request_handle, unsigned long master_pin,
                               unsigned short email_id, unsigned long text_offset,
                               unsigned long text_length, void *email_text)
{
    (void)request_handle;
    (void)master_pin;
    (void)email_id;
    (void)text_offset;
    (void)text_length;
    (void)email_text;
    return STATUS_FAIL;
}

NDS_STATUS CaApi_GetLimitProperties(int limit_block, unsigned char requested_limit_id,
                                     unsigned char *limit)
{
    (void)limit_block;
    (void)requested_limit_id;
    (void)limit;
    return STATUS_FAIL;
}

NDS_STATUS CaApi_GetLimitValue(unsigned char user_id, unsigned char *user_pin,
                                unsigned char *master_pin, unsigned char limit_id,
                                unsigned char value_len, void *limit_value)
{
    (void)user_id;
    (void)user_pin;
    (void)master_pin;
    (void)limit_id;
    (void)value_len;
    (void)limit_value;
    return STATUS_FAIL;
}

NDS_STATUS CaApi_GetLockStatus(unsigned char *lock_mode, unsigned char *pin_status)
{
    (void)lock_mode;
    (void)pin_status;
    return STATUS_FAIL;
}

NDS_STATUS CaApi_GetNumEmailMsg(int request_type, unsigned char *num_unread_email,
                                 unsigned char *total_num_emails, unsigned long request_handle)
{
    (void)request_type;
    (void)num_unread_email;
    (void)total_num_emails;
    (void)request_handle;
    return STATUS_FAIL;
}

NDS_STATUS CaApi_GetPurchaseHistory(unsigned char *app_id,
                                     unsigned char *history_request_desc_list,
                                     unsigned long history_request_desc_list_len,
                                     unsigned long *get_history_handle)
{
    (void)app_id;
    (void)history_request_desc_list;
    (void)history_request_desc_list_len;
    (void)get_history_handle;
    return STATUS_FAIL;
}

NDS_STATUS CaApi_GetPurchaseHistoryData(unsigned char *app_id,
                                         unsigned long get_history_handle,
                                         unsigned char *purchase_history_buffer,
                                         unsigned long *purchase_history_buffer_size)
{
    (void)app_id;
    (void)get_history_handle;
    (void)purchase_history_buffer;
    (void)purchase_history_buffer_size;
    return STATUS_FAIL;
}

NDS_STATUS CaApi_GetUserLimitConfig(int *num_users, int *num_limits,
                                     int *limit_properties_desc_len)
{
    (void)num_users;
    (void)num_limits;
    (void)limit_properties_desc_len;
    return STATUS_FAIL;
}

NDS_STATUS CaApi_LockEmailDB(int action, unsigned long lock_parameter,
                              unsigned long *request_handle)
{
    (void)action;
    (void)lock_parameter;
    (void)request_handle;
    return STATUS_FAIL;
}

NDS_STATUS CaApi_MarkEmailAsRead(unsigned short email_id)
{
    (void)email_id;
    return STATUS_FAIL;
}

NDS_STATUS CaApi_PurchaseAction(unsigned char *app_id, unsigned char *data_source,
                                 unsigned char *service, unsigned char *stream_reference,
                                 unsigned char *purchase_info, unsigned char *fecm_key,
                                 unsigned char *fecm, unsigned char *auxiliary_data)
{
    (void)app_id;
    (void)data_source;
    (void)service;
    (void)stream_reference;
    (void)purchase_info;
    (void)fecm_key;
    (void)fecm;
    (void)auxiliary_data;
    return STATUS_FAIL;
}

NDS_STATUS CaApi_ReadCardSlot(int slot_number, unsigned char slot_type, unsigned char *slot)
{
    (void)slot_number;
    (void)slot_type;
    (void)slot;
    return STATUS_FAIL;
}

NDS_STATUS CaApi_ReadRegionBytes(unsigned char action, int region_block,
                                  int *number_of_region_blocks, int *region_block_length,
                                  unsigned char *region_data)
{
    (void)action;
    (void)region_block;
    (void)number_of_region_blocks;
    (void)region_block_length;
    (void)region_data;
    return STATUS_FAIL;
}

NDS_STATUS CaApi_SetCurrentLanguage(unsigned char ca_ird_language)
{
    (void)ca_ird_language;
    return STATUS_FAIL;
}

NDS_STATUS CaApi_SetCurrentUser(unsigned char user_id, unsigned char *user_pin)
{
    (void)user_id;
    (void)user_pin;
    return STATUS_FAIL;
}

NDS_STATUS CaApi_SetCustomerId(int customer_id)
{
    (void)customer_id;
    return STATUS_FAIL;
}

NDS_STATUS CaApi_SetLimitValue(unsigned char user_id, unsigned char *master_pin,
                                unsigned char limit_id, unsigned char value_len,
                                void *limit_value)
{
    (void)user_id;
    (void)master_pin;
    (void)limit_id;
    (void)value_len;
    (void)limit_value;
    return STATUS_FAIL;
}

NDS_STATUS CaApi_SetLockMode(unsigned char *master_pin, unsigned char lock_mode)
{
    (void)master_pin;
    (void)lock_mode;
    return STATUS_FAIL;
}

NDS_STATUS CaApi_SetSafetyPreferences(unsigned short flags, unsigned char num_pins,
                                       unsigned short freeze_time)
{
    (void)flags;
    (void)num_pins;
    (void)freeze_time;
    return STATUS_FAIL;
}

NDS_STATUS CaApi_SetTemporaryUnlock(unsigned char *master_pin, unsigned char temp_unlock)
{
    (void)master_pin;
    (void)temp_unlock;
    return STATUS_FAIL;
}

NDS_STATUS CaApi_SetUserPin(unsigned char user_id, unsigned char *old_pin,
                             unsigned char *master_pin, unsigned char *new_pin)
{
    (void)user_id;
    (void)old_pin;
    (void)master_pin;
    (void)new_pin;
    return STATUS_FAIL;
}

NDS_STATUS CaApi_UnlockEmailDB(unsigned long request_handle)
{
    (void)request_handle;
    return STATUS_FAIL;
}

/* ---- CORE_* stubs declared in ca_core.h ---- */
void CORE_CaStartDecoding(TAG connection, USHORT elementary_pid)
{
    (void)connection;
    (void)elementary_pid;
}

void CORE_CaStopDecoding(TAG connection, USHORT elementary_pid)
{
    (void)connection;
    (void)elementary_pid;
}

UBYTE *CORE_LockSISubTable(HANDLE subtable_tag)
{
    (void)subtable_tag;
    return NULL;
}

void CORE_UnlockSISubTable(HANDLE subtable_tag)
{
    (void)subtable_tag;
}

UBYTE *CORE_NextSISubTableSection(HANDLE subtable_tag)
{
    (void)subtable_tag;
    return NULL;
}

void CORE_DisableSISubTable(HANDLE handle)
{
    (void)handle;
}

HANDLE CORE_EnableSISubTable(TAG connection, USHORT PID, const SUB_TABLE_ID *sub_table_id,
                              void (*FnSTAvailable)(HANDLE context))
{
    (void)connection;
    (void)PID;
    (void)sub_table_id;
    (void)FnSTAvailable;
    return 0;
}

USHORT CORE_GetNdsPdtPid(void)
{
    return 0;
}

int CORE_DownloadSoftware(const DOWNLOAD *download)
{
    (void)download;
    return -1;
}

int CORE_SwitchSoftware(ULONG software_version)
{
    (void)software_version;
    return -1;
}

int CORE_GetCurrentTime(struct tm *ansi_time)
{
    (void)ansi_time;
    return -1;
}

int CORE_GetLocalTime(struct tm *ansi_time)
{
    (void)ansi_time;
    return -1;
}

int CORE_GetCurrentTimeSince1970(ULONG *p_current_time)
{
    (void)p_current_time;
    return -1;
}

UBYTE *CORE_GetWpFlashAddr(TABLE_CODE flash_code)
{
    (void)flash_code;
    return NULL;
}

void CORE_SetCciData(ULONG x_connection, UBYTE cci_byte)
{
    (void)x_connection;
    (void)cci_byte;
}

void CORE_InitialiseAntiTaping(void)
{
}

void CORE_ConfigureMacrovisionV6(UBYTE length, UBYTE *data)
{
    (void)length;
    (void)data;
}

void CORE_ConfigureMacrovisionV7(UBYTE length, UBYTE *data)
{
    (void)length;
    (void)data;
}

HDI_STATUS CORE_SetMacrovisionAntiTaping(TAG xconnection, BOOLEAN taping_prevented)
{
    (void)xconnection;
    (void)taping_prevented;
    return 0;
}

void CORE_SetMaxEcmComponentsToSvm(int max_components)
{
    (void)max_components;
}

USHORT CORE_GetReportBackDiagStatus(USHORT prev_status, RETURNPATH_OP_TYPE rp_op_type,
                                     CBS_STATUS rp_op_status)
{
    (void)prev_status;
    (void)rp_op_type;
    (void)rp_op_status;
    return 0;
}

ETH_STATUS CORE_GetEthernetInterfaceStatus(void)
{
    return ETH_NOT_CONNECTED;
}

USHORT CORE_EthernetDisconnect(void)
{
    return 0;
}

USHORT CORE_EthernetConnect(BYTE *username, BYTE *password, UBYTE *phone_no,
                             USHORT *modem_link_status)
{
    (void)username;
    (void)password;
    (void)phone_no;
    (void)modem_link_status;
    return 0;
}

void CORE_HandleDataToIrd(UBYTE *buffer, LONG length)
{
    (void)buffer;
    (void)length;
}

ULONG CORE_GetDefaultDecXconn(void)
{
    return 0;
}

ULONG CORE_GetGlobalSIConnection(void)
{
    return 0;
}

void CORE_PurchaseDataBundle(USHORT event_id, USHORT service_id,
                              USHORT transport_stream_id, USHORT original_network_id,
                              UBYTE *purchase_bundle, TAG xconnection)
{
    (void)event_id;
    (void)service_id;
    (void)transport_stream_id;
    (void)original_network_id;
    (void)purchase_bundle;
    (void)xconnection;
}

/* ---- CORE_* stubs from headers outside test include chain ---- */
int CORE_PostApplicationEventEx(ULONG event, void *payload, int payload_length,
                                 UBYTE queue_priority)
{
    (void)event;
    (void)payload;
    (void)payload_length;
    (void)queue_priority;
    return 0;
}

void CORE_GetIrdCaNumber(ULONG *ca_number)
{
    (void)ca_number;
}

int CORE_ReadNvram(int nvram_area_type, ULONG addr, ULONG data_length, void *data_addr)
{
    (void)nvram_area_type;
    (void)addr;
    (void)data_length;
    (void)data_addr;
    return 1;
}

int CORE_WriteNvram(int nvram_area_type, ULONG addr, ULONG data_length, void *data_addr)
{
    (void)nvram_area_type;
    (void)addr;
    (void)data_length;
    (void)data_addr;
    return 1;
}

int CORE_RequestNvram(int nvram_area_type, ULONG number_bytes)
{
    (void)nvram_area_type;
    (void)number_bytes;
    return 1;
}

/* ---- ucos OS queue stubs (declared in ucos.h) ---- */
void OSFreeMsgBuffer(OSMsg *msg)
{
    (void)msg;
}

OS_EVENT *OSQCreate(void **start, UBYTE size)
{
    (void)start;
    (void)size;
    return NULL;
}

void *OSQPend(OS_EVENT *pevent, USHORT timeout, UBYTE *err)
{
    (void)pevent;
    (void)timeout;
    (void)err;
    return NULL;
}

OS_STATUS OSSyncResponse(void *payload, UBYTE payload_size, OS_EVENT *pevent,
                         UBYTE source_id, UBYTE dest_id, ULONG msg_ev, USHORT mb_count)
{
    (void)payload;
    (void)payload_size;
    (void)pevent;
    (void)source_id;
    (void)dest_id;
    (void)msg_ev;
    (void)mb_count;
    return OS_NO_ERR;
}

OS_STATUS OSQEasyPostSyncTimeout(void *payload, UBYTE payload_size, OS_EVENT *pevent,
                                  UBYTE source_id, UBYTE dest_id, ULONG msg_ev,
                                  ULONG *ret_ev, void *ret_pl, UBYTE ret_pl_sz,
                                  USHORT timeout)
{
    (void)payload;
    (void)payload_size;
    (void)pevent;
    (void)source_id;
    (void)dest_id;
    (void)msg_ev;
    (void)ret_ev;
    (void)ret_pl;
    (void)ret_pl_sz;
    (void)timeout;
    return OS_NO_ERR;
}

/* ---- n3t008.h stubs (verifier/modem interface, declared in n3t008.h) ---- */
NDS_STATUS AccessModem(NDS_BYTE modem_access, NDS_USHORT timeout)
{
    (void)modem_access;
    (void)timeout;
    return STATUS_FAIL;
}

NDS_STATUS IssueModemCommand(NDS_BYTE *command_string)
{
    (void)command_string;
    return STATUS_FAIL;
}

NDS_STATUS GetModemString(NDS_BYTE *string, NDS_USHORT length, NDS_USHORT timeout,
                           NDS_USHORT *action_len)
{
    (void)string;
    (void)length;
    (void)timeout;
    (void)action_len;
    return STATUS_FAIL;
}

NDS_STATUS PutModemString(NDS_BYTE *string, NDS_USHORT length, NDS_USHORT *actual_length)
{
    (void)string;
    (void)length;
    (void)actual_length;
    return STATUS_FAIL;
}

NDS_STATUS X_InitVerifier(NDS_USHORT ird_software_version, NDS_ULONG *ver_version)
{
    (void)ird_software_version;
    (void)ver_version;
    return STATUS_FAIL;
}

NDS_STATUS X_RunVerifier(void)
{
    return STATUS_FAIL;
}

NDS_STATUS X_NewCATDescriptor(NDS_ULONG x_connection, X_CA_DESCRIPTOR *ca_descriptor)
{
    (void)x_connection;
    (void)ca_descriptor;
    return STATUS_FAIL;
}

NDS_STATUS X_CATInvalid(NDS_ULONG x_connection)
{
    (void)x_connection;
    return STATUS_FAIL;
}

NDS_STATUS X_ServiceComponentInfo(NDS_ULONG x_connection,
                                   NDS_ULONG data_destination_handle,
                                   X_APP_ID app, X_SERVICE_REF service,
                                   NDS_ULONG stream_number, NDS_ULONG stream_type,
                                   STREAM_OPERATION operation, STREAM_ACTION action,
                                   X_ES_DESCRIPTOR *es_description)
{
    (void)x_connection;
    (void)data_destination_handle;
    (void)app;
    (void)service;
    (void)stream_number;
    (void)stream_type;
    (void)operation;
    (void)action;
    (void)es_description;
    return STATUS_FAIL;
}

NDS_STATUS X_PerformVerifierOperation(NDS_ULONG operation_id,
                                       NDS_UBYTE *operation_input_data,
                                       NDS_ULONG operation_input_data_size,
                                       NDS_UBYTE *operation_output_data,
                                       NDS_ULONG *operation_output_data_size)
{
    (void)operation_id;
    (void)operation_input_data;
    (void)operation_input_data_size;
    (void)operation_output_data;
    (void)operation_output_data_size;
    return STATUS_FAIL;
}

NDS_STATUS X_SetStandbyStatus(NDS_BYTE standby_status)
{
    (void)standby_status;
    return STATUS_FAIL;
}

/* ---- HDI modem/system stubs (from hdimodem.h / hdisys.h, not in test chain) ---- */
HDI_STATUS HDIDisableOffHookDetection(BOOLEAN disabled)
{
    (void)disabled;
    return 0;
}

HDI_STATUS HDIGetSTBProperty(ULONG property, ULONG max_length, UBYTE *data,
                              ULONG *actual_length)
{
    (void)property;
    (void)max_length;
    (void)data;
    (void)actual_length;
    return 0;
}

/* ---- Stubs from headers outside test include chain ---- */
void CasmDebugLog(ULONG severity, const char *szFilename, long nLine,
                  const char *fun_name, const char *msg, ...)
{
    (void)severity;
    (void)szFilename;
    (void)nLine;
    (void)fun_name;
    (void)msg;
}

int AMS_Event(int component_name, int mode, unsigned short info_length, void *event_info)
{
    (void)component_name;
    (void)mode;
    (void)info_length;
    (void)event_info;
    return 0;
}

STATUS APIRegisterCompXDebug(const char *comp_name, UBYTE *comp_id, UBYTE enabled,
                              ULONG default_levels, const char *version_string,
                              void *unit_test_cb)
{
    (void)comp_name;
    (void)comp_id;
    (void)enabled;
    (void)default_levels;
    (void)version_string;
    (void)unit_test_cb;
    return (STATUS)0;
}

STATUS CMIMemoryLock(MEMORY_TAG tag, void **ptr)
{
    (void)tag;
    (void)ptr;
    return (STATUS)1;
}

int CLIENT_IsNDSCasWhiteListEnabled(void)
{
    return 0;
}

int CLIENT_GetNDSCasWhiteList(USHORT *nds_cas_white_list, USHORT *size)
{
    (void)nds_cas_white_list;
    (void)size;
    return 1;
}

NDS_STATUS NDS_Authenticate(char *nonce, char *username, char *response)
{
    (void)nonce;
    (void)username;
    (void)response;
    return STATUS_FAIL;
}

NDS_STATUS ReturnPath_Notify(NDS_ULONG connection, NDS_BYTE event, NDS_ULONG descriptor)
{
    (void)connection;
    (void)event;
    (void)descriptor;
    return STATUS_FAIL;
}

/* ---- sal_* socket abstraction stubs (declared in coresock.h, in test chain) ---- */
int sal_closesocket(int sal_sock_info)
{
    (void)sal_sock_info;
    return -1;
}

int sal_socket(int family, int type, int protocol)
{
    (void)family;
    (void)type;
    (void)protocol;
    return -1;
}

int sal_connect(int sal_sock_info, SAL_PCSOCKADDR addr, int addrlen)
{
    (void)sal_sock_info;
    (void)addr;
    (void)addrlen;
    return -1;
}

int sal_send(int sal_sock_info, SAL_PFCCHAR buffer, int buflen, int flags)
{
    (void)sal_sock_info;
    (void)buffer;
    (void)buflen;
    (void)flags;
    return -1;
}

int sal_recv(int sal_sock_info, SAL_PFCHAR buffer, int buflen, int flags)
{
    (void)sal_sock_info;
    (void)buffer;
    (void)buflen;
    (void)flags;
    return -1;
}

int sal_select(int fd, SAL_PFDSET f_read, SAL_PFDSET f_write, SAL_PFDSET f_exception,
               SAL_PCTIMEVAL timeout)
{
    (void)fd;
    (void)f_read;
    (void)f_write;
    (void)f_exception;
    (void)timeout;
    return -1;
}

SAL_PFHOSTENT sal_gethostbyname(SAL_PFCHAR name)
{
    (void)name;
    return NULL;
}

void sal_fdset(int sal_sock_info, SAL_PFDSET fd)
{
    (void)sal_sock_info;
    (void)fd;
}

void sal_fdzero(SAL_PFDSET fd)
{
    (void)fd;
}

SAL_WORD sal_htons(SAL_WORD w)
{
    return w;
}

int sal_getlasterror(void)
{
    return 0;
}

/* ---- task_sync_sem global variable (extern in casmtask.c) ---- */
OS_EVENT *task_sync_sem = NULL;

} /* extern "C" */
