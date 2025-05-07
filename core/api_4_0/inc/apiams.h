/*****************************************************************************
*  Copyright (c) 2005  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    :  CORE  AMS interface for applications.
*  File Name           :  apiams.h
*  Author              :  John Pocock
*  Originated          :  21-10-2005
*
*  Description         :  AMS API datatypes and function prototypes.
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

/*! \file apiams.h
 *  \brief AMS API datatypes and function prototypes.
 *
 */

/*! \ingroup apiams_events
 * @{
 */

#define AMS_EVENT_APP_TRIGGER      (USHORT)(1)      /*!<  AMS event app trigger */
#define AMS_EVENT_APP_LOADED       (USHORT)(2)      /*!<  AMS event app loaded */
#define AMS_EVENT_APP_UNLOADED     (USHORT)(3)      /*!<  AMS event app unloaded */
#define AMS_EVENT_APP_PRIVATE_DATA (USHORT)(4)      /*!<  AMS event app private data */
#define AMS_EVENT_COMPONENT_PRIVATE_DATA    (USHORT)(5)     /*!<  AMS event component private data */
#define AMS_EVENT_VOD_PURCHASE              (USHORT)(6)     /*!<  AMS event VOD purchase */
#define AMS_EVENT_VOD_BOOKING               (USHORT)(7)     /*!<  AMS event VOD booking */
#define AMS_EVENT_VOD_DOWNLOAD              (USHORT)(8)     /*!<  AMS event VOD download */
#define AMS_EVENT_BOOTUP                    (USHORT)(9)     /*!<  AMS event BOOTUP */
/*! @}  */


/*! \ingroup apiams_errors
 * @{
 */

/*	Application Error Code Definitions */
#define AMS_ERROR_NONE                   (USHORT)(0)        /*!<  AMS error none */
#define AMS_ERROR_UNKNOWN                (USHORT)(1)        /*!<  AMS error unknown */
#define AMS_ERROR_NO_MEMORY_LEFT         (USHORT)(2)        /*!<  AMS error no memory left */
#define AMS_ERROR_JAVASCRIPT             (USHORT)(3)        /*!<  AMS error javascript */
#define AMS_ERROR_FILE_NOT_FOUND         (USHORT)(4)        /*!<  AMS error file not found */
#define AMS_ERROR_FILE_OPEN_ERROR        (USHORT)(5)        /*!<  AMS error file open error */
#define AMS_ERROR_HTML_TAG_ERROR         (USHORT)(6)        /*!<  AMS error HTML tag error */
#define AMS_ERROR_HTTP_BAD_REQUEST       (USHORT)(7)        /*!<  AMS error HTTP bad request */
#define AMS_ERROR_HTTP_ACCESS_FORBIDDEN  (USHORT)(8)        /*!<  AMS error HTTP access forbidden */
#define AMS_ERROR_HTTP_CONTENT_NOT_FOUND (USHORT)(9)        /*!<  AMS error HTTP content not found */
#define AMS_ERROR_HTTP_CONTENT_GONE      (USHORT)(10)       /*!<  AMS error HTTP content gone */
#define AMS_ERROR_HTTP_SERVER_ERROR      (USHORT)(11)       /*!<  AMS error HTTP server error */
/*! @}  */


/*! \ingroup apiams_app_data
 * @{
 */

/* Application component id */
#define AMS_APP_DATA_COMPONENT_NONE             (ULONG)0    /*!<  None */
#define AMS_APP_DATA_COMPONENT_EPG              (ULONG)1    /*!<  EPG component */
#define AMS_APP_DATA_COMPONENT_INTERACTIVE      (ULONG)2    /*!<  Interactive component */
/*! @}  */


/*! \brief  VOD download status */
typedef enum
{
    VOD_DOWNLOAD_STARTED,               /* download started */
    VOD_DOWNLOAD_STOPPED,               /* download stopped */
    VOD_DOWNLOAD_COMPLETED              /* download completed */
}VOD_DOWNLOAD_STATUS;


/*! \brief  VOD download completion status */
typedef enum
{
    VOD_DOWNLOAD_COMPLETION_INVALID,    /* download completion invalid status */
    VOD_DOWNLOAD_COMPLETION_SUCCESS,    /* download completion invalid status */
    VOD_DOWNLOAD_COMPLETION_FAILURE     /* download completion invalid status */
}VOD_DOWNLOAD_COMPLETION_STATUS;


/*! \brief  VOD download stop reasons */
typedef enum
{
    VOD_DOWNLOAD_STOP_INVALID,          /* invalid reason */
    VOD_DOWNLOAD_USER_STOPPED,          /* user stopped download */
    VOD_DOWNLOAD_SYSTEM_STOPPED         /* system stopped download */
}VOD_DOWNLOAD_STOP_REASON;


/*! \brief  log AMS VOD download data corresponding to AMS_EVENT_VOD_DOWNLOAD event */
typedef struct tag_ams_vod_download
{
    ULONG xtv_program_id;           /* Xcatalog program ID */
    VOD_DOWNLOAD_STATUS download_status;                /* VOD download status */
    VOD_DOWNLOAD_COMPLETION_STATUS completion_status;   /* VOD download completion status */
    VOD_DOWNLOAD_STOP_REASON stop_reason;               /* VOD download stop reason */
}AMS_VOD_DOWNLOAD_DATA;


/*! \brief  log AMS VOD booking event data corresponding to AMS_EVENT_VOD_BOOKING event */
typedef struct tag_ams_vod_booking
{
    ULONG xtv_program_id;           /* Xcatalog program ID */
    ULONG classification_id;        /* Classification ID for the asset */
    ULONG offer_id;                 /* Offer ID for the asset */
}AMS_VOD_BOOKING_DATA;

/*! \brief  log AMS VOD purchase data corresponding to AMS_EVENT_VOD_PURCHASE event */
typedef enum
{
    VOD_PURCHASE_SUCCESS,
    VOD_PURCHASE_FAILED
}VOD_PURCHASE_STATUS;

/*! \brief  log AMS purchase event data corresponding to AMS_EVENT_VOD_PURCHASE event */
typedef struct tag_ams_purchase_event
{
    ULONG offer_id;                         /* offer id */
    VOD_PURCHASE_STATUS purchase_status;    /* Purchase status */
}AMS_PURCHASE_EVENT_DATA;

/*! \brief post AMS reboot event data corresponding to AMS_EVENT_BOOTUP event */
typedef enum
{
    REBOOT_REASON_REGULAR,         /* Regular reboot case*/
    REBOOT_REASON_AUTOMATIC        /* Periodic reboot case*/
}REBOOT_REASON;

/*! \brief  log AMS bootup event data */
typedef struct _tag_ams_bootup_event
{
    REBOOT_REASON reboot_reason;
}AMS_BOOTUP_EVENT_DATA;

/*! \brief  log data corresponds to AMS_EVENT_COMPONENT_PRIVATE_DATA event */
typedef struct tag_ams_component_private_data
{
    UBYTE       component_id;       /* Component id. Any one of the AMS_APP_DATA* constants */
    UBYTE       data_usage_type;    /* Data type */
    USHORT      data_size;          /* Data size. max size is AMS_MAX_COMPONENT_PRIVATE_DATA_SIZE */
    UBYTE       *data;              /* Private data */
}AMS_COMPONENT_PRIVATE_DATA;


/*! \brief  AMS log data */
typedef union tag_ams_log_data
{
    AMS_COMPONENT_PRIVATE_DATA  *component_private_data;    /* log data corresponds to AMS_EVENT_COMPONENT_PRIVATE_DATA event */
    AMS_VOD_DOWNLOAD_DATA       *vod_download_data;         /* log data corresponds to AMS_EVENT_VOD_DOWNLOAD */
    AMS_VOD_BOOKING_DATA        *vod_booking_data;          /* log data corresponds to AMS_EVENT_VOD_BOOKING */
    AMS_PURCHASE_EVENT_DATA     *purchase_event_data;       /* log data corresponds to AMS_EVENT_VOD_PURCHASE */
    AMS_BOOTUP_EVENT_DATA       *bootup_event_data;         /* log data corresponds to AMS_EVENT_BOOTUP */
}AMS_LOG_DATA;



/*! \ingroup apiams_functions
 * @{
 */

/******************************************************************************
 * Function: APILogAMSInteractiveEvent
 ******************************************************************************/
 /*!
 *
 * \brief      .        Logs an event with the AMS engine for a particular
 *                      interactive application.
 *
 * \param[in]  .        ULONG app_id,
 *
 * \param[in]  .        ULONG provider_id,
 *
 * \param[in]  .        USHORT event_type,
 *
 * \param[in]  .        UBYTE *data,
 *
 * \param[in]  .        USHORT data_length
 *
 * \return     .        OK      on success
 *                      Error       on failure
 *                      ILLEGAL_PARAMETER       NULL pointer for data (if event type
 *                                              expects data content).
 ******************************************************************************/
STATUS APILogAMSInteractiveEvent(ULONG app_id,
                                 ULONG provider_id,
                                 USHORT event_type,
                                 UBYTE *data,
                                 USHORT data_length);



/******************************************************************************
 * Function: APILogInteractiveEvent
 ******************************************************************************/
 /*!
 *
 * \brief      .        This is called by the interactive components to log an interactive
 *                      event.  This functionality is AMS_Phase 2.
 *
 * \param[in]  .        appId - Interactive application ID. 2 byte hexadecimal value
 *
 * \param[in]  .        flags - Flags. Numeric value in the range 0 - 255 (1 byte hexadecimal value)
 *
 * \param[in]  .        data - Data to log. Array of bytes (up to 8 bytes in length)
 *
 * \param[in]  .        dataLength - Length of data to log
 *
 * \param[in]  .        extended_info - Extra information if req'd
 *                                      Calls AMS_Event, so modifies variables in logger scope.
 *
 * \return     .        OK - Operation OK
 *                      ERROR - Operation failed
 *
 ******************************************************************************/
STATUS APILogInteractiveEvent(USHORT app_id, UBYTE flags, UBYTE *data, UBYTE data_length, TAG extended_info);


/******************************************************************************
 * Function: APILogAMSData
 ******************************************************************************/
 /*!
 *
 * \brief      .        API for AMS data logging by other components
 *
 * \param[in]  .        event_type - event type
 *
 * \param[in]  .        log_data - Data corresponds to the event type
 *
 * \return     .        OK - Operation OK
 *                      ERROR - Operation failed
 *
 ******************************************************************************/
STATUS APILogAMSData(USHORT event_type, AMS_LOG_DATA *log_data);

/******************************************************************************
 * Function: APIAMSImmediateCallback
 ******************************************************************************/
 /*!
 *
 * \brief      .        API for AMS Immediate callback
 *
 * \return     .        OK - Operation OK
 *                      ERROR - Operation failed
 *
 ******************************************************************************/
STATUS APIAMSImmediateCallback(void);
/*! @}  */


