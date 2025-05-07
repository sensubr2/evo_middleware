/******************************************************************************
*  Copyright (c) 2005 - 2006  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*******************************************************************************
*
*  Project Name        :    Sky Mexico
*  Task/Module Name    :    FTM
*  File Name           :    ftm_int.h
*  Author              :    Franklin Suvi Jesudhas
*  Originated          :
*
*  Description         :    Frequency Translation Module Internal API
*
*******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  $Revision:   1.0  $$Author:   fjesudha  $$Date:   May 20 2014 10:50:00  $
*
******************************************************************************/

#ifndef FTM_INT_H
#define FTM_INT_H


#ifdef __cplusplus
extern "C" {
#endif


/******************************************************************************
 *                                Debug Support
 *****************************************************************************/
#include <stdio.h>
#include <stdarg.h>

#include "apixdbg.h"
#include "coredbg.h"


#ifdef ENABLE_FTM_DBG

/* Debug versions */
#ifdef FTM_VERBOSE_DEBUG               /* By default we dont want most of the debug, so let the optimiser remove it */
#define FTM_LOG_VERBOSE(text)          FTM_DBG(text)
#else
#define FTM_LOG_VERBOSE(text)
#endif
#define FTM_LOG(text)                  FTM_DBG(text)
#define FTM_LOG_STATE(msg, state)      ftm_DebugLogState(__FILE__, __LINE__, msg, state);
#define FTM_LOG_EVENT(msg, event)      ftm_DebugLogEvent(__FILE__, __LINE__, msg, event)

#else /* ENABLE_FTM_DBG */

/* Non-debug version */
#define FTM_LOG(text)
#define FTM_LOG_VERBOSE(text)
#define FTM_LOG_STATE(msg, state)
#define FTM_LOG_EVENT(msg, event)
#endif /* ENABLE_FTM_DBG */

/******************************************************************************
 *                               Constants
 *****************************************************************************/

/* The field capability in HDI4 is limiting the number of frontends and
decoders to 4, so we do here. Taken from res_mang.h in Servmon */
#define FTM_NUM_TUNERS                          (4U)

#define FTM_INVALID_TOKEN                       (0xFFFFFFFF)

#define FTM_CRC_POLY                            (0x4d)
#define FTM_CRC_WIDTH                           8
#define FTM_TOPBIT                              (1<<(FTM_CRC_WIDTH-1))

/* FCP command enums */
#define FCP_CMD_NULL                            (0x00U)
#define FCP_CMD_REGISTRATION                    (0x01U)
#define FCP_CMD_AGC                             (0x02U)
#define FCP_CMD_RESERVED1                       (0x03U)
#define FCP_CMD_RESERVED2                       (0x04U)
#define FCP_CMD_EXT_TUNING                      (0x05U)
#define FCP_CMD_HEARTBEAT                       (0x06U)
#define FCP_CMD_SOFT_RESET                      (0x07U)
#define FCP_CMD_FTM_IS_UP                       (0x08U)
#define FCP_CMD_POWER_SAVE                      (0x09U)
#define FCP_CMD_VERSION                         (0x0aU)
#define FCP_CMD_DIAGNOSTIC                      (0x0bU)
#define FCP_CMD_DIAGNOSTIC_POST                 (0x0cU)
#define FCP_CMD_ODU_QUERY                       (0x0dU)
#define FCP_CMD_LOCK                            (0x0eU)
#define FCP_CMD_UNLOCK                          (0x0fU)
#define FCP_CMD_WRITE                           (0x10U)
#define FCP_CMD_READ                            (0x11U)
#define FCP_CMD_ERASE                           (0x12U)
#define FCP_CMD_RESERVED3                       (0x13U)
#define FCP_CMD_ADDRESS_OFFER                   (0x14U)
#define FCP_CMD_I2C_WRITE                       (0x15U)
#define FCP_CMD_I2C_READ                        (0x16U)
#define FCP_CMD_ECHO                            (0x17U)
#define FCP_CMD_EXT_VERSION                     (0x18U)
#define FCP_CMD_SET_CAPS_VERSION                (0x19U)
#define FCP_ST_NACK_BAD_ADDR                    (0x32U)
#define FCP_ST_NACK_BAD_CRC                     (0x33U)
#define FCP_ST_NACK_BUSY                        (0x34U)
#define FCP_ST_RE_REGISTER                      (0x35U)
#define FCP_ST_NACK_HW_FAIL                     (0x36U)
#define FCP_ST_NACK_UNSUPPORTED                 (0x37U)
#define FCP_ST_NO_MORE_ADDR                     (0x38U)
#define FCP_ST_RESERVED1                        (0x39U)
#define FCP_ST_RESERVED2                        (0x3aU)
#define FCP_ST_NEEDS_LOCK                       (0x3bU)
#define FCP_ST_OUT_OF_RANGE_HI                  (0x3cU)  /* AGC response */
#define FCP_ST_OUT_OF_RANGE_LO                  (0x3dU)  /* AGC response */
#define FCP_ST_MULTIPACK_ABORT                  (0x3eU)  /* Diagnostics response */
#define FCP_ST_FAILURE                          (0x3fU)

/* Size of payload for network messages (including crc byte) */
#define FCP_CMD_REGISTRATION_PACKET_DATA_SIZE   (0x06U)
#define FCP_CMD_EXT_TUNING_PACKET_DATA_SIZE     (0x04U)
#define FCP_CMD_VERSION_DATA_SIZE               (0x00U)
#define FCP_CMD_SET_CAPS_VERSION_DATA_SIZE      (0x03U)
#define FCP_CMD_LOCK_DATA_SIZE                  (0x00U)
#define FCP_CMD_SOFT_RESET_SIZE                 (0x02U)
#define FCP_CMD_UNLOCK_DATA_SIZE                (0x00U)
#define FCP_CMD_ERASE_DATA_SIZE                 (0x02U)
#define FCP_CMD_WRITE_DATA_SIZE                 (0x03U) /* + Data length */

/* FTM Ucontroller Protocol (FUP) */
#define FUP_CMD_SET_BAUD_RATE                   (0x00U)
#define FUP_CMD_GET_BAUD_RATE                   (0x01U)
#define FUP_CMD_SET_RX_BIT_MASK                 (0x02U)
#define FUP_CMD_GET_RX_BIT_MASK                 (0x03U)
#define FUP_CMD_SET_OPTIONS                     (0x04U)
#define FUP_CMD_GET_OPTIONS                     (0x05U)
#define FUP_CMD_GET_VERSION                     (0x06U)
#define FUP_CMD_UCONTROLLER_RESET               (0x07U)
#define FUP_CMD_FTM_HARD_RESET                  (0x08U)
#define FUP_CMD_FIRMWARE_UPDATE                 (0x09U)
#define FUP_CMD_FIRMWARE_ERASE                  (0x0AU)

#define FUP_ST_BAD_PACKET_RECVD                 (0x81U)
#define FUP_ST_BAD_PACKET_SENT                  (0x82U)
#define FUP_ST_INVALID_MSG                      (0x83U)
#define FUP_ST_PROGRAMMING_ERROR                (0x84U)
#define FUP_ST_PROGRAMMING_BAD_CRC              (0x85U)
#define FUP_ST_PROGRAMMING_BAD_ADDRESS          (0x86U)
#define FUP_ST_FTM_NOT_AVAILABLE                (0x87U)
#define FUP_ST_FTM_NEVER_DETECTED               (0x88U)
#define FUP_ST_FTM_NOT_IN_POLL_LIST             (0x89U)
#define FUP_ST_UC_BUSY                          (0x8AU)

/* uController command length*/
#define FTM_UC_SETOPTIONS_LEN                   (0x03U)
#define FTM_UC_GETOPTIONS_LEN                   (0x01U)
#define FTM_UC_SETRXBITMASK_LEN                 (0x03U)
#define FTM_UC_HARDRESET_LEN                    (0x01U)
#define FTM_UC_RESET_LEN                        (0x02U)

#define FUP_UC_LOCAL_CMD_BIT                    (0x80U)
#define FUP_UC_HEADER_OFFSET                    (0U)
#define FUP_UC_HEADER_LEN                       (1U)

#define FTM_ADDR                                (0x00U)
#define FTM_BROADCAST_ADDR                      (0x0fU)

#define FTM_UC_PAYLOAD_LEN                      ((1U << 7U) - 1U)
#define FTM_UC_NETWORK_PACKET_LEN               (1U + FTM_UC_PAYLOAD_LEN)

#define FCP_PACKET_LEN                          (0x40U)

/* packet header offsets */
#define FCP_PACKET_HEADER_CMD_OFFSET            (0U)
#define FCP_PACKET_HEADER_SRC_ADDR_OFFSET       (1U)
#define FCP_PACKET_HEADER_DEST_ADDR_OFFSET      (2U)
#define FCP_PACKET_HEADER_SIZE_OFFSET           (3U)
#define FCP_PACKET_HEADER_HDR_CRC_OFFSET        (4U)

#define FCP_PACKET_HEADER_SIZE                  (5U)

#define FTM_UNCALCULATED_CRC                    (0x00U)
#define FTM_TUNER_ID_UNASSIGNED                 (0xFFU)
#define FTM_TUNER_ADDRESS_UNASSIGNED            (0x0FU)
#define FTM_TUNER_CHANNEL_FREQUENCY_UNASSIGNED  (0x00U)

/* Offset into the payload to the command byte */
#define FTM_CMD_HDI_LOCAL_COMMAND_BIT_OFFSET    (0U)
#define FTM_CMD_HDI_LOCAL_COMMAND_BIT           (0x80U)
#define FTM_CMD_HDI_LOCAL_CMD_OFFSET            (1U)
#define FTM_CMD_HDI_LOCAL_CMD_MASK              (0xFFU)
#define FTM_CMD_HDI_NETWORK_CMD_OFFSET          (1U)
#define FTM_CMD_HDI_NETWORK_CMD_MASK            (0x3FU)

/* FCP packet masks and flags */
#define FCP_MULTIPACKET_FLAG                        (0x80U)
#define FCP_RESP_FLAG                               (0x40U)
#define FCP_CMD_MASK                                (0x3fU)
#define FCP_TUNER_ADDR_MASK                         (0x0fU)
#define FCP_TUNER_ID_MASK                           (0x0fU)

/* Options masks & flags */
#define FTM_OPTIONS_LOCAL_LOOPBACK_BIT              (0x0001U)
#define FTM_OPTIONS_DISABLE_PACKET_VERIFICATION_BIT (0x0002U)
#define FTM_OPTIONS_FORWARD_BAD_PACKETS_BIT         (0x0004U)
#define FTM_OPTIONS_VALIDATE_OUTGOING_PACKETS_BIT   (0x0008U)
#define FTM_OPTIONS_FORCE_CRC_INSERTION_BIT         (0x0010U)
#define FTM_OPTIONS_INTERRUPT_TYPE_BIT              (0x0020U) /* 0 - level sensitive */
#define FTM_OPTIONS_INTERRUPT_POLARITY_BIT          (0x0040U) /* 0 - low active */
#define FTM_OPTIONS_NETWORK_ACTIVITY_BIT            (0x0080U)
#define FTM_OPTIONS_PROMISCUOUS_MODE_BIT            (0x0100U)
#define FTM_OPTIONS_SEND_RAW_MODE_BIT               (0x0200U)
#define FTM_OPTIONS_NON_POLLED_MODE_BIT             (0x0400U)

/* Version masks & flags */
#define FTM_VERSION_CHANNELS_SUPPORTED_MASK         (0x0FU)
#define FTM_VERSION_CRC_IMAGE1_BIT                  (0x01U)
#define FTM_VERSION_CRC_IMAGE2_BIT                  (0x02U)
#define FTM_VERSION_CRC_RTL_BIT                     (0x04U)

/* Soft reset masks & flags */
#define FTM_SOFT_RESET_COLD_BIT                     (0x04U)

/* Rx masks */
#define FTM_UC_RX_BIT_BROADCAST                     (0x8000U)

/* Extended Transponder Request masks & flags */
#define FCP_ETR_PORT_MASK                           (0x0FU)
#define FCP_ETR_POLARISATION_BIT                    (0x20U)
#define FCP_ETR_TONE_CONTROL_BIT                    (0x10U)

/* Number of message fdi can store. */
#define FTM_HDI_BUFFER_SIZE                         (6U)
#define FTM_MAX_MSG_SIZE                            (128U)

#define FTM_MAX_IMAGE_LENGTH_PACKET                 (FCP_PACKET_LEN -          \
                                                    (FCP_PACKET_HEADER_SIZE +  \
                                                     FCP_CMD_WRITE_DATA_SIZE))

#define FTM_MAX_OS_TIME     (ULONG)(-1)
#define FTM_DIFF_TIME(current_time, previous_time) \
                       ((current_time) > (previous_time) ? \
                        (current_time) - (previous_time) : \
                        FTM_MAX_OS_TIME - (previous_time) + (current_time) + 1U)

#define FTM_RTC_UNITS                          ((ULONG) RTC_TIMER_UNITS_MS)

#define FTM_DETECT_TIMEOUT                   (8000UL / FTM_RTC_UNITS) /* 8 second timeout */

#define FTM_EV_UCONROLLER_RESPONSE_TIME_MS     (2000UL)
#define FTM_EV_PEND_RESPONSE_TIME              (FTM_EV_UCONROLLER_RESPONSE_TIME_MS / FTM_RTC_UNITS)

/* Timeout from command ready state, to check re-register */
#define FTM_EV_READY_TIMEOUT                   (30000UL / FTM_RTC_UNITS)

#define FTM_DETECTING_WAIT_ACTIVITY_TIMEOUT    (2000UL / FTM_RTC_UNITS)

#define FTM_LOST_RECHECK_TIMEOUT               (3000UL / FTM_RTC_UNITS)

#define FTM_PRESENCE_RECHECK_TIMEOUT           (3000UL / FTM_RTC_UNITS)

#define FTM_RESET_TIMEOUT                      (30000UL / FTM_RTC_UNITS) /* 30 Second Timeout */

#define FTM_RESEND_WAIT_ACTIVITY_TIMEOUT       (1500UL / FTM_RTC_UNITS)


/******************************************************************************
 *                                Enums
 *****************************************************************************/

/* State of commands stored in their respective cache */
typedef enum ftm_cmd_state
{
    FTM_CMD_UNINITIALISED = 0UL,/* No command information stored */
    FTM_CMD_NEW,                /* New command request or error/timeout state */
    FTM_CMD_PENDING,            /* Command sent to FTM, awaiting response */
    FTM_CMD_COMPLETE            /* Successful command response received from FTM */
} FTM_CMD_STATE;

/* Mutex semaphore ids */
typedef enum ftm_mutex_id
{
    FTM_MUTEX_TUNER_DATA = 0UL,
    FTM_NUMBER_OF_MUTEX
} FTM_MUTEX_ID;

/* States for the FTM task */
typedef enum
{
    FTM_STATE_UNINITIALISED = 0UL,
    FTM_UNINITIALISED_ENTRY,
    FTM_UNINITIALISED_SET_OPTIONS,

    FTM_STATE_DETECTING,
    FTM_DETECTING_ENTRY,
    FTM_DETECTING_SET_OPTIONS,
    FTM_DETECTING_WAIT_ACTIVITY,
    FTM_DETECTING_CHECK_ACTIVITY,

    FTM_STATE_REGISTERING_TUNER,
    FTM_REGISTERING_ENTRY,
    FTM_REGISTERING_GET_VERSION,

    FTM_STATE_COMMAND,
    FTM_COMMAND_ENTRY,
    FTM_COMMAND_TUNE_RESPONSE,

    FTM_STATE_SYSTEM_WAIT,
    FTM_SYSTEM_WAIT_BUSY,

    FTM_STATE_SYSTEM_IDLE,
    FTM_SYSTEM_IDLE,

    FTM_STATE_SYSTEM_LOST,
    FTM_SYSTEM_LOST_ENTER,
    FTM_SYSTEM_LOST_WAIT_ACTIVITY,

    FTM_STATE_NOT_AVAILABLE,
    FTM_NOT_AVAILABLE_ENTRY,
    FTM_NOT_AVAILABLE_SET_OPTIONS,
    FTM_NOT_AVAILABLE_WAIT,

    FTM_STATE_TABLE_END
} FTM_STATES;

/******************************************************************************
 *                                Structures
 *****************************************************************************/

/* Data used by fdi layer. */
typedef struct {
    UBYTE response[FTM_HDI_BUFFER_SIZE][FTM_MAX_MSG_SIZE];
    UBYTE responsesize[FTM_HDI_BUFFER_SIZE];
    UBYTE lastcommandpayload[FTM_MAX_MSG_SIZE];
    OS_EVENT * ftm_queue;
    ULONG headinuse;
    ULONG head;
    ULONG tail;
    ULONG lastcommandsize;
} FTM_HDI_DATA_T;

typedef struct ftm_version_info
{
    ULONG ftm_serial_number;
    ULONG firmware_image_1;
    ULONG firmware_image_2;
    ULONG rtl_image;
    ULONG caps_version;
    USHORT model_id;
    UBYTE manufacturer_id;
    UBYTE channels_supported;
    UBYTE software_image;
    BOOLEAN crc_firmware_image_1;
    BOOLEAN crc_firmware_image_2;
    BOOLEAN crc_rtl_image;
} FTM_VERSION_INFO;

/******************************************************************************
 *                              ftm_dbg Function Prototypes
 *****************************************************************************/
extern void ftm_DebugLogState(const char *szFilename, ULONG nLine, const char *msg, FTM_STATES state);

extern void ftm_DebugLogEvent(const char *szFilename, ULONG nLine, const char *msg, FTM_EVENT_ID event);

/******************************************************************************
 *                              ftm_task Function Prototypes
 *****************************************************************************/
extern FTM_STATUS ftm_PostEvent(FTM_EVENT_ID event, void *ptr, UBYTE length);

/******************************************************************************
 *                              ftm_fdi Function Prototypes
 *****************************************************************************/
extern int fdi_open( char * file_name, int flags, OS_EVENT * ftm_queue );

extern int fdi_close( int fhandle );

extern int fdi_write( int fhandle, void * buffer, size_t size );

extern int fdi_getbuffer( int fhandle, UBYTE * * payload, ULONG * size );

extern int fdi_consumebuffer( int fhandle );

/******************************************************************************
 *                              ftm_uc Function Prototypes
 *****************************************************************************/
extern void ftm_uc_Initialise(OS_EVENT * p_ftm_queue);

extern FTM_STATUS ftm_uc_SendNetworkMessage(UBYTE *p_message, UBYTE msg_len);

extern FTM_STATUS ftm_uc_GetOptions(void);

extern FTM_STATUS ftm_uc_SetOptions(USHORT options);

extern USHORT ftm_uc_GetOptionsFromPayload(UBYTE *p_packet);

extern FTM_STATUS ftm_uc_FTMHardReset(void);

extern BOOLEAN ftm_uc_GetLastKnownSWMDetectionStatus(void);

/******************************************************************************
 *                              ftm_ntwk Function Prototypes
 *****************************************************************************/
extern BOOLEAN ftm_ntwk_CheckAddrMatchesSentAddr(const UBYTE *p_message);

extern FTM_STATUS ftm_ntwk_Registration(UBYTE ftm_tuner_address,
                                        UBYTE local_tuner_id,
                                        ULONG stb_token);

extern FTM_STATUS ftm_ntwk_RegistrationResponse(UBYTE *p_packet,
                                                ULONG *p_request_token,
                                                ULONG *p_channel_frequency,
                                                UBYTE *p_tuner_id,
                                                UBYTE *p_tuner_address);

extern FTM_STATUS ftm_ntwk_ExTuning(UBYTE ftm_tuner_address,
                                    FTM_TRANSPONDER_CONFIG *ptc);

extern FTM_STATUS ftm_ntwk_ExTuningResponse(UBYTE *p_packet,
                                            UBYTE *p_tuner_address);

extern FTM_STATUS ftm_ntwk_Version(UBYTE ftm_tuner_address);

extern FTM_STATUS ftm_ntwk_VersionResponse(UBYTE *p_packet,
                                           FTM_VERSION_INFO *p_version_info);

extern FTM_STATUS ftm_ntwk_NakBusyResponse(UBYTE *p_packet,
                                           ULONG *p_nak_busy_time,
                                           BOOLEAN *p_locked,
                                           UBYTE *p_command_in_process);

/******************************************************************************
 *                              ftm_tspd Function Prototypes
 *****************************************************************************/
extern FTM_STATUS ftm_GetAddressAnyRegisteredTuner(UBYTE *p_ftm_tuner_address);

extern FTM_STATUS ftm_InitTuners(void);

extern void ftm_ReInitTuners(void);

extern FTM_STATUS ftm_PendingTransponderCommand(BOOLEAN *p_pending_command);

extern FTM_STATUS ftm_TransponderCommand(BOOLEAN *p_command_sent);

extern FTM_STATUS ftm_TransponderCommandResponse(UBYTE *p_packet);

extern FTM_STATUS ftm_TransponderCommandFailed(void);

extern BOOLEAN ftm_CheckSTBToken(UBYTE *p_packet);

extern FTM_STATUS ftm_ReregisterTunerResponse(UBYTE *p_packet);

extern FTM_STATUS ftm_RegisterAnyUnregisteredTuner(BOOLEAN *p_tuner_to_register);

extern FTM_STATUS ftm_RegistrationResponse(UBYTE *p_packet, FTM_EVENT_ID event);

extern BOOLEAN ftm_ReregisterTunerTime(BOOLEAN *p_unregistered_tuner);

extern FTM_STATUS ftm_RestartAtLastService(void);

extern BOOLEAN ftm_GetTunerRegistered(DEVICE_NO tuner_id, UBYTE* ftm_addr);

/******************************************************************************
 *                              ftm_util Function Prototypes
 *****************************************************************************/
extern void ftm_InitMutexes(void);

extern FTM_STATUS ftm_WaitOnMutex(FTM_MUTEX_ID mutex_id, USHORT timeout);

extern FTM_STATUS ftm_ReleaseMutex(FTM_MUTEX_ID mutex_id);

extern void ftm_SetFTMDetected(BOOLEAN detected);

extern FTM_DETECTION_STATUS ftm_GetFTMDetectionState(void);

extern BOOLEAN ftm_GetUIRegistered(void);

extern BOOLEAN ftm_GetFTMRegistered(void);

extern BOOLEAN ftm_GetFTMReRegistering(void);

extern FTM_REGISTRATION_STATUS ftm_GetFTMRegistrationStatus(void);

extern void ftm_sendFTMDetectionEvent(FTM_DETECTION_STATUS ftm_detection_status);

extern void ftm_setPollFTMAvailibility(BOOLEAN retry);

extern void ftm_setResendUIEvent(BOOLEAN resend);

extern BOOLEAN ftm_getResendUIEvent(void);

extern FTM_STATES ftm_GetFTMState(void);

extern BOOLEAN ftm_IsPresenceCheckActive(void);

extern void ftm_SetFTMReRegistering(BOOLEAN new_val);

extern BOOLEAN ftm_GetFTMSystemAvailable(void);

extern void ftm_set_sys_status_info(BOOLEAN *available,
                      FTM_REGISTRATION_STATUS *ftm_stat);

extern void ftm_set_sys_version_info(NDS_TIME *update_time,
                      UBYTE manufacturer,
                      USHORT model,
                      ULONG version1,
                      ULONG version2,
                      ULONG rtl_version,
                      ULONG serial_number,
                      ULONG caps_version,
                      UBYTE channels_supported,
                      UBYTE in_use);

extern void ftm_initialise_system_info(void);
extern void ftm_detect_start_timer(void);

extern void ftm_clear_detect_timer(void);

extern BOOLEAN ftm_detect_timeout_expired(ULONG timer_id);

extern void ftm_update_ui_no_ftm(void);


extern void ftm_detect_timeout_fn(void);

extern void ftm_setSTBToken(ULONG token);

extern void ftm_getSTBToken(ULONG *token);
extern void ftm_sendUIEvent(USHORT tuner);

extern BOOLEAN ftm_IsTaskInitialized(void);
extern void    ftm_SetTaskInitialized(void);

extern BOOLEAN ftm_IsTunerRegistered(UBYTE tuner_idx);

/******************************************************************************
 *                              ftm_sim Function Prototypes
 *****************************************************************************/
#ifdef FTMSIM_USED

typedef enum fdi_hook_type
{
    FDI_HOOK_WRITE,
    FDI_HOOK_REWRITE,
    FDI_HOOK_READ
} FDI_HOOK_TYPE;


extern LONG ftm_SimStart( void );
extern LONG fdi_sim_hook( FDI_HOOK_TYPE usage, int fhandle, LONG size, UBYTE * buffer );
extern void ftm_sim_SimulatorHook(FTM_STATES state, FTM_STATES substate, FTM_EVENT_ID last_command);
extern void ftm_SimSetFtmDetected (BOOLEAN detected);
#endif /* FTMSIM_USED */

#ifdef __cplusplus
};
#endif

#endif /* FTM_INT_H */

