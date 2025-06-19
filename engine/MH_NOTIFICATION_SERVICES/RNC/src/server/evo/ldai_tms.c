/*****************************************************************************
*  Copyright (c) 2001  : SYNAMEDIA
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  IVP
*  Task/Module Name    :  RNC: API
*  File Name           :  ldai_tms.c
*  Author              :  Abiyuth
*  Originated          :  18/04/20
*
*  Description         :  API function to enable-disable the acquisition of
*                         TMS sections and pasrsing the section data.
*
******************************************************************************/

/******************************************************************************
 *  INCLUDES                                                                  *
 ******************************************************************************/
#include "type.h"
#include "ldai_tms.h"
#include "rnc_msg.h"
#include "rnc_err.h"
#include "rnc_utils.h"
#include "ca_core.h"

#ifdef FEATURE_DAI_SDK
#include "svmldai.h"
#endif

/* safec library */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

/******************************************************************************
 *  TYPEDEFS AND MACROS                                                       *
 ******************************************************************************/
#define DEFAULT_TMS_PID_VALUE           0x01E0
#define DEFAULT_TMS_TABLE_ID_VALUE      0xBB
#define INVALID_TABLE_ID               0xFF
#define INVALID_PID                    0xFFFF
#define XCONNECTION_INVALID             0
#define BITS_IN_BYTE                    ((uint8_t)(8))
#define BYTE_SHIFT                      (BITS_IN_BYTE
#define BITS_TO_BYTES                   (3U)
#define BITS_IN_THREE_BYTES             (24U)
#define BITS_IN_SHORT                   (16U)
#define BITS_IN_LONG                    (32U)
#define SI_LOWER_NIBBLE_MASK            (0x0F)
#define SECTION_LENGTH_OFFSET           (1)
#define LEN_CRC                         (4U)    /**< Number of bytes in a CRC value */
#define SECTIONOFFSET_TABLE_EXT_1       (3U)    /**< Byte offset for the table id extension 1 in a section*/
#define TMS_SECTION_BUFFER_LENGTH       (4096u)                        /**< TMS section buffer length. */

#define TMS_FILTER_TABLE_ID_BYTE         (0u)     /**< Table ID byte. */
#define TMS_FILTER_ADDRESSING_BYTE       (1u)     /**< Address type byte (possible values: 0x00 0x40 0x80 0xC0). */
#define TMS_FILTER_ID_START_BYTE         (2u)     /**< First filter id byte */
#define TMS_FILTER_ID_NUM_MASK_BYTES     (4u)     /**< Number of bytes holding a mask value for Device ID and Card Id addressing type. */

#define TMS_FILTER_ADDRESS_TYPE_MASK     (0xC0u)  /**< Bitmask for relevant bits in address type byte. */

#define TMS_FILTER_ADDRESS_TYPE_GLOBAL   (0x00u)   /**< Value of addressing type Global. */
#define TMS_FILTER_ADDRESS_TYPE_PROFILE  (0x40u)   /**< Value of addressing type Profile. */
#define TMS_FILTER_ADDRESS_TYPE_GROUP    (0x80u)   /**< Value of addressing type Group of devices. */
#define TMS_FILTER_ADDRESS_TYPE_UNIQUE   (0xC0u)   /**< Value of addressing type Unique device. */

#define TMS_FILTER_ADDRESS_BYTE_PROFILE_MODE (0x3Fu)   /**< Value of mode for hw addressing byte when referring to type profile (2 MSB HWAdrressing, 6 LSB Profile). */

#define TMS_TIMEOUT_VAL                   (30U)   /**< Value of completion timeout in s. 30s */

/* If this flag is set then the filter would stop filtering after one section has been matched */
#define TMS_DEMUX_SECT_FILTER_CW_ONE_SHOT            0x01
/* Flag is set for tables where CRC fields are available, so that driver performs the CRC validation */
#define TMS_DEMUX_SECT_FILTER_CW_IS_CRC_REQUIRED     0x02

#define TMS_DEMUX_MPEG_SECTION_FILTER_LENGTH        (12U)          /*!< \brief The number of user defined filter bytes in a user defined section request. */
#define TMS_SECTIONOFFSET_SECTION_LENGTH_MSB        (1U)    /**< Byte offset for the most significant byte representing section length in a section */
#define TMS_SECTIONOFFSET_SECTION_LENGTH_LSB        (2U)    /**< Byte offset for the least significant byte representing section length in a section */
#define TMS_SECTIONMASK_SECTION_LENGTH              ((uint16_t)0x0fff)  /**< Mask for obtaining the section length from a section */

#define TMS_MIN_SECTION_HEADER_LENGTH               3

/**< Get the section length. */
#define TMS_MPEG_SECTION_GET_SECTION_LENGTH(p)  (((uint16_t)((uint16_t)((p)[TMS_SECTIONOFFSET_SECTION_LENGTH_MSB]) << 8u) | \
                                                  (uint16_t)((p)[TMS_SECTIONOFFSET_SECTION_LENGTH_LSB])) & \
                                                 TMS_SECTIONMASK_SECTION_LENGTH)
/**< Get the offset in byte at which starts the CRC.*/
#define TMS_MPEG_SECTION_GET_START_OF_CRC(p)    (SECTIONOFFSET_TABLE_EXT_1 + TMS_MPEG_SECTION_GET_SECTION_LENGTH(p) - LEN_CRC)

/******************************************************************************
 *  ENUMERATIONS                                                              *
 ******************************************************************************/
/*!
 *  \brief  This enumeration lists different types of signal status
 */
typedef enum _TMS_SIGNAL_STATUS_
{
    TMS_SIGNAL_STATUS_START         = 0x00000000,            /*!< Not be used by client, It's only to validate the user input.  */
    TMS_SIGNAL_STATUS_LOCKED        = 0x00000001,            /*!< signal is locked. */
    TMS_SIGNAL_STATUS_NOT_LOCKED    = 0x00000002,            /*!< signal is lost. */
    TMS_SIGNAL_STATUS_END           = 0xFFFFFFFF             /*!< Not be used by client, It's only to validate the user input.  */
}TMS_SIGNAL_STATUS;

typedef enum TMS_SECTTION_REQ_STATE_ {
  E_TMS_SECTION_STATE_REQ_IDLE = 0,
  E_TMS_SECTION_STATE_REQ_SUSPEND,
  E_TMS_SECTION_STATE_REQ_RESUMING,
  E_TMS_SECTION_STATE_REQ_RUNNING,
  E_TMS_SECTION_STATE_REQ_ENABLED,
  E_TMS_SECTION_STATE_REQ_DISABLED,
} TMS_SECTION_REQ_STATE;

typedef enum TMS_SECTTION_REQ_SEND_STATE_ {
  E_TMS_SECTION_STATE_REQ_NOT_SENT = 0,
  E_TMS_SECTION_STATE_REQ_SEND_SUCCESS,
  E_TMS_SECTION_STATE_REQ_SEND_FAILED,
} TMS_SECTION_REQ_SEND_STATE;

typedef enum TMS_FILTERING_TYPE_TAG
{
    E_TMS_FILTERING_TYPE_UNDEF = -1,
    E_TMS_FILTERING_TYPE_UNIQUE,
    E_TMS_FILTERING_TYPE_GLOBAL,
    E_TMS_FILTERING_TYPE_PROFILE,
    E_TMS_FILTERING_TYPE_LAST
}TMS_FILTERING_TYPE;

/******************************************************************************
 *  STRUCTURES                                                                *
 ******************************************************************************/

/** TMS request information. */
typedef struct ldai_tms_request_info
{
    uint32_t                    *request_handle;            /**< request handle for RNC use */
    LDAI_TMS_REQUEST_HANDLE     request_handle_internal;    /**< request handle for internal */
    LDAI_TMS_DATA_LISTENER      listener;                   /**< TMS data listener registered by the client. */
    uint32_t                    user_tag;                   /**< User tag passed by the client. */
    LDAI_TMS_ADDRESSING         addressing;                 /**< TMS addressing type. */
    uint32_t                    stored_tms_crc;             /**< Stored TMS section CRC value. */
    uint32_t                    stored_tms_sec_len;         /**< Stored TMS section length. */
    bool                        tms_acq_request_received;   /**< tms acquisition request received from RNC */
    TMS_SECTION_REQ_SEND_STATE  tms_acq_request_sent;       /**< tms acquisition request send status */
    SECTION_FILTER_REQ_PARAMS   tms_sect_filt_params;       /**< CDI section filter params */
} LDAI_TMS_REQUEST_INFO;                                    /**< TMS Request Info. */

/******************************************************************************
 *  GLOBAL VARIABLES                                                          *
 ******************************************************************************/

/******************************************************************************
 *  LOCAL VARIABLES                                                           *
 ******************************************************************************/
static LDAI_TMS_REQUEST_INFO     f_ldai_tms_request_info[E_TMS_FILTERING_TYPE_LAST];
static uint32_t    f_curr_common_xconn  = XCONNECTION_INVALID;
static uint16_t    f_tms_pid = DEFAULT_TMS_PID_VALUE;
static uint8_t     f_tms_table_id = DEFAULT_TMS_TABLE_ID_VALUE;
static TMS_SECTION_REQ_STATE    f_tms_current_section_state = E_TMS_SECTION_STATE_REQ_IDLE;

/******************************************************************************
 *  LOCAL FUNCTION PROTOTYPES                                                 *
 ******************************************************************************/
static uint32_t RetrieveLongFromBuffer(const uint8_t *in_bytes,uint16_t *bits_processed );
static void EncodeUint32 (uint8_t *buffer, uint32_t value);
static void HandleSectionEvent(LDAI_TMS_REQUEST_HANDLE section_request_handle);
static SYSTEM_STATUS EnableSectionRequest(void);
static void DisableSectionrequest(void);
static void HandleCommonXConnEvent(uint32_t common_xconn);
static void HandleSignalStatusEvent(uint32_t xconn,TMS_SIGNAL_STATUS signal_status);
static bool GetSectionRequestStatus(TMS_FILTERING_TYPE filtering_type);
static TMS_FILTERING_TYPE GetFilterTypeByRequestHandle(LDAI_TMS_REQUEST_HANDLE request_handle);
static bool AnySectionRequestFailed(void);
static void ResetRequestInfo(void);

#ifdef FEATURE_DAI_SDK
static void HandleSCDNotification(unsigned long xconn_received,SVM_LDAI_SCD_NOTIFICATION notification,uint16_t tms_pid);
#endif

/* ========================================================================== *
 *                           *** GLOBAL FUNCTIONS ***                          */

/* ========================================================================== */
SYSTEM_STATUS LDAI_TMS_Init(void)
{
    SYSTEM_STATUS   return_status = RNC_MSG_STATUS_OK;
#ifdef FEATURE_LINEAR_DAI
    SVM_LDAI_CLASS callbacks = {0};
#endif

    DIAG_DECLARE_FUNCTION("LDAI_TMS_Init");
    DIAG_LOG_INFO(g_rnc_diag_handle, ("ENTER"));

    if((f_tms_pid =RNC_UTILS_GetTMSPidValue()) == INVALID_PID)
    {
        DIAG_LOG_ERROR(g_rnc_diag_handle, ("Retrive TMS PID from config is invalid!!!"));
    }

    if((f_tms_table_id =RNC_UTILS_GetTMSTableIdValue()) == INVALID_TABLE_ID)
    {
        DIAG_LOG_ERROR(g_rnc_diag_handle, ("Retrive TMS Table ID from config is invalid!!!"));
    }

    /*Reset request information*/
    ResetRequestInfo();

#ifdef FEATURE_LINEAR_DAI
    /*Register callbacks to get notification whenever common xconn/signal state change*/
    callbacks.state_cb_fn = (LDAI_SIGNAL_STATUS_LISTENER)HandleSignalStatusEvent;
    callbacks.connection_cb_fn = (LDAI_CONNECTION_CHANGE_LISTENER)HandleCommonXConnEvent;

    APIRegisterLDAITMSCallbacks(callbacks);
#endif

#ifdef FEATURE_DAI_SDK
    /*Register callbacks to get notification whenever common xconn/signal state change*/
    APIRegisterSCDCallback((LDAI_SCD_TMS_NOTIFICATION_LISTENER)HandleSCDNotification);
#endif

    EXT_API_RET("LDAI_TMS","LDAI_TMS_Init",return_status);
    return return_status;
}

SYSTEM_STATUS LDAI_TMS_RequestMessage(const LDAI_TMS_ADDRESSING    *p_addressing,
                                 LDAI_TMS_DATA_LISTENER      listener,
                                 uint32_t                   user_tag,
                                 uint32_t                  *p_handle)
{
    SYSTEM_STATUS   return_status = RNC_MSG_STATUS_OK;
    TMS_FILTERING_TYPE filtering_type = E_TMS_FILTERING_TYPE_UNDEF;

    DIAG_DECLARE_FUNCTION("LDAI_TMS_RequestMessage");
    DIAG_LOG_INFO(g_rnc_diag_handle, ("ENTER"));

    if(p_addressing != NULL)
    {
        switch(p_addressing->type)
        {
            case LDAI_TMS_ADDRESSING_TYPE_UNIQUE_ID:
                filtering_type = E_TMS_FILTERING_TYPE_UNIQUE;
                break;
            case LDAI_TMS_ADDRESSING_TYPE_PROFILE:
                filtering_type = E_TMS_FILTERING_TYPE_PROFILE;
                break;
            case LDAI_TMS_ADDRESSING_TYPE_GLOBAL:
                filtering_type = E_TMS_FILTERING_TYPE_GLOBAL;
                break;
            case LDAI_TMS_ADDRESSING_TYPE_UNDEF:
            default:
                /*No operation*/
                break;
        }

        DIAG_LOG_INFO(g_rnc_diag_handle, ("filtering_type:%d f_curr_common_xconn:%d",filtering_type,f_curr_common_xconn));
        if(filtering_type != E_TMS_FILTERING_TYPE_UNDEF)
        {
            if( OK !=(memcpy_s(&(f_ldai_tms_request_info[filtering_type].addressing),sizeof(LDAI_TMS_ADDRESSING), p_addressing, sizeof(LDAI_TMS_ADDRESSING))))
            {
                DIAG_LOG_ERROR(g_rnc_diag_handle, ("memcpy_s() is failing while copying TMS addressing params"));
            }
            f_ldai_tms_request_info[filtering_type].listener = listener;
            f_ldai_tms_request_info[filtering_type].user_tag = user_tag;
            f_ldai_tms_request_info[filtering_type].request_handle = p_handle;
            f_ldai_tms_request_info[filtering_type].tms_acq_request_received = true;

            /*Common xconn is not valid. Could not send the tms section request*/
            if(f_curr_common_xconn != XCONNECTION_INVALID)
            {
                return_status = EnableSectionRequest();
            }
        }
    }
    else
    {
        DIAG_LOG_ERROR(g_rnc_diag_handle, ("TMS addressing param is NULL"));
    }

    EXT_API_RET("LDAI_TMS","LDAI_TMS_Init",return_status);
    return return_status;
}

SYSTEM_STATUS LDAI_TMS_Cancel(uint32_t request_handle)
{
    SYSTEM_STATUS   return_status = RNC_MSG_STATUS_OK;
    TMS_FILTERING_TYPE filtering_type = E_TMS_FILTERING_TYPE_UNDEF;

    DIAG_DECLARE_FUNCTION("LDAI_TMS_Cancel");
    DIAG_LOG_INFO(g_rnc_diag_handle, ("ENTER"));

    if((LDAI_TMS_REQUEST_HANDLE)request_handle != LDAI_TMS_REQUEST_HANDLE_INVALID)
    {
        filtering_type = GetFilterTypeByRequestHandle((LDAI_TMS_REQUEST_HANDLE)request_handle);

        if (filtering_type != E_TMS_FILTERING_TYPE_UNDEF)
        {
            if(f_ldai_tms_request_info[filtering_type].request_handle_internal != LDAI_TMS_REQUEST_HANDLE_INVALID)
            {
                CORE_DisableSISubTable(f_ldai_tms_request_info[filtering_type].request_handle_internal);
                f_ldai_tms_request_info[filtering_type].request_handle_internal = LDAI_TMS_REQUEST_HANDLE_INVALID;
                DIAG_LOG_INFO(g_rnc_diag_handle, ("Canceled the TMS section request of the filter type :%d",filtering_type));
            }

            if(OK !=(memset_s(&f_ldai_tms_request_info[filtering_type], sizeof(LDAI_TMS_REQUEST_INFO), 0, sizeof(LDAI_TMS_REQUEST_INFO))))
            {
                DIAG_LOG_ERROR(g_rnc_diag_handle, ("memset_s() is failing while resetting TMS section request info of filterype %d",filtering_type));
            }
        }
        else
        {
            DIAG_LOG_INFO(g_rnc_diag_handle, ("Invalid filtering type %d",filtering_type));
            return_status = RNC_MSG_STATUS_FAILURE;
        }
    }
    else
    {
        DIAG_LOG_INFO(g_rnc_diag_handle, ("Request handle is INVALID"));
        return_status = RNC_MSG_STATUS_INVALID_HANDLE;
    }

    EXT_API_RET("LDAI_TMS","LDAI_TMS_Cancel",return_status);
    return return_status;
}

void LDAI_TMS_Term(void)
{
    SYSTEM_STATUS   return_status = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("LDAI_TMS_Term");
    DIAG_LOG_INFO(g_rnc_diag_handle, ("ENTER"));

    DisableSectionrequest();

    ResetRequestInfo();

    f_tms_current_section_state = E_TMS_SECTION_STATE_REQ_IDLE;

    DIAG_LOG_INFO(g_rnc_diag_handle, ("EXIT"));
}

/* ========================================================================== *
 *                           *** LOCAL FUNCTIONS ***                          */

/************************************************************************
 * @brief Retrive the long value from the buffer
 *
 * @param[in] in_bytes  Pointer to data to use
 * @param[in] bits_processed  Pointer to the current position in inbytes.
 *
 * @retval returns a uint32_t made from the buffer.
 *
 ************************************************************************/
static uint32_t RetrieveLongFromBuffer(const uint8_t *in_bytes,uint16_t *bits_processed )
{
    uint32_t out_val;
    uint16_t byte_Offset = bits_processed[0] >> BITS_TO_BYTES;

    out_val = ((uint32_t)in_bytes[byte_Offset + 0u] << BITS_IN_THREE_BYTES)
           + ((uint32_t)in_bytes[byte_Offset + 1u] << BITS_IN_SHORT)
           + ((uint32_t)in_bytes[byte_Offset + 2u] << BITS_IN_BYTE)
           + ((uint32_t)in_bytes[byte_Offset + 3u]);
    bits_processed[0] += BITS_IN_LONG;
    return (out_val);
}

/************************************************************************
 * @brief make it MSB first
 *
 * @param[in] buffer  - dest buffer
 * @param[in] value  - uint32 value
 *
 * @retval returns a size of uint32_t .
 *
 ************************************************************************/
static void EncodeUint32 (uint8_t *buffer, uint32_t value)
{
    uint32_t num = htonl( value );

    if( OK !=(memcpy_s(buffer,sizeof(uint32_t), &num, sizeof(uint32_t))))
    {
        DIAG_LOG_ERROR(g_rnc_diag_handle, ("memcpy_s() is failing while copying TMS addressing params"));
    }
}

/************************************************************************
 * @brief Handle the received section of TMS
 *
 * @param[in] section_request_handle  Handle of TMS section
 *
 * @retval None
 *
 ************************************************************************/
static void HandleSectionEvent(LDAI_TMS_REQUEST_HANDLE section_request_handle)
{
    uint8_t* hSection = NULL;
    LDAI_TMS_REQUEST_HANDLE normalize_section_request_handle = LDAI_TMS_REQUEST_HANDLE_INVALID;
    TMS_FILTERING_TYPE filtering_type = E_TMS_FILTERING_TYPE_UNDEF;
    uint32_t actual_section_len = TMS_SECTION_BUFFER_LENGTH;
    uint32_t section_crc = 0u;
    uint32_t crc_start_offset;
    uint16_t bits_processed = 0u;
    bool send_tms_section = false;

    DIAG_DECLARE_FUNCTION("HandleSectionEvent");
    DIAG_LOG_INFO(g_rnc_diag_handle, ("ENTER"));

    if(section_request_handle != NULL)
    {
        hSection = CORE_LockSISubTable(section_request_handle);
        if(hSection != NULL)
        {
            actual_section_len = TMS_MPEG_SECTION_GET_SECTION_LENGTH(hSection) + TMS_MIN_SECTION_HEADER_LENGTH;
            crc_start_offset = TMS_MPEG_SECTION_GET_START_OF_CRC(hSection);
            section_crc = RetrieveLongFromBuffer(&hSection[crc_start_offset],&bits_processed);
            DIAG_LOG_INFO(g_rnc_diag_handle, ("actual_section_len:%d section_crc:%d",actual_section_len,section_crc));

            normalize_section_request_handle = CORE_GetNormalizedRequestHandle(section_request_handle);
            filtering_type = GetFilterTypeByRequestHandle(normalize_section_request_handle);
            if(filtering_type != E_TMS_FILTERING_TYPE_UNDEF)
            {
                /* Verify if we have already passed this TMS section to RNC. */
                if (actual_section_len !=f_ldai_tms_request_info[filtering_type].stored_tms_sec_len)
                {
                    send_tms_section = true;
                }
                else
                {
                    DIAG_LOG_INFO(g_rnc_diag_handle, ("Section lengths %u of TMS messages are same", actual_section_len));
                    if (section_crc != f_ldai_tms_request_info[filtering_type].stored_tms_crc)
                    {
                        send_tms_section = true;
                    }
                    else
                    {
                        DIAG_LOG_INFO(g_rnc_diag_handle, ("Currently acquired TMS section CRC 0x%08X is same as the previous one for the request handle",section_crc));
                    }
                }

                DIAG_LOG_INFO(g_rnc_diag_handle, ("send_tms_section:%d",send_tms_section));
                if (send_tms_section == true)
                {
                    f_ldai_tms_request_info[filtering_type].stored_tms_sec_len = actual_section_len;
                    f_ldai_tms_request_info[filtering_type].stored_tms_crc = section_crc;

                    if(f_ldai_tms_request_info[filtering_type].listener != NULL)
                    {
                        DIAG_LOG_INFO(g_rnc_diag_handle, ("Passing TMS section data to RNC listener"));
                        f_ldai_tms_request_info[filtering_type].listener(f_ldai_tms_request_info[filtering_type].request_handle_internal,
                                                                            actual_section_len,
                                                                            hSection,
                                                                            f_ldai_tms_request_info[filtering_type].user_tag,
                                                                            RNC_MSG_STATUS_OK);
                    }
                    else
                    {
                        DIAG_LOG_ERROR(g_rnc_diag_handle, ("RNC listener is NULL"));
                    }
                }
            }
            else
            {
                DIAG_LOG_ERROR(g_rnc_diag_handle, ("None of the request handle matched with filter type"));
            }
            CORE_FreeSubtableSections(section_request_handle);
        }
        else
        {
            DIAG_LOG_ERROR(g_rnc_diag_handle, ("Request info not found from hsection is NULL"));
        }
        CORE_UnlockSISubTable(section_request_handle);
    }
    else
    {
        DIAG_LOG_ERROR(g_rnc_diag_handle, ("section_request_handle is NULL"));
    }
    DIAG_LOG_INFO(g_rnc_diag_handle, ("EXIT"));
}

/************************************************************************
 * @brief send the TMS section request
 *
 * @param[in] None
 *
 * @retval #RNC_MSG_STATUS_OK if successful,
 * @retval #RNC_MSG_STATUS_INVALID_HANDLE if the handle is invalid.
 *
 ************************************************************************/
static SYSTEM_STATUS EnableSectionRequest(void)
{
    SYSTEM_STATUS   return_status = RNC_MSG_STATUS_OK;
    uint8_t filtering_type = 0;
    DIAG_DECLARE_FUNCTION("EnableSectionRequest");
    DIAG_LOG_INFO(g_rnc_diag_handle, ("ENTER"));

    for(filtering_type = E_TMS_FILTERING_TYPE_UNIQUE; filtering_type<E_TMS_FILTERING_TYPE_LAST;filtering_type++)
    {
        if((GetSectionRequestStatus(filtering_type) == true )&& \
            (f_ldai_tms_request_info[filtering_type].tms_acq_request_sent != E_TMS_SECTION_STATE_REQ_SEND_SUCCESS) &&\
            (f_ldai_tms_request_info[filtering_type].request_handle_internal == LDAI_TMS_REQUEST_HANDLE_INVALID))
        {

            DIAG_LOG_INFO(g_rnc_diag_handle, ("tms acq is sending for filter type: %d",filtering_type));

            f_ldai_tms_request_info[filtering_type].tms_sect_filt_params.timeout = TMS_TIMEOUT_VAL;
            f_ldai_tms_request_info[filtering_type].tms_sect_filt_params.control = TMS_DEMUX_SECT_FILTER_CW_IS_CRC_REQUIRED;

            /*Fill TABLE ID*/
            f_ldai_tms_request_info[filtering_type].tms_sect_filt_params.value[TMS_FILTER_TABLE_ID_BYTE] = f_tms_table_id;
            f_ldai_tms_request_info[filtering_type].tms_sect_filt_params.mask[TMS_FILTER_TABLE_ID_BYTE] = 0xFFU;
            f_ldai_tms_request_info[filtering_type].tms_sect_filt_params.mode[TMS_FILTER_TABLE_ID_BYTE] = 0U;

            switch(filtering_type)
            {
                case E_TMS_FILTERING_TYPE_GLOBAL:
                    /*Fill global addressing type in section filter params*/
                    f_ldai_tms_request_info[filtering_type].tms_sect_filt_params.value[TMS_FILTER_ADDRESSING_BYTE] = TMS_FILTER_ADDRESS_TYPE_GLOBAL;
                    f_ldai_tms_request_info[filtering_type].tms_sect_filt_params.mask[TMS_FILTER_ADDRESSING_BYTE] = TMS_FILTER_ADDRESS_TYPE_MASK;
                    f_ldai_tms_request_info[filtering_type].tms_sect_filt_params.mode[TMS_FILTER_ADDRESSING_BYTE] = 0U;
                    break;
                case E_TMS_FILTERING_TYPE_PROFILE:
                    /*TODO-Not supported*/
                    break;
                case E_TMS_FILTERING_TYPE_UNIQUE:
                default:
                    /*Fill unique addressing type in section filter params*/
                    f_ldai_tms_request_info[filtering_type].tms_sect_filt_params.value[TMS_FILTER_ADDRESSING_BYTE] = TMS_FILTER_ADDRESS_TYPE_UNIQUE;
                    f_ldai_tms_request_info[filtering_type].tms_sect_filt_params.mask[TMS_FILTER_ADDRESSING_BYTE] = TMS_FILTER_ADDRESS_TYPE_MASK;
                    f_ldai_tms_request_info[filtering_type].tms_sect_filt_params.mode[TMS_FILTER_ADDRESSING_BYTE] = 0U;

                    DIAG_LOG_INFO(g_rnc_diag_handle, ("f_tms_table_id:%d f_tms_pid:%d uinque_id:%d ",
                        f_tms_table_id,f_tms_pid,f_ldai_tms_request_info[filtering_type].addressing.addressing.uniqueId.unique_id));

                    /*Fill unique ID in section filter params*/
                    EncodeUint32(&f_ldai_tms_request_info[filtering_type].tms_sect_filt_params.value[TMS_FILTER_ID_START_BYTE],
                                        f_ldai_tms_request_info[filtering_type].addressing.addressing.uniqueId.unique_id);

                    if(OK !=(memset_s(&f_ldai_tms_request_info[filtering_type].tms_sect_filt_params.mask[TMS_FILTER_ID_START_BYTE],
                        (TMS_DEMUX_MPEG_SECTION_FILTER_LENGTH - TMS_FILTER_ID_START_BYTE), 0xFF, TMS_FILTER_ID_NUM_MASK_BYTES)))
                    {
                        DIAG_LOG_ERROR(g_rnc_diag_handle, ("memset_s() is failing while setting unique filtering mask"));
                    }


                    if(OK !=(memset_s(&f_ldai_tms_request_info[filtering_type].tms_sect_filt_params.mode[TMS_FILTER_ID_START_BYTE],
                        (TMS_DEMUX_MPEG_SECTION_FILTER_LENGTH - TMS_FILTER_ID_START_BYTE), 0x00, TMS_FILTER_ID_NUM_MASK_BYTES)))
                    {
                        DIAG_LOG_ERROR(g_rnc_diag_handle, ("memset_s() is failing while setting unique filtering filter mode"));
                    }
                    break;
            }
            /*Store current TMS PID, which is used for filtering*/
            (void)RNC_UTILS_SetTMSPidValue(f_tms_pid);

            f_ldai_tms_request_info[filtering_type].request_handle_internal = (LDAI_TMS_REQUEST_HANDLE)CORE_EnableSISubTableBySectFiltParams(f_curr_common_xconn,
                                                                                                                  f_tms_pid,
                                                                                                                  f_tms_table_id,
                                                                                                                   &(f_ldai_tms_request_info[filtering_type].tms_sect_filt_params),
                                                                                                                  HandleSectionEvent);
            if(f_ldai_tms_request_info[filtering_type].request_handle_internal != NULL)
            {
                DIAG_LOG_INFO(g_rnc_diag_handle, ("Enable SI subtable triggered to core [type:%d] [req_handle:%u]",filtering_type,
                                                    (uint32_t) f_ldai_tms_request_info[filtering_type].request_handle_internal));
                *(f_ldai_tms_request_info[filtering_type].request_handle) =(uint32_t) f_ldai_tms_request_info[filtering_type].request_handle_internal;
                f_ldai_tms_request_info[filtering_type].tms_acq_request_sent = E_TMS_SECTION_STATE_REQ_SEND_SUCCESS;
                f_tms_current_section_state = E_TMS_SECTION_STATE_REQ_RUNNING;
            }
            else
            {
                f_ldai_tms_request_info[filtering_type].tms_acq_request_sent = E_TMS_SECTION_STATE_REQ_SEND_FAILED;
                return_status = RNC_MSG_STATUS_INVALID_HANDLE;
            }
        }
    }
    EXT_API_RET("LDAI_TMS","EnableSectionRequest",return_status);
    return return_status;
}

/************************************************************************
 * @brief destroy the already running section requests
 *
 * @param[in] None
 *
 * @retval #RNC_MSG_STATUS_OK if successful,
 * @retval #RNC_MSG_STATUS_FAILURE if the handle is invalid.
 *
 ************************************************************************/
static void DisableSectionrequest(void)
{
    TMS_FILTERING_TYPE filtering_type = 0;

    DIAG_DECLARE_FUNCTION("DisableSectionrequest");
    DIAG_LOG_INFO(g_rnc_diag_handle, ("ENTER"));

    for(filtering_type = E_TMS_FILTERING_TYPE_UNIQUE; filtering_type<E_TMS_FILTERING_TYPE_LAST;filtering_type++)
    {
        if(f_ldai_tms_request_info[filtering_type].request_handle_internal != LDAI_TMS_REQUEST_HANDLE_INVALID)
        {
            DIAG_LOG_INFO(g_rnc_diag_handle, ("Disable SI subtable triggered to core [type:%d] [req_handle:%u]",filtering_type,
                                                    (uint32_t)f_ldai_tms_request_info[filtering_type].request_handle_internal));
            CORE_DisableSISubTable(f_ldai_tms_request_info[filtering_type].request_handle_internal);
            f_ldai_tms_request_info[filtering_type].request_handle_internal = LDAI_TMS_REQUEST_HANDLE_INVALID;
        }
        f_ldai_tms_request_info[filtering_type].tms_acq_request_sent = E_TMS_SECTION_STATE_REQ_NOT_SENT;
    }
    DIAG_LOG_INFO(g_rnc_diag_handle, ("EXIT"));
}

/************************************************************************
 * @brief Handle common xconn events triggered from xcon creation/destroy
 *
 * @param[in] common_xconn common xconn value
 *
 * @retval  None
 *
 ************************************************************************/
static void HandleCommonXConnEvent(uint32_t common_xconn)
{
    SYSTEM_STATUS   return_status = RNC_MSG_STATUS_OK;
    bool is_req_failed = false;

    DIAG_DECLARE_FUNCTION("HandleCommonXConnEvent");
    DIAG_LOG_INFO(g_rnc_diag_handle, ("ENTER"));

    DIAG_LOG_INFO(g_rnc_diag_handle, ("f_curr_common_xconn =%d common_xconn=%d f_tms_current_section_state:%d",
                                        f_curr_common_xconn , common_xconn,f_tms_current_section_state));
    /*  if common_xconn is invalid, it means the current common xconnection is getting closed.
        so if there are any active sessions, they should be closed
     */
    if(common_xconn == XCONNECTION_INVALID)
    {
        f_curr_common_xconn  = XCONNECTION_INVALID;
        if (f_tms_current_section_state == E_TMS_SECTION_STATE_REQ_IDLE)
        {
            /* client is not yet created. */
            DIAG_LOG_INFO(g_rnc_diag_handle, (" Ignore common xconn event as MHC client is not yet created"));
        }
        else if ((f_tms_current_section_state == E_TMS_SECTION_STATE_REQ_RESUMING) ||
                 (f_tms_current_section_state == E_TMS_SECTION_STATE_REQ_RUNNING))
        {
            /* common xconn is destroyed, so suspend TMS section request */
            DisableSectionrequest();
            DIAG_LOG_INFO(g_rnc_diag_handle, ("Section request Suspended"));
            f_tms_current_section_state = E_TMS_SECTION_STATE_REQ_SUSPEND;
        }
        else
        {
            /*Do not remove this else. Nothing to do in this case*/
        }
    }
    /*  check if we have got a new common_xconn and current common_xconn is invalid.
        It means that a new common xconnection is getting created.
     */
    else if(( (f_curr_common_xconn != common_xconn) && (f_curr_common_xconn  == XCONNECTION_INVALID)) ||\
        ( (is_req_failed = AnySectionRequestFailed()) == true))
    {
        f_curr_common_xconn  = common_xconn;

        if (f_tms_current_section_state == E_TMS_SECTION_STATE_REQ_IDLE || is_req_failed == true)
        {
            /* Add new TMS section request */
            return_status =EnableSectionRequest();
        }
        else if (f_tms_current_section_state == E_TMS_SECTION_STATE_REQ_SUSPEND)
        {
            f_tms_current_section_state = E_TMS_SECTION_STATE_REQ_RESUMING;
            return_status = EnableSectionRequest();
            if (return_status == RNC_MSG_STATUS_OK)
            {
                DIAG_LOG_INFO(g_rnc_diag_handle, ("Section request Resuming"));
            }
        }
        else
        {
            /*  In this scenario, common XConn is available but there is no section request received.
                Request will send when RNC trigger the section request .
             */
        }
    }
    /*  check if we have got a new common_xconn and current common_xconn is valid.
        It means that a common xconnection is changing without being destroyed (may happen during channel change during background recording usecase.
        Here we try to resume session if it is suspend state.
     */
    else if(f_curr_common_xconn  != common_xconn)
    {
        f_curr_common_xconn = common_xconn;

        if (f_tms_current_section_state == E_TMS_SECTION_STATE_REQ_SUSPEND)
        {
            f_tms_current_section_state = E_TMS_SECTION_STATE_REQ_RESUMING;
            return_status = EnableSectionRequest();
            if (return_status == RNC_MSG_STATUS_OK)
            {
                DIAG_LOG_INFO(g_rnc_diag_handle, ("Section request Resuming"));
            }
        }
        else if ( (f_tms_current_section_state == E_TMS_SECTION_STATE_REQ_RESUMING) ||
                  (f_tms_current_section_state == E_TMS_SECTION_STATE_REQ_RUNNING) )
        {
            /*  ToDo
                Do we require to assign xconnection to the running session in such case?
             */
        }
        else
        {
            /*Do not remove this else. Nothing to do in this case*/
        }
    }
    DIAG_LOG_INFO(g_rnc_diag_handle, ("EXIT"));
}

/************************************************************************
 * @brief Handle Signal state events
 *
 * @param[in] xconn common xconn
 * @param[in] signal_status locking status LOCKED/NOT LOCKED
 *
 * @retval None
 *
 ************************************************************************/
static void HandleSignalStatusEvent(uint32_t xconn_received,TMS_SIGNAL_STATUS signal_status)
{
    SYSTEM_STATUS   return_status = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("HandleSignalStatusEvent");
    DIAG_LOG_INFO(g_rnc_diag_handle, ("ENTER"));

    DIAG_LOG_INFO(g_rnc_diag_handle, ("f_curr_common_xconn:%d xconn:%d signal_status:%d f_tms_current_section_state:%d"
                                        ,f_curr_common_xconn,xconn_received,signal_status,f_tms_current_section_state));
    /* act only if the signal status event is for common xconn */
    if(f_curr_common_xconn == xconn_received)
    {
        /*  if we get signal lock on common xconn and the session is supend state,
            resume the session
         */
        if( (signal_status == TMS_SIGNAL_STATUS_LOCKED) &&
            (f_tms_current_section_state == E_TMS_SECTION_STATE_REQ_SUSPEND)
          )
        {
            f_tms_current_section_state = E_TMS_SECTION_STATE_REQ_RESUMING;
            return_status = EnableSectionRequest();
            if (return_status == RNC_MSG_STATUS_OK)
            {
                DIAG_LOG_INFO(g_rnc_diag_handle, ("Section request Resuming"));
            }
        }

        /*  if signal is lost on common xconn and the session is running state,
            suspend the session
         */
        else if ( (signal_status == TMS_SIGNAL_STATUS_NOT_LOCKED) &&
                  ((f_tms_current_section_state == E_TMS_SECTION_STATE_REQ_RESUMING) ||
                    (f_tms_current_section_state == E_TMS_SECTION_STATE_REQ_RUNNING))
                )
        {
            DisableSectionrequest();
            DIAG_LOG_INFO(g_rnc_diag_handle, ("Section request Suspended"));
            f_tms_current_section_state = E_TMS_SECTION_STATE_REQ_SUSPEND;
        }
    }
    DIAG_LOG_INFO(g_rnc_diag_handle, ("EXIT"));
}

/************************************************************************
 * @brief get section request received status by filtering type
 *
 * @param[in] None
 *
 * @retval TRUE - Request received
 * @retval FALSE - Request not received
 *
 ************************************************************************/
static bool GetSectionRequestStatus(TMS_FILTERING_TYPE filtering_type)
{
    DIAG_DECLARE_FUNCTION("GetSectionRequestStatus");
    DIAG_LOG_INFO(g_rnc_diag_handle, ("tms acq request received for filtering_type %d is %d",filtering_type,f_ldai_tms_request_info[filtering_type].tms_acq_request_received));
    return (f_ldai_tms_request_info[filtering_type].tms_acq_request_received);
}

/************************************************************************
 * @brief get filter type by using section request handle
 *
 * @param[in] request_handle section request handle
 *
 * @retval Filtering Type - TMS_FILTERING_TYPE
 *
 ************************************************************************/
static TMS_FILTERING_TYPE GetFilterTypeByRequestHandle(LDAI_TMS_REQUEST_HANDLE request_handle)
{
    TMS_FILTERING_TYPE filtering_type = E_TMS_FILTERING_TYPE_UNDEF,
                    filter_count = E_TMS_FILTERING_TYPE_UNDEF;
    DIAG_DECLARE_FUNCTION("GetFilterTypeByRequestHandle");
    DIAG_LOG_INFO(g_rnc_diag_handle, ("ENTER"));

    for(filter_count = E_TMS_FILTERING_TYPE_UNIQUE; filter_count<E_TMS_FILTERING_TYPE_LAST;filter_count++)
    {
        if(request_handle == f_ldai_tms_request_info[filter_count].request_handle_internal)
        {
            filtering_type = filter_count;
            break;
        }
    }
    DIAG_LOG_INFO(g_rnc_diag_handle, ("Request handle matched with filter type %d",filtering_type));
    DIAG_LOG_INFO(g_rnc_diag_handle, ("EXIT"));
    return filtering_type;
}

/************************************************************************
 * @brief get any section request is pending
 *
 * @param[in] None
 *
 * @retval TRUE - Request is failed
 * @retval FALSE - Request is not failed
 *
 ************************************************************************/
static bool AnySectionRequestFailed(void)
{
    TMS_FILTERING_TYPE filtering_type = E_TMS_FILTERING_TYPE_UNDEF;
    bool is_request_failed = false;
    DIAG_DECLARE_FUNCTION("AnySectionRequestFailed");
    DIAG_LOG_INFO(g_rnc_diag_handle, ("ENTER"));

    for(filtering_type = E_TMS_FILTERING_TYPE_UNIQUE; filtering_type<E_TMS_FILTERING_TYPE_LAST;filtering_type++)
    {
        if( (f_ldai_tms_request_info[filtering_type].tms_acq_request_received == true) &&\
            (f_ldai_tms_request_info[filtering_type].tms_acq_request_sent == E_TMS_SECTION_STATE_REQ_SEND_FAILED) )
        {
            DIAG_LOG_INFO(g_rnc_diag_handle, ("tms acq request sent status is failed for filtering_type %d",filtering_type));
            is_request_failed = true;
            break;
        }
    }
    DIAG_LOG_INFO(g_rnc_diag_handle, ("EXIT"));
    return is_request_failed;
}
/************************************************************************
 * @brief reset request information
 *
 * @param[in] None
 *
 * @retval TRUE - None
 *
 ************************************************************************/
static void ResetRequestInfo(void)
{
    TMS_FILTERING_TYPE filtering_type = E_TMS_FILTERING_TYPE_UNDEF;
    DIAG_DECLARE_FUNCTION("ResetRequestInfo");
    DIAG_LOG_INFO(g_rnc_diag_handle, ("ENTER"));

    for(filtering_type = E_TMS_FILTERING_TYPE_UNIQUE; filtering_type<E_TMS_FILTERING_TYPE_LAST;filtering_type++)
    {
        if(OK !=(memset_s(&f_ldai_tms_request_info[filtering_type], sizeof(LDAI_TMS_REQUEST_INFO), 0, sizeof(LDAI_TMS_REQUEST_INFO))))
        {
            DIAG_LOG_ERROR(g_rnc_diag_handle, ("memset_s() is failing while resetting TMS section request info"));
        }
    }
    DIAG_LOG_INFO(g_rnc_diag_handle, ("Reset request info done"));
    DIAG_LOG_INFO(g_rnc_diag_handle, ("EXIT"));
}

#ifdef FEATURE_DAI_SDK
/************************************************************************
 * @brief Based SCD connection events handle TMS section request handling
 *
 * @param[in] xconn_received - SCD xconn
 * @param[in] notification - SCD connectiion event
 * @param[in] tms_pid - TMS pid
 *
 * @retval TRUE - None
 *
 ************************************************************************/
static void HandleSCDNotification(unsigned long xconn_received,
                                    SVM_LDAI_SCD_NOTIFICATION notification,
                                    uint16_t tms_pid)

{
    DIAG_DECLARE_FUNCTION("HandleSCDNotification");

    DIAG_LOG_INFO(g_rnc_diag_handle, ("ENTER"));

    DIAG_LOG_INFO(g_rnc_diag_handle, ("Xconn:%u Notification:%u tms_pid:%x",xconn_received,notification,tms_pid));

    f_curr_common_xconn = xconn_received;

    switch(notification)
    {
        /*Start TMS section request*/
        case SVM_LDAI_SCD_CONNECTION_RUNNING:
            if((tms_pid != SVM_LDAI_INVALID_TMS_PID) &&\
              ((f_tms_current_section_state == E_TMS_SECTION_STATE_REQ_IDLE) ||(f_tms_current_section_state == E_TMS_SECTION_STATE_REQ_DISABLED)))
            {
                f_tms_pid = tms_pid;
                if(RNC_MSG_STATUS_OK == EnableSectionRequest())
                {
                    f_tms_current_section_state = E_TMS_SECTION_STATE_REQ_ENABLED;
                    DIAG_LOG_INFO(g_rnc_diag_handle, ("TMS section request Enabled"));
                }
                else
                {
                    DIAG_LOG_ERROR(g_rnc_diag_handle, ("TMS section request failed"));
                }
            }
            else
            {
                DIAG_LOG_ERROR(g_rnc_diag_handle, ("Invalid TMS PID. Could not make TMS section request [state:%d]",f_tms_current_section_state));
            }
            break;

        /*Stop TMS section request*/
        case SVM_LDAI_SCD_CONNECTION_STOPPED:
        case SVM_LDAI_SCD_CONNECTION_DESTROYED:
            if(f_tms_current_section_state == E_TMS_SECTION_STATE_REQ_ENABLED)
            {
                f_tms_pid = tms_pid;
                f_tms_current_section_state = E_TMS_SECTION_STATE_REQ_DISABLED;
                DisableSectionrequest();
                DIAG_LOG_INFO(g_rnc_diag_handle, ("TMS section request Disabled"));
            }
            else
            {
                DIAG_LOG_INFO(g_rnc_diag_handle, ("TMS section request not enabled"));
            }
            break;

        /*Restart TMS section request, whenever TMS PID change happens*/
        case SVM_LDAI_SCD_CONNECTION_PMT_UPDATE:
            if(f_tms_pid != tms_pid)
            {
                if(f_tms_current_section_state == E_TMS_SECTION_STATE_REQ_ENABLED)
                {
                    /*Stop TMS section request*/
                    f_tms_current_section_state = E_TMS_SECTION_STATE_REQ_DISABLED;
                    DisableSectionrequest();
                    DIAG_LOG_INFO(g_rnc_diag_handle, ("TMS section request Disabled"));
                }

                if((f_tms_current_section_state == E_TMS_SECTION_STATE_REQ_DISABLED)||\
                    (f_tms_current_section_state == E_TMS_SECTION_STATE_REQ_IDLE))
                {
                    /*Start TMS section request*/
                    f_tms_pid = tms_pid;
                    if(RNC_MSG_STATUS_OK == EnableSectionRequest())
                    {
                        f_tms_current_section_state = E_TMS_SECTION_STATE_REQ_ENABLED;
                        DIAG_LOG_INFO(g_rnc_diag_handle, ("TMS section request Enabled"));
                    }
                    else
                    {
                        DIAG_LOG_ERROR(g_rnc_diag_handle, ("TMS section request failed"));
                    }
                }
            }
            else
            {
                DIAG_LOG_INFO(g_rnc_diag_handle, ("Received same TMS PID"));
            }
            break;

        default:
            DIAG_LOG_WARN(g_rnc_diag_handle, ("Invalid SCD notification event"));
            break;
    }
    DIAG_LOG_INFO(g_rnc_diag_handle, ("EXIT"));
}
/**************************************************************************/
#endif

/************************************************************************
 * @brief Based on IRIS Data connection events, handle TMS section request
 *
 * @param[in] xconn_received - SCD xconn
 * @param[in] notification - SCD connectiion event
 * @param[in] tms_pid - TMS pid
 *
 * @retval TRUE - None
 *
 ************************************************************************/
void Data_NotifyTMSSection(unsigned long xconn_received,
                           TMS_STATUS status,
                           uint16_t tms_pid)

{
    DIAG_DECLARE_FUNCTION("Data_NotifyTMSSection");

    DIAG_LOG_INFO(g_rnc_diag_handle, ("ENTER"));

    DIAG_LOG_MIL(g_rnc_diag_handle, ("Xconn:%u status:%u tms_pid:%x",xconn_received,status,tms_pid));

    f_curr_common_xconn = xconn_received;

    switch(status)
    {
        /*Start TMS section request*/
        case TMS_STATUS_START:
            if((tms_pid != LDAI_INVALID_TMS_PID) &&\
              ((f_tms_current_section_state == E_TMS_SECTION_STATE_REQ_IDLE) ||(f_tms_current_section_state == E_TMS_SECTION_STATE_REQ_DISABLED)))
            {
                /*Update TMS PID, which is received from PMT*/
                f_tms_pid = tms_pid;

                if(RNC_MSG_STATUS_OK == EnableSectionRequest())
                {
                    f_tms_current_section_state = E_TMS_SECTION_STATE_REQ_ENABLED;
                    DIAG_LOG_INFO(g_rnc_diag_handle, ("TMS section request Enabled"));
                }
                else
                {
                    DIAG_LOG_ERROR(g_rnc_diag_handle, ("TMS section request failed"));
                }
            }
            else
            {
                DIAG_LOG_ERROR(g_rnc_diag_handle, ("Invalid TMS PID. Could not make TMS section request [state:%d]",f_tms_current_section_state));
            }
            break;

        /*Stop TMS section request*/
        case TMS_STATUS_STOP:
            if(f_tms_current_section_state == E_TMS_SECTION_STATE_REQ_ENABLED)
            {
                /*Update TMS PID, which is received from PMT*/
                f_tms_pid = tms_pid;

                f_tms_current_section_state = E_TMS_SECTION_STATE_REQ_DISABLED;
                DisableSectionrequest();
                DIAG_LOG_INFO(g_rnc_diag_handle, ("TMS section request Disabled"));
            }
            else
            {
                DIAG_LOG_INFO(g_rnc_diag_handle, ("TMS section request not enabled"));
            }
            break;


        default:
            DIAG_LOG_WARN(g_rnc_diag_handle, ("Invalid SCD notification event"));
            break;
    }
    DIAG_LOG_INFO(g_rnc_diag_handle, ("EXIT"));
}
/**************************************************************************/

