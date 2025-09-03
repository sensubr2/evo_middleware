/*
CQ=>ULive00621527   - SHIM 2.0:: Feature diversity changes to be implemented in main stream
CQ=>ULive00662496   - Poll wakes up even before the complete modem response is available v1.36
CQ=>ULive00539620   - Modem doesn’t hang up after sending 25 ippvs v1.36
CQ=>ULive00780733   - Enhance the modem implementation to provide configurability for newer modems v1.58 
CQ=>ULive00794404   - Callback is not working for WaitExact login script (Clone of ULive00712805) v1.67
CQ=>ULive00865827   - Compiltion warnings seen on DBS platforms v1.78 
CQ=>ULive00979419   - Implementation of USB Serial Modem feature support in SHIM - v2.48
CQ=>ULive01256812   - Copy USB related configuration files from project target folder path to /NDS/config path v2.64
CQ=>ULive01721808   - used this CQ to update the DeviceName added a new function CI_350
CQ=> ULive01749199-Support for configuring any inserted usb modem device's AT command list during run time -CI_382
CQ=> ULive01916714 - reset usb modem internal structures for every new configuration read CI_427
*/

#ifndef SHIM_MODEM_H
#define SHIM_MODEM_H

#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <pthread.h>
#include <semaphore.h>
#include <errno.h>
#include <stdio.h>
#include <stdbool.h>
#include <poll.h>
#include "osw_pnp.h"
#include "serial.h"
#include "swconfig.h"
#include "type.h"
#include "hditype.h"
#include "hdimodem.h"
#include "common.h"
#include "drvinit.h"
#include "ucos.h"
#include "hdievent.h"

#define DBG_ERR_ON
#include "shim_debug.h"
#ifdef ENABLE_LP64_SUPPORT
#include <stdint.h>
#endif /*ENABLE_LP64_SUPPORT */

/* Nb of Milli seconds per tick */
#define MILLISEC_PER_TICK                        (10)
#define SHIM_CONFIG_FILE_PATH    "/NDS/config/"
#define SHIM_PSTN_MODEM_CONFIG_FILE             "/NDS/config/modem%d.cfg"

#ifndef SHIM_CONFIG_USB_MODEM_CONFIG_FILE
#define SHIM_CONFIG_USB_MODEM_CONFIG_FILE             "/NDS/config/usbmodem"
#endif

#define USB_MODEM_FD_BUFFER_SIZE (25)
#define ACTIVATE_USB_MODEM        "ACTIVE_MODEM" /*  activate usb modem */
#define DEACTIVATE_USB_MODEM    "DEACTIVATE_MODEM" /* Deactivate usb modem */

#if ((defined SHIM_COMPILE_TIME_DEBUG_SUPPORT) || (defined SHIM_RUNTIME_DEBUG_SUPPORT))
/* The number of bytes of Rx-ed data (from modem) that will be dumped in one line */
#define MAX_LINE_LENGTH_FOR_MODEM_RESPONSE       (200) /* This can't be lesser than 100 */
#endif

#define MAX_SUCCESS_RESPONSE_LENGTH              (30) /* Strlen ("OK_MSG") */
#define MAX_ERROR_RESPONSE_LENGTH                (30) /* Strlen ("ERROR_MSG") */

#define INVALID_SPEED                            (-1)
#define INVALID_DATA_COMPRESSION                 (-1)
#define INVALID_ERROR_CORRECTION                 (-1)

#define DEFAULT_MODEM_DATA_COMPRESSION           (DC_NONE)
#define DEFAULT_MODEM_ERROR_CORRECTION           (EC_NONE)
#define DEFAULT_MODEM_CONNECTION_SPEED           (SPEED_2400)

#define DEFAULT_TIMEOUT_FOR_DIAL_COMPLETE_RESPONSE  (TIME_FOR_DIAL_TONE_RES)
#define DEFAULT_TIMEOUT_FOR_DIAL_TONE_RESPONSE      (TIME_FOR_DIAL_COMPLETE)
#define DEFAULT_AT_CMD_POLL_TIMEOUT                 (POLL_FOR_RESPONSE)
#define DEFAULT_TIMEOUT_FOR_DIAL_RESPONSE  (POLL_FOR_RESPONSE_MORE)
#define DEFAULT_MODEM_TASK_POLL_PERIOD              (200) /* in Ticks */

/* When modem is in data mode, the poll period shall be reduced to 100 ms */
#define POLL_PERIOD_IN_DATA_MODE                    (10)   /* in ticks */
#define DEFAULT_ESCE_SEQ_DELAY                      (200) /* in ticks */
#define POLL_PERIOD_FOR_CONNECTION_SPEED            (10)  /* ms */
#define POLL_PERIOD_FOR_ERROR_CORRECTION            (10)  /* ms */
#define POLL_PERIOD_FOR_DATA_COMPRESSION            (10)  /* ms */
#define DEFAULT_WILD_CHARACTER                                   ('*')

#define SHIM_MIN(a,b) (((a)>(b)) ? (b):(a))


/* As of now there is only one modem device. */
#define MAX_PSTN_MODEM_DEVICE       1 
#define MAX_USB_MODEM_DEVICE         1 
#define MAX_MODEM_DEVICE                1 /* (MAX_PSTN_MODEM_DEVICE + MAX_USB_MODEM_DEVICE)  */
#define MODEM_INVALID_INDEX             (0xFF)

#define MODEM_INDEX     0

/* This will contain the current state of the modem, which will allow in
    performing operation on the device. */
#define MODEM_STATE_ON_HOOK                                 0x0001
#define MODEM_STATE_CONNECTED_DATA_MODE                     0x0002
#define MODEM_STATE_CONNECTED_COMMAND_MODE                  0x0004

#define MODEM_DEFAULT_BAUD_RATE     SERIAL_BAUD_RATE_2400
#define MODEM_DEFAULT_DATA_BITS     SERIAL_DATA_BITS_8
#define MODEM_DEFAULT_FLOW_CONTROL  SERIAL_FLOW_CONTROL_NONE
#define MODEM_DEFAULT_PARITIES      SERIAL_PARITY_NONE
#define MODEM_DEFAULT_STOP_BITS     SERIAL_STOP_BITS_1
#define MODEM_DEFAULT_LINE          SERIAL_LINE_RTS

#define MAX_REQUESTS                8
#define MIN_SEGMENT_LENGTH          16
#define MAX_SEGMENT_LENGTH          64
#define MAX_READ_LENGTH             200

#define EXP_OK_RESP "OK_MSG"
#define EXP_ERROR_RESP               "ERROR_MSG"

#define TIME_FOR_DIAL_TONE_RES        6000        /*in ms*/
#define TIME_FOR_DIAL_COMPLETE        1000
#define TIME_FOR_CARRIER_NO_RESPONSE  1500
#define NUM_RINGS_TO_GET_CALLER_ID    2        /* Number of rings before getting the caller id */
#define MAX_SESSON_TAG                5000

#define AT_CMD_STR_LEN                100  /* String length for AT Commnads and Response */
#define AT_CMD_RESPONSE_LEN           1024 /* 300 */  /* Response length for AT commands */

 /* Number of modem config commands that can be stored */
/* The storage for the nb of AT commands is increased to provide enough memory */
#define AT_CMD_LIST_LEN               120  
#define AT_FILE_LINE_LEN              100   /* Max number of characters possible in a given line */

#define ATDIAL_STR_LEN                50
#define POLL_FOR_RESPONSE             2000 /* Poll timeout period. It can be overridden in the modem.cfg file */
#define POLL_FOR_DATA_PERIOD          500  /* duration in ms for which SHIM will wait for the data, when in data mode */

#define POLL_FOR_RESPONSE_MORE        2000  /* Never decrement this value, it can only be increased */


/* If no polling needs to be performed by SHIM_sendATCommand function. */
#define NO_POLLING_FOR_RESPONSE       -4
 
#define ESC_SEQ_REQUEST               -3
/* It is a dial request where SHIM_sendATCommand should not construct the
command or wait for response. */
#define DIAL_REQUEST                  -2
/* if there is no command parameter which needs to be appended. */
#define NO_COMMAND_PARAM              -1

#define CNXT_MODEM                   "CNXT_MODEM93011"
#define BRCM_MODEM                   "BRCM_SOFTMODEM"
#define SI2401_V42MODEM              "SI2401_V42_MODEM"
#define SI2457_MODEM                 "SI2457_MODEM"

#define CALLER_ID_BUF_SIZE           (200)  /* Buffer size use for caller id */

#define ENABLE_AT_CMDS_STRING        "1"   /* String used for enabling the grouping of AT commands */
#define DISABLE_AT_CMDS_STRING       "0"   /* String used for disabling the grouping of AT commands */
#define DEFAULT_AT_CMDS_GROUPING     FALSE /*Default state for AT command grouping */

#define AT_CMD_PREFIX                "AT"  /* The prefix used in AT commands */
#define AT_CMD_GROUP_STR_LEN         (200)   /* The max strlen for grouped AT command */

#ifdef SHIM_USB_MODEM_SUPPORT /* todo: size needs to be corrected, for time being following values has been used */
#define MAX_RESPONSE_LENGTH         (400)     /* Maximum length of the CDI response read from the cfg */
#define MAX_CUSTOM_CMD_LENGTH        (50) /* Custom init command length */
#else /* pstn modem */
#define MAX_RESPONSE_LENGTH         (40)     /* Maximum length of the CDI response read from the cfg */
#define MAX_CUSTOM_CMD_LENGTH        (40) /* Custom init command length */
#endif

#define CARRIAGE_RETURN              '\r'  /* Carriage return which will be added to the end of AT command */
#define MAX_TOKEN_STR_LEN            (40)    /* Maximum length of the HDI tokens */
#define MAX_DC_STR_LEN               (30)    /* Max length of the HDI DC string */
#define MAX_SPEED_STR_LEN            (30)    /* Max length of the HDI SPEED string */
#define MAX_CONNECT_STATUS_STR_LEN   (30)    /* Max length of the HDI CONNECT string */
#define MAX_EC_STR_LEN               (30)    /* Max length of the HDI EC string */
#define UNREAD_DATA_BUFFER_LENGTH    (200)   /* Max number of bytes cached in backup, which are read but not parsed by SHIM */
#define MAX_NB_HDI_CONNECTION_STATUS (9)     /* Max nb of HDI connection status */
#define MAX_NB_HDI_SPEED             (15)    /* Max nb of HDI Speeds */
#define MAX_NB_HDI_DATA_COMPRESSION  (3)     /* Max nb of HDI DC */
#define MAX_NB_HDI_ERROR_CORRECTION  (2)     /* Max nb of HDI EC */
#define MAX_HDI_STR_LENGTH           (30)    /* Max strlen of HDI strings */
#define MAX_NB_CUSTOM_INIT           (5) /* Number of custom initialisation commands */


typedef enum 
{
    DIAL_TONE_WAIT_TIME_BITMASK        = 0x0001,
    CARRIER_WAIT_TIME_BITMASK          = 0x0002,
    DIAL_PAUSE_TIME_BITMASK            = 0x0004,
    CARRIER_DETECT_TIME_BITMASK        = 0x0008,
    CARRIER_LOSS_TIME_BITMASK          = 0x0010,
    DTMF_INTERVAL_BITMASK              = 0x0020,
    CONNECTION_INACTIVITY_TIME_BITMASK = 0x0040,
    PULSE_RATIO_BITMASK                = 0x0080,
    MODULATION_STANDARD_BITMASK        = 0x0100,
    DIALING_MODE_BITMASK               = 0x0200,
    ERROR_CORRECTION_BITMASK           = 0x0400,
    DATA_COMPRESSION_BITMASK           = 0x0800,
    FLOW_CONTROL_BITMASK               = 0x1000
}MODEM_PARAMETER_BITMASK;

/* the expected responses will be added toan array of this structure type, 
 which wud be used for comparison of the responses.
 Once a response match occurs the response reading would stop */
typedef struct 
{
    char response[MAX_RESPONSE_LENGTH];  /* Expected response */
    uint32_t response_length; /* Expected response's length */
}EXPECTED_RESPONSE;  /* A  null string terminates the list */

typedef struct
{
    UBYTE  *buffer_p;
    USHORT num_bytes;
    TAG    request_tag;
    UBYTE  event_qualifier;
}transferElements;                  

/******** modemQueue of requests ***************/
typedef struct
{
  char token[AT_CMD_STR_LEN];   /* HDI Tokens */
  char cmd[AT_CMD_STR_LEN];
}AT_Command_Config;

/* Enumeration of the modem types */
typedef enum{
    CNXT_MODEM93011=0,
    BRCM_SOFTMODEM, /* Broadcom softmodem */
    SILICON_2401, /* Silicon 2401 without 2401 support */
    SILICON_2401_V42, /* Silicon 2401 modem with v42 protocol support */
    SILICON_2457  /* Silicon 2457 modem */
}MODEM_TYPE;

/* MODEM_CLASS: to identify the type of Modem */
typedef enum{
    MODEM_NONE = 0, /* modem type : unspecified */
    MODEM_PSTN = 1, /* modem type : PSTN */
    MODEM_USB = 2 /* modem type : USB */
}MODEM_CLASS; 

/* Enumeration of the HDI modem tokens */
typedef enum
{
    MODEM_INVALID_TOKEN     = 0xff,
    MODEM_STATUS_TOKEN      = 0,
    MODEM_SPEED_TOKEN       = 1,
    MODEM_DATA_COMPRESSION  = 2,
    MODEM_ERROR_CORRECTION  = 3,
    MODEM_CUSTOM_INIT       = 4,
    MAX_TOKENS              = 5
}MODEM_TOKEN;

/* Token string and its value */
typedef struct
{
    char        token_str[MAX_TOKEN_STR_LEN];
    MODEM_TOKEN token_value;
}modem_token_t;

/* HDI status string and its equivalent hdi value */
typedef struct
{
    char status_str[MAX_CONNECT_STATUS_STR_LEN];
    CONNECTION_STATUSES status_value;
}modem_status_t;

/* HDI speed string and its equivalent hdi value */
typedef struct 
{
    char speed_str[MAX_SPEED_STR_LEN];
    CONNECTION_SPEEDS speed;
}modem_connect_speed_t;

/* HDI data compression string and its equivalent hdi value */
typedef struct 
{
    char data_compression_str[MAX_DC_STR_LEN];
    DATA_COMPRESSION_MODES dc_mode;
}modem_compreson_mode_t;

/* HDI error correction string and its equivalent hdi value */
typedef struct 
{
    char error_correction_str[MAX_EC_STR_LEN];
    ERROR_CORRECTION_MODES ec_mode;
}modem_error_correction_t;

typedef struct cdi_response_list_t
{
    char cdi_string[MAX_RESPONSE_LENGTH];
    struct cdi_response_list_t *next;
}cdi_response_t;

typedef struct
{
    cdi_response_t *cdi_response;
    char hdi_string[MAX_HDI_STR_LENGTH];
    uint32_t hdi_value;
    uint32_t nb_cdi_response;
}HDI_CDI_Mapping;

typedef struct
{
    int32_t modemFd;
    MODEM_CLASS modem_class; /* to identify type of modem : PSTN modem, USB modem */    
    char   device_name[15]; /* to identify device name */
    SerialCaps modemCaps;
    uint32_t currentModemState;
    OS_EVENT *modemSem;
    int32_t modemCfgListSize;
    AT_Command_Config AT_CMD_List[AT_CMD_LIST_LEN]; /* List of all the modem configuration commands */
    DIAL_MODE dialing_mode; /* Pulse/Tone/Auto dialing mode */
    bool disable_Off_Hook_Detection; /* Whether PI is enabled or not */
    UBYTE dialNumber[ATDIAL_STR_LEN];
    bool dialRequest;
    int32_t out_standing_transfer_requests;
    int32_t current_request;
    int32_t  ring_cadence_count;  /* Nb of poll to detect the ring termination */ 
    char ring_msg[AT_CMD_STR_LEN];
    char caller_id_buffer[CALLER_ID_BUF_SIZE]; /* Buffer used for storing the caller id data */
    bool caller_id_support_enabled; /* Flag for checking the incoming ring */
    int32_t caller_id_poll_count; /* TBD - Use this flag instead of the macro */
	
#ifdef ENABLE_LP64_SUPPORT
    intptr_t caller_id_session_tag;
#else
	int32_t caller_id_session_tag;
#endif /*ENABLE_LP64_SUPPORT*/
    MODEM_TYPE modem_Type; /* Modem classification is stored here. TBD -> Can be removed */
    bool peer_modem_reset_support;  /* used in BRCM Soft modem. TBD-> Check if its really required */
    bool always_dial_in_tone_mode;
    UBYTE unread_data[UNREAD_DATA_BUFFER_LENGTH]; /* Unread data */
    uint32_t unread_data_len; /* Its length */
    bool group_at_cmds; /* Indicates whether AT command grouping is possible */
    uint32_t cust_cmd_count;
    char modem_custom_init_cmd[MAX_NB_CUSTOM_INIT][MAX_CUSTOM_CMD_LENGTH];
    HDI_CDI_Mapping hdi_cdi_status_map[MAX_NB_HDI_CONNECTION_STATUS];  /* Mapping table of all the HDI connection status strings and their CDI equivalents */
    HDI_CDI_Mapping hdi_cdi_speed_map[MAX_NB_HDI_SPEED];  /* Mapping table of all the HDI speed strings and their CDI equivalents */
    HDI_CDI_Mapping hdi_cdi_ec_map[MAX_NB_HDI_ERROR_CORRECTION]; /* Mapping table of all the HDI Error correction strings and their CDI equivalents */
    HDI_CDI_Mapping hdi_cdi_dc_map[MAX_NB_HDI_DATA_COMPRESSION]; /* Mapping table of all the HDI data compression strings and their CDI equivalents */
    CONNECTION_SPEEDS default_speed; /* The speed used in case there is no proper match */
    ERROR_CORRECTION_MODES default_ec_mode; /* The error correction used in case there is no proper match */
    DATA_COMPRESSION_MODES default_dc_mode; /* The data compression used in case there is no proper match */
    uint32_t timeout_for_dial_tone; /* Time in ms , for receiving the dial tone */
    uint32_t timeout_for_dial_complete; /* Time in ms, for receiving the dialing complete response */
    uint32_t at_cmd_polltimeout; /* The time in ticks, for which the AT command response shall be available */
    uint32_t complete_dial_response_timeout; /*Time (in ms) for which shim waits for the complete dial response after receiving a byte */
    uint32_t modem_task_poll_period; /* The period (in ticks) at whcih the modem task waits when its in command mode */
    uint32_t escape_sequence_delay; /* The delay (in ticks) between any data write and the escape sequence */
    UBYTE wild_char; /* The wild char to skip parsing irrelevent data */
    int32_t read_fifo_fd;    /* Read fifo - Modem Task waits on this */
    int32_t write_fifo_fd;    /* Write fifo - HDI API's writes on this */
    BOOLEAN isDeviceOpened; /* currently used only for usb modem */   
}modemStatusStruct;

/*
TO DO:
This structure needs to be revisited to make it generic and to support multiple devices. 
Also USB/PSTN modem specific parameters have to made as union. parameters will be accessed based on modem class
*/
typedef struct
{
    uint32_t numModemDevices;    /* total number of modem devices which includes PSTN and USB modem devices */
    uint32_t usbModemStartIndex; /* start index of the USB modem device */
#ifdef NO_CODE    
    int32_t usbFifoReadFd;
    int32_t usbFifoWriteFd;
#endif 
    modemStatusStruct *modemStatus; /* pointer to the structure modemStatusStruct which holds modem status information */
}ModemDeviceInfoStruct;


HDI_STATUS SHIM_dial_Request(int32_t modemIndex, UBYTE *number_string_p, int32_t numStrLen);
HDI_STATUS SHIM_requestModemTx (int32_t modemIndex,UBYTE  *buffer_p,
                                 USHORT num_bytes,
                                 TAG    request_tag,
                                 UBYTE  event_qualifier);
HDI_STATUS SHIM_switchToDataMode(int32_t modemIndex);
HDI_STATUS SHIM_switchToCommandMode(int32_t modemIndex); 
HDI_STATUS SHIM_ReadModemConfig(int32_t modemIndex,int32_t *cmd_count, MODEM_CLASS modemClass);
HDI_STATUS SHIM_ReadUsbModemConfig(USHORT configFileIndex,int *cmd_count, MODEM_CLASS modemClass);
void SHIM_processDialRequest(int32_t modemIndex);
HDI_STATUS SHIM_modemTransfer(int32_t modemIndex);
HDI_STATUS SHIM_cancelModemTx (int32_t modemIndex);
HDI_STATUS SHIM_copyToCore(int32_t modemIndex,char *buf,int32_t segment_length,int32_t num_bytes);
HDI_STATUS SHIM_sendDataToCore(int32_t modemIndex, char *databuffer,int32_t num_bytes_to_send);
HDI_STATUS SHIM_performModemInit(int32_t modemIndex);
HDI_STATUS SHIM_disableOffHookDetection(int32_t modemIndex, BOOLEAN disabled);
HDI_STATUS SHIM_placeModemOn_Hook(int32_t modemIndex);
HDI_STATUS SHIM_resetModem(int32_t modemIndex);
HDI_STATUS SHIM_setModemParameters(int32_t modemIndex, MODEM_PARAMS *modem_configuration_p);
HDI_STATUS SHIM_performEchoOff(int32_t modemIndex);
HDI_STATUS SHIM_check_parallel_intrusion_carrier_drop(int32_t num_devices);

HDI_STATUS SHIM_setPstnModemLineTxLevel(int32_t modemIndex, UBYTE tx_level);
HDI_STATUS SHIM_getPstnModemLineStatus(int32_t modemIndex, LINE_STATUSES *status_p);

void SHIM_WakeupModemTask(int32_t modemIndex);

#if defined(SHIM_USB_MODEM_SUPPORT)  && defined(NO_CODE)
HDI_STATUS SHIM_setUsbModemLineTxLevel(int32_t modemIndex, UBYTE tx_level);
UBYTE SHIM_GetFreeModemIndex(MODEM_CLASS modemClass);
UBYTE SHIM_GetModemIndex(MODEM_CLASS modemClass,char* deviceName);
#endif
HDI_STATUS HDISHIM_ControlUsbDevice_Ex(SHIMDeviceName deviceName, BOOLEAN isEnable);
HDI_STATUS HDISHIM_ControlUsbDevice(DeviceName deviceName, BOOLEAN isEnable);
#endif

