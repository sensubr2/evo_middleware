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

/*! @}  */


