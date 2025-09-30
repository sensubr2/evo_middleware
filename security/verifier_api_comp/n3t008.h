/* ***** N3T008.H - Verifier - Decoder interface ***** */
/* All functions and data types in this file are intended to support
N2-T008 interface between CA2.0 verifier and DVB IRD core software */

#ifndef H_N3T008
#define H_N3T008

#ifdef __cplusplus
extern "C" {
#endif

#include "ndstypes.h"

#define N3_T008_VERSION  0x03

#ifdef DSS_FORMAT_FOR_X_SERVICE_REF

typedef NDS_ULONG NDS_SERVICE_T;
typedef NDS_BYTE NDS_NETWORK_XPNDER_T;

#else

typedef NDS_USHORT NDS_SERVICE_T;
typedef NDS_USHORT NDS_NETWORK_XPNDER_T;

#endif

typedef struct _X_SERVICE_REF {
   NDS_SERVICE_T service_id;
   NDS_NETWORK_XPNDER_T xponder_id;
   NDS_NETWORK_XPNDER_T network_id;
} X_SERVICE_REF;

typedef struct _X_APP_ID {
   unsigned long application_id;
   unsigned long provider_id;
#ifdef CAPRJ_N3T008_DX_FUTURE
   unsigned long instance_id;
   unsigned long terminal_id;
#endif
} X_APP_ID;

typedef struct _X_CA_DESCRIPTOR {
   NDS_USHORT ca_pid;
   NDS_BYTE cat_private_data_len;
   NDS_BYTE *cat_private_data;
} X_CA_DESCRIPTOR;

typedef struct _X_ES_DESCRIPTOR {
   NDS_USHORT es_pid;
   NDS_USHORT ecm_pid;
   NDS_BYTE es_private_data_len;
   NDS_BYTE *es_private_data;
} X_ES_DESCRIPTOR;

#ifndef H_N2T008

typedef enum {
   NDS_ADD,
   NDS_UPDATE,
   NDS_REMOVE,
   NDS_REMOVE_ALL,
   NDS_ENABLE,
   NDS_ENABLE_ALL,
   NDS_DISABLE,
   NDS_DISABLE_ALL,
   NDS_ACTION_INVALID
} STREAM_ACTION;

typedef enum {
   API_PRIORITY_IMMEDIATE,
   API_PRIORITY_HIGH,
   API_PRIORITY_NORMAL
} API_PRIORITY;

typedef enum {
   RUNTIME,            /* Runtime software */
   APPLICATION_TYPE1,  /* Resident */
   APPLICATION_TYPE2,  /* Autoexec, App certficates */
   APPLICATION_TYPE3,  /* Interactive app */
   RUNTIME_S64,        /* Runtime software - fixed 64+8 byte signature */
   RUNTIME_S128,       /* Runtime software - fixed 128+8 byte signature */
   GPRS_DATA = 0xFE
}CHECK_REASON;

#endif

typedef enum {
   OP_PLAY_LIVE,
   OP_RECORD,
   OP_PLAY_BACK,
   OP_PREPARE_PLAY_LIVE,
   OP_PREPARE_RECORD,
   OP_PREPARE_PLAY_BACK,
   OP_PLAY_PREENCRYPTED_VOD,
   OP_OTT_PLAY_LIVE,
   OP_OTT_RECORD,
   OP_OTT_PLAY_PREENCRYPTED_VOD,
   OP_PREPARE_PLAY_PREENCRYPTED_VOD,
   OP_PREPARE_OTT_PLAY_LIVE,
   OP_PREPARE_OTT_RECORD,
   OP_PREPARE_OTT_PLAY_PREENCRYPTED_VOD,
   OP_CA_TERMINATION_LIVE,
   OP_PREPARE_CA_TERMINATION_LIVE,
   OP_CA_TERMINATION_PLAYBACK,
   OP_PREPARE_CA_TERMINATION_PLAYBACK,
   OP_PLAY_LIVE_EXTERNAL_CA,
   OP_CA_TERMINATION_EXTERNAL_KEYS,
   OP_OTT_CA_TERMINATION_LIVE,
   OP_OTT_RESCRAMBLING,
   OP_OTT_R_PLAYBACK,
   OP_RESCRAMBLING,
   OP_R_PLAYBACK,
   OP_INVALID
} STREAM_OPERATION;

typedef struct _X_FECM_KEY {
   NDS_USHORT fecm_id;
   X_SERVICE_REF service;
}X_FECM_KEY;

#define MAX_NUM_FECM_TABLE            10

#define DEFAULT_IRD_NUMBER            0xF0F0F0F0

/* the AREA number cannot be greater than 0xFF
This is to ensure that the NVRAM readiness status
can be checked using X_GetSTBProperties API with the appropriate property_id*/
#define CA_AREA_NVRAM               1
#define EMAIL_AREA_NVRAM            2
#define CHAINING_AREA_NVRAM         3   /* Added Raquel (ca2) */
#define IVG_AREA_NVRAM              4   /* Added Raquel (ca2) */
#define XTV_AREA_NVRAM              5
#define KEYMNGR_AREA_NVRAM          6
#define SVP_AREA_NVRAM              7
#define IVG_AREA_FLASH              8
#define MPT_AREA_SCNVRAM            9
#define SECURITY_AREA_FLASH         10
#define VGS_DATA_AREA_FLASH         11
#define EMAIL_AREA_FLASH            12
#define IVG_AREA_SSF_BACKUP         13 /* currently stored on HD */
#define CA_DELETABLE_AREA_NVRAM     14
#define CA_UNSECURED_AREA_NVRAM     15

/* this area is reserved for Verifier to store external data (i.e. application)*/
#define EXT_DATA_AREA_FLASH         0x40

/*project specific areas start at 0x80*/
#define PROJ_SPECIFIC_AREA_0_NVRAM  0x80
#define PROJ_SPECIFIC_AREA_1_NVRAM  0x81
#define PROJ_SPECIFIC_AREA_2_NVRAM  0x82

/* the AREA number cannot be greater than 0xFF
This is to ensure that the NVRAM readiness status
can be checked using X_GetSTBProperties API with the appropriate property_id*/

#define VALID_CW_MASK               0x01
#define VALID_TAPING_CW_MASK        0x02
#define VALID_DIG_TAPING_CW_MASK    0x04
#define VALID_RECORDING_CW_MASK     0x08
#define ECM_NOT_PRESENT_CW_MASK     0x10

#define CLEAR_MODE_VIEWING_ALLOWED            0x01
#define CLEAR_MODE_VIEWING_NOT_ALLOWED        0x00

#define STANDBY_MODE_OFF        0
#define STANDBY_MODE_ON         1
#define STANDBY_MODE_UNFREEZE   2
#define STANDBY_MODE_FREEZE     3
#define STANDBY_PASSIVE_RESUME  4
#define STANDBY_PASSIVE_SUSPEND 5

/* MODEM & CALLBACK functions and data */

/* Modem status byte flags */
#define CARRIER_PRESENT              0x01
#define PHONE_IS_IN_USE              0x02
#define PARITY_FAILURE               0x04
#define TIMEOUT_FAILURE              0x08
#define OVERRUN_ERROR                0x10
#define FRAMING_ERROR                0x20
#define OS_ERROR                     0x40

#define ACCESS_MODEM                 1
#define RELEASE_MODEM                0

#define ACCESS_FAILURE                1
#define ACCESS_TIMEOUT                2

/* Modem command codes */
#define DIAL_COMMAND                 0
#define ONHOOK_COMMAND               1
#define RESET_COMMAND                2

/* Dial methods */
#define PULSE_DIAL_METHOD          0
#define TONE_DIAL_METHOD           1
#define DEFAULT_DIAL_METHOD        2 /* IRD uses a method defined by a setup */

/* Dial responses */
#define NO_CARRIER                 3
#ifdef MHA
#define NDS_INVALID_COMMAND        4
#else
#define INVALID_COMMAND            4
#endif
#define NO_DIALTONE                6
#define BUSY                       7
#define NO_ANSWER                  8
#define CONNECT                    9
#define OS_FAILURE                 0xFF

/* On-hook responses */
#define ONHOOK_SUCCESS           0
#define ONHOOK_FAILURE           1

/* Reset responses */
#define RESET_SUCCESS            0
#define RESET_FAILURE            1

#define MONTHLY_CB    0
#define ALL_TYPE_CB 0xFF


#define T008_POWER_UP_REASON_STANDARD           0x00U
#define T008_POWER_UP_REASON_EXIT_FROM_STANDBY  0x01U


/* Slot type */
#define TYPE_UART_CARD      0   /* physical card */
#define TYPE_VGS_CARD       1   /* virtual card */

/* Area for Software download functions and data definitions */

#define BYTE_WILDCARD      0xFF
#define SHORT_WILDCARD     0xFFFF

typedef struct _X_SW_COMPONENT_ID{
   NDS_ULONG           sw_component_id;
   NDS_ULONG           sw_component_provider_id;
}X_SW_COMPONENT_ID;

typedef struct _X_RX_TYPE{
   NDS_BYTE            manufacturer_id;
   NDS_BYTE            model_type;
   NDS_BYTE            hardware_type;
}X_RX_TYPE;

/* any field in RX_IDENT may be used as wildcard */
typedef struct _X_RX_IDENTIFIER{
   X_RX_TYPE           receiver_type;
   NDS_BYTE            auxilary_version;
   NDS_USHORT          ird_core_version;
}X_RX_IDENTIFIER;

typedef struct {
X_RX_TYPE   receiver_type;
NDS_BYTE   auxilary_version;
NDS_USHORT   ird_secondary_bootloader_version;
}X_RX_EXT_IDENTIFIER;

typedef struct _X_SW_DOWNLOAD_EMM{
   X_RX_IDENTIFIER         receiver_identifier;
   NDS_USHORT              new_sw_version;
   NDS_BYTE                download_type;
   NDS_BYTE                user_acceptance;
   NDS_BYTE                switch_condition;
   NDS_BYTE                high_priority;
   X_SW_COMPONENT_ID       component_id;
}X_SW_DOWNLOAD_EMM;

/* values for user_acceptance */
#define IMMEDIATE_DL            0
#define USER_ACCEPTANCE_DL      1

typedef struct _X_SW_SWITCH_EMM{
   X_RX_IDENTIFIER    receiver_identifier;
   NDS_USHORT         new_sw_version;
   NDS_BYTE           switch_condition;
   X_SW_COMPONENT_ID  component_id;
}X_SW_SWITCH_EMM;

typedef struct _X_SW_COMPONENT_ITEM{
   NDS_ULONG       component_id;
   NDS_ULONG       component_provider_id;
   NDS_USHORT      component_version;
   NDS_BYTE        component_type;
   NDS_BYTE        component_action;
}X_SW_COMPONENT_ITEM;

typedef struct _X_DOWNLOAD_ACTION{
   X_RX_IDENTIFIER         receiver_identifier;
   NDS_BYTE                action_type;
   NDS_BYTE                switch_condition;
   NDS_BYTE                user_acceptance;
   NDS_BYTE                num_components;
   X_SW_COMPONENT_ITEM    *items;
}X_DOWNLOAD_ACTION;

#define SIGNATURE_OK       0
#define SIGNATURE_FAIL     1
#define PARAMETER_FAIL     2

#define CA_DATA_SOURCE        0
#define CA_DATA_DESTINATION   1
#define CA_DATA_NODE_NAME     2
#define CA_DATA_ACTIVITY      3
#define GET_SI_DESC_ALGORITHM 4

#define CA_INVALID_HANDLE     1
#define CA_INVALID_REQUEST    2

#define CA_INVALID_PID          0xFFFF /* should be the same as HD_INVALID_PID */
#define CA_INVALID_CA_CONDITION_ID      0xFFFFFFFFU

NDS_STATUS X_SetNEWCasId (NDS_USHORT cas_id);


NDS_STATUS X_InitVerifier (NDS_USHORT ird_software_version, NDS_ULONG *ver_version);
NDS_STATUS X_RunVerifier (void);

NDS_STATUS X_ShutDownVerifier (int shutdown_type);
#define SHUTDOWN_POWER_OFF          0   /* allocated resources not necessarily released by Verifier */
#define SHUTDOWN_RELEASE_RESOURCES  1   /* all allocated resources explicitly released by Verifier */

NDS_STATUS X_GetIrdSerialNumber (NDS_ULONG *ird_serial_number);
NDS_STATUS X_InitNvramArea (int nvram_area_size, NDS_USHORT nvram_area_type, NDS_USHORT *nvram_area_access_handle);
NDS_STATUS X_CloseNvramArea(NDS_USHORT nvram_area_access_handle);
NDS_STATUS X_DataToIrd (int length, NDS_BYTE *data);
NDS_STATUS X_SetMaxNumComponents(int max_components);
NDS_STATUS X_VerAllocateRam (int ram_size, NDS_BYTE **ram_adr);
NDS_STATUS X_VerDeallocateRam (NDS_BYTE *ram_adr);
NDS_STATUS X_WriteNvramData(NDS_USHORT nvram_area_access_handle, int location, int length, NDS_BYTE *data);
NDS_STATUS X_ReadNvramData(NDS_USHORT nvram_area_access_handle, int location, int length, NDS_BYTE *data);
NDS_STATUS X_RequestNvramAreaCleanup(NDS_USHORT area_handle);
NDS_STATUS X_StartNvramAreaCleanup(NDS_USHORT old_area_handle, NDS_USHORT new_area_handle);
NDS_STATUS X_NvramAreaCleanupFinished(NDS_USHORT old_area_handle, NDS_USHORT new_area_handle);
NDS_STATUS X_SetCasId (NDS_USHORT cas_id);
NDS_STATUS DX_NewCATDescriptor(NDS_UBYTE *stream_identifier,NDS_ULONG stream_identifier_length,
                               NDS_UBYTE *data_descriptor,NDS_ULONG data_descriptor_length);
NDS_STATUS X_NewCATDescriptor(NDS_ULONG x_connection, X_CA_DESCRIPTOR *ca_descriptor);
NDS_STATUS DX_CATInvalid(NDS_UBYTE *stream_identifier,NDS_ULONG stream_identifier_length);
NDS_STATUS X_CATInvalid (NDS_ULONG x_connection);
NDS_STATUS DX_ServiceComponentInfo (NDS_BYTE* application_identifier,
                                    int application_identifier_length,
                                    NDS_BYTE* stream_identifier,
                                    int stream_identifier_length,
                                    NDS_BYTE* operation_identifier,
                                    int operation_identifier_length,
                                    NDS_BYTE* additional_info,
                                    int additional_info_length);
NDS_STATUS X_ServiceComponentInfo (NDS_ULONG x_connection, NDS_ULONG data_destination_handle,
                                   X_APP_ID app, X_SERVICE_REF service,
                                   NDS_ULONG stream_number, NDS_ULONG stream_type,
                                   STREAM_OPERATION operation,
                                   STREAM_ACTION action,
                                   X_ES_DESCRIPTOR *es_description);
NDS_STATUS DX_CaFreeFecm(unsigned char* stream_identifier, int stream_identifier_length,
                          unsigned char* fecm_identifier, int fecm_identifier_length);
NDS_STATUS DX_CaLoadFecm(unsigned char* stream_identifier, int stream_identifier_length,
                          unsigned char* fecm_identifier, int fecm_identifier_length);
NDS_STATUS DX_CaReadFecm(unsigned char* stream_identifier, int stream_identifier_length,
                          unsigned char* fecm_identifier, int fecm_identifier_length,
                           unsigned char* fecm, int* fecm_length);
NDS_STATUS DX_CaFecmArrived(unsigned char* stream_identifier, int stream_identifier_length,
                          unsigned char* fecm_identifier, int fecm_identifier_length);
NDS_STATUS X_CALoadFecm(NDS_ULONG x_connection, X_FECM_KEY fecm, API_PRIORITY api_apriority);
NDS_STATUS X_CAFreeFecm(NDS_ULONG x_connection, X_FECM_KEY fecm);
NDS_STATUS X_CAFecmArrived(NDS_ULONG x_connection, X_FECM_KEY fecm);
NDS_STATUS X_CAReadFecm(NDS_ULONG x_connection, X_FECM_KEY fecm,
                        NDS_ULONG stream_number, NDS_ULONG stream_type,
                        NDS_BYTE *fecm_buffer, NDS_USHORT *length);
NDS_STATUS DX_SetCwStatus(NDS_BYTE* stream_identifier,
                          int stream_identifier_length,
                          NDS_BYTE* operation_identifier,
                          int operation_identifier_length,
                          NDS_BYTE cw_status );
NDS_STATUS X_SetCwStatus(NDS_ULONG x_connection,
                         X_SERVICE_REF service,
                         NDS_ULONG stream_number,
                         NDS_ULONG stream_type,
                         STREAM_OPERATION operation,
                         NDS_BYTE cw_status );

NDS_STATUS X_SetCciData(NDS_ULONG x_connection ,NDS_BYTE cci_byte);

NDS_STATUS DX_SetServiceComponentStatus(NDS_BYTE *application_identifier,
                                        int application_identifier_length,
                                        NDS_BYTE *stream_identifier,
                                        int stream_identifier_length,
                                        NDS_BYTE *operation_identifier,
                                        int operation_identifier_length,
                                        NDS_BYTE *component_status,
                                        int component_status_length);

NDS_STATUS X_GetHandleProperties (int request,
                                  NDS_ULONG x_connection,
                                  NDS_ULONG *flags);
NDS_STATUS DX_SendApplicationEvent (NDS_BYTE* application_identifier,
                                    int application_identifier_length,
                                    NDS_ULONG event_id, NDS_BYTE payload_length, NDS_BYTE *payload);
NDS_STATUS X_SendApplicationEvent(X_APP_ID application, NDS_ULONG event_id, NDS_BYTE payload_length, NDS_BYTE *payload);
NDS_STATUS X_SetClearModePermission(NDS_BYTE clear_mode_status);
int X_CompareServiceRef(X_SERVICE_REF *s1, X_SERVICE_REF *s2);
NDS_STATUS X_SetStandbyStatus(NDS_BYTE standby_status);
NDS_STATUS GetModemStatus(void);
NDS_STATUS AccessModem(NDS_BYTE modem_access, NDS_USHORT timeout);
NDS_STATUS IssueModemCommand(NDS_BYTE *command_string);
/* GetModemString returns the same status byte as GetModemStatus */
NDS_STATUS GetModemString(NDS_BYTE *string, NDS_USHORT length, NDS_USHORT timeout, NDS_USHORT *action_len);
/* PutModemString returns the same status byte as GetModemStatus */
NDS_STATUS PutModemString(NDS_BYTE *string, NDS_USHORT length, NDS_USHORT *actual_length);
/* Callback function that informs the verifier that the carrier
was dropped when there wasn't any outstanding requests to modem.
After getting this callback the verifier shouldn't issue any
modem I/O requests */
NDS_STATUS CarrierDropped(void);
NDS_STATUS CarrierDroped(void);

/* Obtain additional data for the callback. This data will be transferred to
the ACC/SMS */
NDS_STATUS GetSmsCallbackData ( NDS_BYTE *data, int *data_length );

NDS_STATUS X_InstructSwDownload (X_SW_DOWNLOAD_EMM *start_download);
NDS_STATUS X_SwitchSwCode (X_SW_SWITCH_EMM *switch_param);
NDS_STATUS X_ProcessSoftwareDownloadAction (X_DOWNLOAD_ACTION *action);

NDS_STATUS X_GetIrdIdentifier (X_RX_IDENTIFIER *ird_ident);
NDS_STATUS X_GetIrdExtendedIdentifier (X_RX_IDENTIFIER *ird_ident);

NDS_STATUS X_GetSTBProperties(int property_id,
                              unsigned char* buf, int buf_size,
                              int *actual_data_len);
NDS_STATUS X_SetCaProperties( int property_id,
                              int  propertyLength, unsigned char* propertyBuf,
                              int* responseLength, unsigned char* responseBuf );
NDS_STATUS X_SetPMT_Mon(NDS_BYTE pmt_new_status);
NDS_STATUS X_GetPMT_Mon(NDS_BYTE pmt_status, NDS_BYTE pmt_mode);

#define IRD_IDENTIFIER                    0 /* Return payload: 1 byte tag, 1 byte length, 1 byte manufacturer_id, 1 byte model_type, 1 byte hardware_type, 1 byte auxilary_version, 1 byte ird_core_version*/
#define BL1_IDENTIFIER                    1 /* Return payload: 1 byte tag, 1 byte length, 1 byte manufacturer_id, 1 byte model_type, 1 byte hardware_type */
#define BL2_IDENTIFIER                    2  /* Return payload: 1 byte tag, 1 byte length, 1 byte manufacturer_id, 1 byte model_type, 1 byte hardware_type */
#define STB_NDS_PERSONALIZATION_DATA_PROP 3
/* Next 4 definitions inserted to unify naming convention, old definitions kept for backward compatibility */
#define PROP_VER_IRD_IDENTIFIER                 IRD_IDENTIFIER
#define PROP_VER_BL1_IDENTIFIER                 BL1_IDENTIFIER
#define PROP_VER_BL2_IDENTIFIER                 BL2_IDENTIFIER
#define PROP_VER_STB_NDS_PERSONALIZATION_DATA   STB_NDS_PERSONALIZATION_DATA_PROP
#define PROP_VER_CAS_ID                         4
#define PROP_VER_CHIP_ID                        5
#define PROP_VER_CARD_ID                        6
#define PROP_VER_STREAM_INFORMATION             7
#define PROP_VER_RUN_STATUS                     8
#define PROP_VER_PROFILE_ID                     9
#define PROP_VER_STB_CHIP_ID                    10
#define PROP_VER_CAS_ID_LIST                    11
#define PROP_VER_GET_POWER_UP_REASON            12
#define   T008_POWER_UP_REASON_TAG                          0x0C /* tag used for PROP_VER_GET_POWER_UP_REASON property */
#define PROP_VER_GET_CA_LABEL_PREFIX            13
#define   T008_PROP_CA_LABEL_PREFIX_TAG                     0x0D /* tag used for PROP_VER_GET_CA_LABEL_PREFIX property */
#define PROP_VER_GET_PROJ_CONFIG_PARAMS         14
#define   T008_PROP_VER_GET_PROJ_CONFIG_PARAMS_TAG          0x0E /* tag used for PROP_VER_GET_PROJ_CONFIG_PARAMS property */
#define PROP_VER_OUT_OF_BAND_CAS_ID             15
#define PROP_VER_KEEP_ALIVE_TEST_ID             16
#define   T008_PROP_VER_PROP_VER_KEEP_ALIVE_TEST_DATA_TAG   0x10 /* tag used for PROP_VER_KEEP_ALIVE_TEST_ID property */
#define     T008_PROP_KEEP_ALIVE_TEST_EPG_PROCESS_MASK   0x80000000 /* mask to indicate EPG keep alive processing results */
#define PROP_VER_GET_URI_RESERVED               17
#define PROP_VER_GET_URI_CDN                    18
#define PROP_VER_GET_URI_SGW_TEMPORARY_OVERRIDE 19
#define  T008_PROP_URI_TAG                                  0x0F /* tag used for all the PROP_VER_GET_URI properties (CDN, SGW, etc...) */

#define PROP_VER_GET_NVRAM_MAPPING_INFO_ID      20      /*provide list of allocated NVRAM devices/partition*/
#define  T008_PROP_PARTITION_INFO_TAG            0x20
#define  T008_PROP_HEADER_INFO_TAG               0x21
#define  T008_PROP_MIGRATION_INFO_TAG            0X22

#define PROP_VER_CONFIGURATION_FILE_ID          21      /*provides URI of generic verifier configuration file*/
#define PROP_VER_PRESENTATION_SESSION_ID        22      /*requested from MW according to x_connection or session_id (in case of VG_SESSION solution)*/
#define PROP_VER_IRD_SECOND_MRS_IDENTIFIER      23      /* Secondary MRS id (e.g. AndroidTV image id) */ /* Return payload: 1 byte tag, 1 byte length, 1 byte manufacturer_id, 1 byte model_type, 1 byte hardware_type, 1 byte auxilary_version, 1 byte ird_core_version*/
#define PROP_VER_BL2CONFIGRATOR_IDENTIFIER      24      /* Bootloader-2-Configurator id */ /* Return payload: 1 byte tag, 1 byte length, 1 byte manufacturer_id, 1 byte model_type, 1 byte hardware_type */
#define PROP_VER_BL3_IDENTIFIER                 25      /* Bootloader-3 id */ /* Return payload: 1 byte tag, 1 byte length, 1 byte manufacturer_id, 1 byte model_type, 1 byte hardware_type */

/* Property IDs for T008_PROP_VER_GET_PROJ_CONFIG_PARAMS_TAG descriptor*/
#define PROP_ID_PPV_CONFIG          1
#define PROP_ID_PECM_ENCRYPTION     2
#define PROP_ID_BAUD_RATE           3
#define PROP_ID_SUPPORTED_PROFILES  4
#define PROP_VER_SEC_TIME          26
#define T008_PROP_TIME_YYMMDDMMSS_FORMAT_TAG   0x16 /* tag used for PROP_VER_SEC_TIME property */
#define PROP_VER_WATERMARK_CONTROL_ID           27      /*notifies MW about requested watermark source*/
#define PROP_VER_WATERMARK_CONTROL_TAG      0x01    /*byte on offset 0 indicates what is a */
#define SET_RWM_MODE_ON            0  /*– use RWM WM functionality. Ignore third parties WM functionality.*/
#define SET_RWM_MODE_OFF           1  /*– use third party WM functionality if not disabled*/
#define SET_EXTERNAL_WM_ENABLED    2  /*– enable third party WM functionality*/
#define SET_EXTERNAL_WM_DISABLED   3
#define PROP_VER_GET_GRAPHICAL_LAYER_PROPERTIES 28      /*property to get the screen resolution from MW*/
#define T008_GRAPHICAL_LAYER_DIMENSION_TAG                0x28
#define PROP_VER_FINGERPRINT_REQUEST            29      /*property to send the FP bitmap to MW*/
#define T008_FINGERPRINT_REQUEST_TAG            0x29
#define T008_FINGERPRINT_PRESENTATION_INFO_TAG        0x2A
#define PROP_VER_STB_OPERATION_MODE             30     /* property to get the STB Mode. In other direction set by MW in X_PerformVerifierOperation(VOP_SET_STB_OPERATION_MODE)*/

/* unless MW returns explicitly that NVRAM area is not ready,*/
/* Verifier will consider it as ready                        */
/* less significant byte of property_id represents the       */
/* nvram area to be checked                                  */
#define PROP_VER_GET_NVRAM_AREA_STATUS_START    0x200
#define PROP_VER_GET_NVRAM_AREA_STATUS_MAX      0x2FF


/* The format of personalization data is as following the first 4 bytes of the buffer  are:
version: 2 bytes of version number (for CA blob this will be 0x0001)
length: 2 bytes of length (for the current CA blob  this will be 0x0054)
data: variable (internal format TLD) */

/********   return values for X_GetSTBProperties & X_SetCaProperties   ********/
/*                                                                            */
/* on success : STATUS_OK should be return as defined in ndstypes.h */
/* on failure : one of the following, or STATUS_FAIL as defined in ndstypes.h */
#define NDS_NO_SUFFICIENT_MEMORY        2
#define NDS_PROP_NOT_AVAILABLE          3
#define NDS_PROP_NOT_SUPPORTED          4
#define NDS_STAT_DESCRAMBLING_DISABLED  5
#define NDS_STAT_INVALID_SESSION_TYPE   6


#define IRD_IDENTIFIER_DESCRIPTOR_TAG 0x01

NDS_STATUS X_CheckSwSignature(CHECK_REASON reason, NDS_BYTE *data, NDS_ULONG data_length,
                              NDS_BYTE *security_field);

NDS_STATUS SendApplicationEventVer(X_APP_ID application, NDS_ULONG event_id, NDS_BYTE payload_length, NDS_BYTE *payload); /* Internal Verifier function */

typedef    struct _X_DATETIME
{
  NDS_USHORT year;     /* starts from zero */
  NDS_USHORT month;    /* from 0 to 11 */
  NDS_USHORT day;      /* from 1 to 31 */
  NDS_USHORT hours;    /* from 0 to 23 */
  NDS_USHORT minutes;  /* from 0 to 59 */
  NDS_USHORT seconds;  /* from 0 to 59 */
} X_DATETIME;

NDS_STATUS X_GetCurrentGMTDateTime(X_DATETIME *dt );
NDS_STATUS X_GetLocalTime(X_DATETIME *dt );

/* Send a CA messages between different nodes (Udi) */
extern NDS_STATUS SendRemoteCaMsg(NDS_BYTE *message, NDS_USHORT len);
void CaDebugPrintLine(NDS_BYTE *text);
void X_PlatformDebugPrintLine(int level, char *module_string, char *buffer);

/* STB Control messages API */

#define STB_CONTROL_VALID_SIGNATURE_MASK  0x00000001

typedef int X_STB_CONTROL_MESSAGE_CLIENT (unsigned char *data, int data_length, int flags);

int X_RegisterSTBControlMessageClient (X_STB_CONTROL_MESSAGE_CLIENT *func);

typedef int X_SET_CARD_STATUS (unsigned char card_status);

int X_RegisterSetCardStatus (X_SET_CARD_STATUS *func);


/* Descriptor tags and descriptors for DX_ functions */
#define APP_ID_008_DESCRIPTOR_TAG                       0x09
#define DATA_SOURCE_008_DESCRIPTOR_TAG                  0x0B
#define DVB_SERVICE_IDENTIFIER_008_DESCRIPTOR_TAG       0x0C
#define STREAM_REFERENCE_008_DESCRIPTOR_TAG             0x0D
#define STREAMING_POLICY_008_DESCRIPTOR_TAG             0x0E

/* Descriptor tags and descriptors for DX_ functions additional info*/
#define DVB_SCRAMBLING_ALGORITHM_008_DESCRIPTOR_TAG      0x65

/* DVB scrambling algorithms */
#define DVB_SCRAMBLNG_ALGORITHM_DVB_CSAv1    0x01
#define DVB_SCRAMBLNG_ALGORITHM_DVB_CSAv2    0x02
#define DVB_SCRAMBLNG_ALGORITHM_DVB_CSAv3_S     0x03 /*DVB-CSA v3 in standard mode. */
#define DVB_SCRAMBLNG_ALGORITHM_DVB_CSAv3_ME    0x04 /*DVB-CSA v3 in minimally enhanced mode.*/
#define DVB_SCRAMBLNG_ALGORITHM_DVB_CSAv3_FE    0x05 /*DVB-CSA v3 in fully enhanced mode.*/


#define DVB_SCRAMBLNG_ALGORITHM_AES_ECB      0x81
#define DVB_SCRAMBLNG_ALGORITHM_SVP_NSA_MDI  0x83
#define DVB_SCRAMBLNG_ALGORITHM_SVP_NSA_MDD  0x85

#define DVB_SCRAMBLNG_ALGORITHM_SCTE52       0xF1

/* Descriptors for CA session */
#define SESSION_TYPE_DESCRIPTOR_TAG                     0x10
#define CONTROL_DATA_TYPE_DESCRIPTOR_TAG                0x11
#define CONTROL_DATA_FORMAT_DESCRIPTOR_TAG              0x12
#define COOKIE_DESCRIPTOR_TAG                           0x13
#define PROCESSING_CONTROL_FLAG_DESCRIPTOR_TAG          0x14
#define CONTROL_DATA_POSITION_DESCRIPTOR_TAG            0x15
#define SHARED_SESSION_DESCRIPTOR_TAG                   0x16
#define SESSION_CONTROL_FLAG_DESCRIPTOR_TAG             0x17

/* Definitions for values of CA session parameters */
/*values for SESSION_TYPE_DESCRIPTOR_TAG*/
#define NDS_SESSION_TYPE_OTT                            1
#define NDS_SESSION_TYPE_BROADCAST                      2

/*values for CONTROL_DATA_TYPE_DESCRIPTOR_TAG*/
#define CONTROL_DATA_TYPE_ECM                           1

/*values for CONTROL_DATA_FORMAT_DESCRIPTOR_TAG*/
#define CONTROL_DATA_FORMAT_DVB_TS                      1

/*values for PROCESSING_CONTROL_FLAG_DESCRIPTOR_TAG*/
#define PROCESSING_CONTROL_RESPONSE_REQUIRED_MASK       0x01

/*values for SESSION_CONTROL_FLAG_DESCRIPTOR_TAG*/
#define SINGLE_RESPONSE_ONLY_MASK                       0x01

#define STREAM_OPERATION_008_DESCRIPTOR_TAG             0x27
#define CCI_DATA_008_DESCRIPTOR_TAG                     0x2F
   /* descriptor byte   1  tag            */
   /*                   2  length         */
   /*                   3  CCI data       */
#define STB_BITMAP_008_DESCRIPTOR_TAG                   0x30
#define CRYPTO_OPERATION_008_DESCRIPTOR_TAG             0x31
#define     VOP_ENCRYPT                      1
#define     VOP_DECRYPT                      2
#define     VOP_HASH_CALC                    3
#define CRYPTO_KEY_008_DESCRIPTOR_TAG                   0x32
#define     VOP_VERIFIER_KEY_TYPE_INDEX      1
#define     VOP_VERIFIER_KEY_TYPE_SEED       2
#define     VOP_VERIFIER_KEY_TYPE_CLEAR      3
#define DATA_TO_PROCESS_008_DESCRIPTOR_TAG              0x33 /*this is a special descriptor where descriptor length is 4 bytes MSB field*/
#define VOP_OPERATION_ALGORITHM_008_DESCRIPTOR_TAG      0x34
#define     VOP_SIGNING_ALGORITHM_MD5          0x02
#define CRYPTO_OPERATION_CONTROL_008_DESCRIPTOR_TAG              0x37
#define     VOP_MINI_VER_OPERATION       1
#define EXTENDED_DIAGNOSTIC_REQUEST_008_DESCRIPTOR_TAG              0x35
#define EXTENDED_DIAGNOSTIC_RESPONSE_008_DESCRIPTOR_TAG             0x36
#define        DIAG_EMM_ACQUISITION_CONTROL      0x01
#define        DIAG_ECM_ACQUISITION_CONTROL      0x02
#define        DIAG_CARD_COUNTERS_CONTROL        0x03
#define        DIAG_CARD_TIME_CONTROL            0x04
#define        DIAG_UART_PARM                    0x05

#define DRM_PLAY_SESSION_STATUS_008_DESCRIPTOR_TAG      0x38
#define        DRM_PLAY_SESSION_STATUS_START    1
#define        DRM_PLAY_SESSION_STATUS_STOP     2
#define        DRM_PLAY_SESSION_STATUS_PAUSE    3

#define PLAYER_TYPE_008_DESCRIPTOR_TAG                  0x39
#define        PLAYER_TYPE_SYNAMEDIA            1
#define        PLAYER_TYPE_THIRD_PARTY          2

#define DRM_TYPE_008_DESCRIPTOR_TAG                     0x3A
#define        DRM_TYPE_VGDRM                   1
#define        DRM_TYPE_WIDEVINE                2
#define        DRM_TYPE_PLAYREADY               3
#define        DRM_TYPE_FAIRPLAY                4
#define        DRM_TYPE_CLEARKEY                5

#define CONTENT_TYPE_008_DESCRIPTOR_TAG                 0x3B

#define TRIGGER_INFO_008_DESCRIPTOR_TAG                 0x3C

#define STB_OPERATION_MODE_008_DESCRIPTOR_TAG           0x3D
#define        STB_OPERATION_MODE_DTH                   1
#define        STB_OPERATION_MODE_IP_MULTICAST          2
#define        STB_OPERATION_MODE_IP_UNICAST            3

#define STREAM_SPECIFIC_DATA_008_DESCRIPTOR_TAG         0x6B
#define CARD_SLOT_DEFINITION_008_DESCRIPTOR_TAG         0x79
#define DSS_SERVICE_IDENTIFIER_008_DESCRIPTOR_TAG       0x80
#define A3_SERVICE_IDENTIFIER_008_DESCRIPTOR_TAG        0x81
#define ATSC_SERVICE_IDENTIFIER_008_DESCRIPTOR_TAG      0x82
#define DATA_DESTINATION_008_DESCRIPTOR_TAG             0x83
#define PRIMARY_STREAM_008_DESCRIPTOR_TAG               0x84
#define STREAM_ACTION_008_DESCRIPTOR_TAG                0x85
#define ELEMENTARY_STREAM_008_DESCRIPTOR_TAG            0x86
#define FECM_ID_008_DESCRIPTOR_TAG                      0x87
#define INTERACTIVE_STREAM_008_DESCRIPTOR_TAG           0x88
#define CW_STATUS_008_DESCRIPTOR_TAG                    0x89
   /* descriptor byte   1  tag            */
   /*                   2  length         */
   /*                   3  CW status      */
#define MW_BLOCKER_008_DESCRIPTOR_TAG                   0x8A
#define STREAM_CA_PID_LABEL_008_DESCRIPTOR_TAG          0x8B
#define CA_CAT_DATA_008_DESCRIPTOR_TAG                  0x8C
#define PVR_RESTRICTION_008_DESCRIPTOR_TAG              0x8D
   /* descriptor byte   1  tag              */
   /*                   2  length           */
   /*                   3  bit mask follows */
#define PVR_RESTRICTION_RESERVED                        0x80
#define PVR_RESTRICTION_FF_BLOCKED                      0x08
#define PVR_RESTRICTION_NOT_PAUSABLE                    0x04
#define PVR_RESTRICTION_NOT_RECORDABLE                  0x02

#define PROJECT_SPECIFIC_CTRL_008_DESCRIPTOR_TAG        0x8E
#define CIPLUS_URI_008_DESCRIPTOR_TAG                   0x8F

#define CHIP_TYPE_008_DESCRIPTOR_TAG                    0x90
#define CHIP_HASH_008_DESCRIPTOR_TAG                    0x91
#define CHIP_ID_HB_008_DESCRIPTOR_TAG                   0x92
#define CHIP_ID_LB_008_DESCRIPTOR_TAG                   0x93
#define XTV_PROJ_PROP_008_DESCRIPTOR_TAG                0x94
#define NVRAM_AREA_STATUS_008_DESCRIPTOR_TAG            0xA1
#   define NVRAM_AREA_READY        0
#   define NVRAM_AREA_NOT_READY    1
#   define NVRAM_AREA_NOT_DEFINED  2

#define UCCS_008_DESCRIPTOR_TAG                         0xB1U
    #define UCCS_008_ATTR_APS       0x01U
    #define UCCS_008_ATTR_CGMSA     0x02U
    #define UCCS_008_ATTR_HDCP      0x03U
    #define UCCS_008_ATTR_RC        0x04U /*Recording Control*/
    #define UCCS_008_ATTR_RCED      0x07U /*Recorded Content Expiration Date*/
    #define UCCS_008_ATTR_DOT       0x13U
    #define UCCS_008_ATTR_RCT       0x14U
    #define UCCS_008_ATTR_INVALID   0xFFU

#define CA_LICENSE_008_DESCRIPTOR_TAG                         0xB2U
#define PRIVATE_DATA_008_DESCRIPTOR_TAG                       0xB3U
#define CHANNEL_NUMBER_008_DESCRIPTOR_TAG                     0xB4U

/* DATA_SOURCE DESCRIPTOR */
typedef struct _DATA_SOURCE_008_DESCRIPTOR{
   unsigned char   descriptor_tag;
   unsigned char   descriptor_length;
   unsigned char   x_connection[4];
} DATA_SOURCE_008_DESCRIPTOR;

/* SERVICE DESCRIPTOR */
typedef struct _SERVICE_IDENTIFIER_008_DESCRIPTOR{
   unsigned char   descriptor_tag;
   unsigned char   descriptor_length;
   unsigned char   service_identifier[16];
} SERVICE_IDENTIFIER_008_DESCRIPTOR;

/* STREAM_REFERENCE DESCRIPTOR */
typedef struct _STREAM_REFERENCE_008_DESCRIPTOR{
   unsigned char   descriptor_tag;
   unsigned char   descriptor_length;
   unsigned char   stream_num[4];
   unsigned char   stream_type[4];
} STREAM_REFERENCE_008_DESCRIPTOR;

/* STREAM_OPERATION_DESCRIPTOR */
typedef struct _STREAM_OPERATION_008_DESCRIPTOR{
   unsigned char   descriptor_tag;
   unsigned char   descriptor_length;
   unsigned char   stream_operation[4];
} STREAM_OPERATION_008_DESCRIPTOR;

/* APP_ID DESCRIPTOR */
typedef struct _APP_ID_008_DESCRIPTOR{
   unsigned char   descriptor_tag;
   unsigned char   descriptor_length;
   unsigned char   application_id[4];
   unsigned char   provider_id[4];
#ifdef CAPRJ_N3T008_DX_FUTURE
   unsigned char   instance_id[4];
   unsigned char   terminal_id[4];
#endif
} APP_ID_008_DESCRIPTOR;

/* DATA_DESTINATION DESCRIPTOR */
typedef struct _DATA_DESTINATION_008_DESCRIPTOR{
   unsigned char   descriptor_tag;
   unsigned char   descriptor_length;
   unsigned char   data_destination_handle[4];
} DATA_DESTINATION_008_DESCRIPTOR;

/* PRIMARY_STREAM_DESCRIPTOR */
typedef struct _PRIMARY_STREAM_008_DESCRIPTOR{
   unsigned char   descriptor_tag;
   unsigned char   descriptor_length;
   unsigned char   primary_stream[1];    /* 1 = PRIMARY [TRUE], 0 = NOT PRIMARY [FALSE] */
   unsigned char   stream_type[1];       /* stream type: Video=0x80, Audio=0x40,Data=0x20 */
} PRIMARY_STREAM_008_DESCRIPTOR;

/* STREAM_ACTION_DESCRIPTOR */
typedef struct _STREAM_ACTION_008_DESCRIPTOR{
   unsigned char   descriptor_tag;
   unsigned char   descriptor_length;
   unsigned char   stream_action[4];
} STREAM_ACTION_008_DESCRIPTOR;

/* ELEMENTARY_STREAM_DESCRIPTOR */
typedef struct _ELEMENTARY_STREAM_008_DESCRIPTOR{
   unsigned char   descriptor_tag;
   unsigned char   descriptor_length;
   unsigned char   es_pid[4];
   unsigned char   ecm_pid[4];
   unsigned char   es_private_data_len;
   unsigned char*  es_private_data;
} ELEMENTARY_STREAM_008_DESCRIPTOR;

/* INTERACTIVE_STREAM_008_DESCRIPTOR */
typedef struct _INTERACTIVE_STREAM_008_DESCRIPTOR{
   unsigned char   descriptor_tag;
   unsigned char   descriptor_length;
   unsigned char   iapp_type;
} INTERACTIVE_STREAM_008_DESCRIPTOR;

/* FECM_ID DESCRIPTOR */
typedef struct _FECM_ID_DESCRIPTOR {
   unsigned char   descriptor_tag;    /* FECM_ID_DESCRIPTOR_TAG */
   unsigned char   descriptor_length;
   unsigned char   fecm_id[4];
} FECM_ID_DESCRIPTOR;

/* CARD SLOT DEFINITION DESCRIPTOR */
typedef struct CARD_SLOT_DEFINITION_008_DESCRIPTOR{
    unsigned char   descriptor_tag;
    unsigned char   descriptor_length;
    unsigned char   slot_handle[4];
    unsigned char   slot_type;
    unsigned char   cas_id[2];
} CARD_SLOT_DEFINITION_008_DESCRIPTOR;

/* CA CAT DATA 008 DESCRIPTOR */
typedef struct CA_CAT_DATA_008_DESCRIPTOR{
    unsigned char   descriptor_tag;
    unsigned char   descriptor_length;
    unsigned char   ca_pid[2];
    unsigned char   cat_private_data_len[4];
    unsigned char   *cat_private_data;
} CA_CAT_DATA_008_DESCRIPTOR;

/* Defines for INTERACTIVE_STREAM_008_DESCRIPTOR */
#define INTERACTIVE_STREAM_AV_PRIOR    0
#define INTERACTIVE_STREAM_APP_PRIOR   1


/* DS NOTIFICATION DESCRIPTOR */
typedef struct {
   unsigned char   descriptor_tag;
   unsigned char   descriptor_length;
   unsigned char   notification[4];
} DS_NOTIFICATION_DESCRIPTOR;

/* DS PACKET TYPE DESCRIPTOR */
typedef struct {
   unsigned char   descriptor_tag;
   unsigned char   descriptor_length;
   unsigned char   packet_type;
} DS_PACKET_TYPE_DESCRIPTOR;

/* NVRAM_AREA_STATUS_008_DESCRIPTOR
    unsigned char   descriptor_tag;
    unsigned char   descriptor_length;
    unsigned char   nvram_area_status;
*/


#define DS_PACKET_FILTER_DESCRIPTOR_TAG         0x01
#define DS_BUNDLE_ID_DESCRIPTOR_TAG             0x02
#define DS_NOTIFICATION_DESCRIPTOR_TAG          0x03
#define DS_PACKET_TYPE_DESCRIPTOR_TAG           0x04

#define DS_NOTIFICATION_REQUEST_COMPLETED       1
#define DS_NOTIFICATION_REQUEST_TIMEOUTED       2
#define DS_NOTIFICATION_REQUEST_DATA_UPDATED    3
#define DS_NOTIFICATION_REQUEST_FAILED          0xFF

#define DS_SI_FECM_BUNDLE_PACKET                0xB0
#define DS_XSI_FECM_BUNDLE_PACKET               0xC2
#define DS_XSI_FECM_CONTEXT_DESCRIPTOR_PACKET   0xC5
#define DS_FECM_PACKET                          0x00
#define DS_LEGACY_FECM_BUNDLE_PACKET            0x01
#define DS_INVALID_PACKET                       0xEE

#define DS_FECM_PACKET_FOR_PROCESSING       1
#define DS_FECM_PACKET_FOR_STORAGE          2

NDS_STATUS DS_NotificationHandler( unsigned long    handle,    unsigned char *notification_desc);
NDS_STATUS DS_AddRequest( API_PRIORITY api_apriority, unsigned char *event_desc_group, unsigned long *handle);
NDS_STATUS DS_RemoveRequest(unsigned long    handle);
NDS_STATUS DS_GetPacket(unsigned long     handle, unsigned char *packet_filter_desc, unsigned char **packet, unsigned long *packet_length,    unsigned char *packet_type);
NDS_STATUS DS_LockRequest(    unsigned long    handle, int lock_mode);
NDS_STATUS DS_MonitorRequest(unsigned long handle, void *listener);

NDS_STATUS DX_OpenCaSession(NDS_ULONG *session_handle, NDS_BYTE *config_descriptors, NDS_ULONG config_descriptors_length);
NDS_STATUS DX_CloseCaSession(NDS_ULONG session_handle, NDS_BYTE *additional_desc, NDS_ULONG additional_desc_len);
NDS_STATUS DX_SetControlData(NDS_ULONG session_handle, NDS_BYTE *control_data_blob, NDS_ULONG control_data_blob_len,
                             NDS_BYTE *additional_desc, NDS_ULONG additional_desc_len);
typedef NDS_STATUS DX_CA_SESSION_NOTIFY_TYPE(NDS_ULONG session_handle, NDS_BYTE *desc, NDS_ULONG desc_len);
NDS_STATUS DX_CaSessionSetNotifyFunc(NDS_ULONG session_handle, DX_CA_SESSION_NOTIFY_TYPE *CaSessionNotifyFunc);

/* general-purpose function, with parameter lists specific to operation_id */
NDS_STATUS X_PerformVerifierOperation(NDS_ULONG operation_id,
                                      NDS_UBYTE *operation_input_data, NDS_ULONG operation_input_data_size,
                                      NDS_UBYTE *operation_output_data, NDS_ULONG *operation_output_data_size);
/* operation_id values */
#define VOP_MEMORY_CLEAN_UP                  1     /* Clean up (initialize) a project-specific portion of NVRAM */
#define VOP_SET_STB_BITMAP                   2     /* Set bits in the verifier controlled memory area */
#define VOP_GET_STB_BITMAP                   3     /* Retrieve bits set by VOP_SET_STB_BITMAP in the verifier controlled memory area */
#define VOP_PERFORM_CRYPTO_ACTION            4     /* Perform cryptographic operation according to configuration parameters */
#define VOP_GET_QR_CODE_INFO                 5     /* Return QR code information need for IPPV support on “callbackless” STB */
#define VOP_PERFORM_SIGN_ACTION              6     /* Return sign on MW input data */
#define VOP_GET_DIAGNOSTIC_DATA              7     /* Return sign on MW input data */
#define VOP_GET_EXTENDED_DIAGNOSTIC_DATA     7     /* Get diagnostic data when can not use sniffer*/
#define VOP_RESERVED                         8
#define VOP_SET_STB_OPERATION_MODE           9      /* Set STB Mode: STB_OPERATION_MODE descriptor */
#define VOP_SET_ACTIVITY                     10     /* Set non-CA playback activity: DRM_PLAY_SESSION_STATUS, PLAYER_TYPE, DRM_TYPE, CONTENT_TYPE descriptors */
#define VOP_SET_TRIGGER_INFO                 11     /* Set non-CA RWM trigger: TRIGGER_INFO descriptor */
#define VOP_GRAPHICAL_LAYER_UPDATED          13     /* Provide to the Verifier notification about graphical layer dimensions changes*/

typedef enum
{
   MWAPI_CAPTURE_APP_EVENT,
   MWAPI_MAX_FUNC         /* this string MUST be last in this enum !!! */
} MWAPI_FUNC_ID;

void CA_GetVerVersionStr ( char *buf, int max_len );

#ifdef __cplusplus
}
#endif


#endif

