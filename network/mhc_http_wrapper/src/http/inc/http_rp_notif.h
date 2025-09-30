/* Internal definitions for HTTP Return Path notifications */


/* This enum is the one defined in http_api_rp.h (renamed) */

typedef enum HTTP_RP_Event_t
{
    HTTP_RP_EVENT_UNDEF = 0,              /*!< @brief  */
    HTTP_RP_EVENT_RESOLVING_NAME,         /*!< @brief  */
    HTTP_RP_EVENT_NAME_RESOLVED,          /*!< @brief  */
    HTTP_RP_EVENT_CONNECTING_TO_SERVER,   /*!< @brief  */
    HTTP_RP_EVENT_CONNECTED_TO_SERVER,    /*!< @brief  */
    HTTP_RP_EVENT_SENDING_REQUEST,        /*!< @brief  */
    HTTP_RP_EVENT_REQUEST_SENT,           /*!< @brief  */
    HTTP_RP_EVENT_RECEIVED_HEADER,        /*!< @brief  */
    HTTP_RP_EVENT_RECEIVED_DATA,          /*!< @brief  */
    HTTP_RP_EVENT_ERROR,                  /*!< @brief  */
    HTTP_RP_EVENT_LAST_VALUE              /*!< @brief  */
} HTTP_RP_Event_t;


void HTTP_RP_NotificationCB(void *, HTTP_RP_Event_t);

