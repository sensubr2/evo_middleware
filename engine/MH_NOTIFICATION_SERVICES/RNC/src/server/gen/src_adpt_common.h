/*
Copyright (c) NDS Limited 2006

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#ifndef SRC_ADPT_COMMON_H_
#define SRC_ADPT_COMMON_H_

#include "system_common.h"

#include "rnc_mt.h"
#include "rnc_cfg.h"

/** @cond PRIVATE_API */

#define RNC_SRC_ADPT_MAX_SERVER_NAME_LEN            (50)
#define RNC_MSG_DELIVERED_VIA_NON_MPEG_MECHANISM    (0x00000000u)
#define RNC_MSG_DELIVERED_VIA_MPEG_MECHANISM        (0x000000A5u)
#define RNC_MSG_DELIVERED_VIA_FORWARDER             (0x0000005Au)
#define URI_MAX_LEN                                 (256)
#define RNC_HTTP_USER_AGENT_NAME                    "NDS_MHF"
#define IP_XMPP_TMS_NS                              "http://tms.cisco.com/1.1"
#define MAX_IP_CLIENTS                              (4u)

/** @brief RNC source adapter notification status type. */
typedef enum RNC_ADPTR_NFY_TYPE_tag
{
    E_RNC_ADPTR_NFY_TYPE_UNDEF = 0, /*!< @brief undef  notification type*/
    E_RNC_ADPTR_NFY_TYPE_NETWORK = 1, /*!< @brief notification type network */
    E_RNC_ADPTR_NFY_TYPE_STBID = 2, /*!< @brief notification type STB id*/
    E_RNC_ADPTR_NFY_TYPE_CARD_ID_CLOSE_FILTERING = 3, /*!< @brief notification type Card id close filtering*/
    E_RNC_ADPTR_NFY_TYPE_CARD_ID_OPEN_FILTERING = 4, /*!< @brief notification type Card id open filtering*/
    E_RNC_ADPTR_NFY_TYPE_SCMS_ID_CLOSE_FILTERING = 5, /*!< @brief notification type SCMS_ID close filtering*/
    E_RNC_ADPTR_NFY_TYPE_SCMS_ID_OPEN_FILTERING = 6, /*!< @brief notification type SCMS_ID open filtering*/
    E_RNC_ADPTR_NFY_TYPE_ON_DEMAND_URL = 7, /*!< @brief notification On Demand server URL*/
    E_RNC_ADPTR_NFY_TYPE_ON_DEMAND_SRV_CONNECTION_FAILED = 8, /*!< @brief The on demand server connection failed -- report to PANORAMA*/
    E_RNC_ADPTR_NFY_TYPE_TERMINATE = 9, /*!< @brief The on plugin will be terminate*/
    E_RNC_ADPTR_NFY_TYPE_TERMINATE_2 = 10, /*!< @brief The on plugin will be terminate (no waiting)*/
    E_RNC_ADPTR_NFY_TYPE_EXTERNAL_PORT = 11, /*!< @brief The external port*/
    E_RNC_ADPTR_NFY_TYPE_TOKEN = 12, /*!< @brief The message token for ack*/
    E_RNC_ADPTR_NFY_TYPE_SERVER_ADDRESS = 13, /*!< @brief The message global token*/
    E_RNC_ADPTR_NFY_TYPE_ERROR = 14, /*!< @brief notification error*/
    E_RNC_ADPTR_NFY_TYPE_DELIVERY_CHANNELS = 15, /*!< @brief notification type delivery channels status updated*/
    E_RNC_ADPTR_NFY_TYPE_XMPP_CONFIGURATION = 16, /*!< @brief XXMPP Configuraiton from SPM (Connection manager URL and etc)*/
    E_RNC_ADPTR_NFY_TYPE_RE_REGISTRATION = 17, /*!< @brief request password for XXMPP */
    E_RNC_ADPTR_NFY_TYPE_PLS_GET_MSGS = 18, /*!< @brief request GET after logon */
    E_RNC_ADPTR_NFY_TYPE_XMPP_PASSWORD = 19, /*!< @brief response password for XXMPP */
    E_RNC_ADPTR_NFY_TYPE_XMPP_JID = 20, /*!< @brief response JID for XXMPP */
    E_RNC_ADPTR_NFY_TYPE_TIME_AVAILABLE = 21, /*!< @brief time available */
    E_RNC_ADPTR_NFY_COMMUNICATION_TIMEOUT = 22, /*!< @brief notification type communication time out*/
    E_RNC_ADPTR_NFY_TYPE_STB_ID_STR = 23, /*!< @brief notification type STB id str*/
    E_RNC_ADPTR_NFY_TYPE_SIGNAL = 24, /*!< @brief notification type signal*/
    E_RNC_ADPTR_NFY_TYPE_ADD_FORWARDED_MSG = 25, /*!< @brief notification type add forwarded message*/
    E_RNC_ADPTR_NFY_TYPE_ADD_IP_CLIENT_FOR_FORWARD = 26,
    E_RNC_ADPTR_NFY_TYPE_REMOVE_IP_CLIENT_FROM_FORWARD = 27,
    E_RNC_ADPTR_NFY_TYPE_MSG_TO_FORWARDER = 28, /*!< @brief notification type forward message*/
    E_RNC_ADPTR_NFY_TYPE_SUBSCRIBER_ID_OPEN_FILTERING = 29, /*!< @brief notification type SUBSCRIBER_ID open filtering*/
    E_RNC_ADPTR_NFY_TYPE_SUBSCRIBER_ID_CLOSE_FILTERING = 30, /*!< @brief notification type SUBSCRIBER_ID close filtering*/
    E_RNC_ADPTR_NFY_TYPE_LAST /*!< @brief last notification type*/
} RNC_ADPTR_NFY_TYPE;

/** @brief RNC source adapter notification value. */
typedef void* RNC_ADPTR_NFY_VAL;

typedef struct RNC_ADPTR_NFY_TAG
{
    RNC_ADPTR_NFY_TYPE type;
    RNC_ADPTR_NFY_VAL val;
}RNC_ADPTR_NFY;

#define  RNC_NETWORK_NOT_CONNECTED    false /*!< @brief network not connected */
#define  RNC_NETWORK_CONNECTED        true  /*!< @brief network connected */

#define JID_MAX_LEN     (256u)

typedef enum RNC_XMPP_STATE_tag
{
    RNC_XMPP_STATE_None = 0,
    RNC_XMPP_STATE_Idle,
    RNC_XMPP_STATE_Registering,
    RNC_XMPP_STATE_Registered,
    RNC_XMPP_STATE_Connecting,
    RNC_XMPP_STATE_Connected,
    RNC_XMPP_STATE_Disconnected,
    RNC_XMPP_STATE_Terminating
} RNC_XMPP_STATE;

/*===========================================================================*/
/**  @brief A callback function to recieve an RNC message.
  *
  *  @param[in] msg - pointer to buffer contain the RNC message .
  *  @param[in] msg_size - The size of the RNC message .
  *  @param[in] prv_data -  = currently NULL (for future use).
  *  @param[in] f_id - ID for forwarding. 0 -- to all, 0xffffffff -- illigal id
  *
  *  @retval void
  */
/*===========================================================================*/
typedef void (* RNC_MSG_SRC_RECIEVER_CB )(uint8_t *msg, uint32_t msg_size, uint32_t prv_data, uint32_t f_id);

typedef enum PLUGIN_TYPE_tag
{
    E_ADPTR_TYPE_IP = 0,
    E_ADPTR_TYPE_DVB,
    E_ADPTR_TYPE_FORWARDER,
    E_ADPTR_TYPE_MW,
    E_ADPTR_TYPE_RECIPIENT,
    E_ADPTR_TYPE_MAX
}PLUGIN_TYPE;

typedef struct MSGSRC_CONTEXT_tag
{
    void*                        this[E_ADPTR_TYPE_MAX];
    RNC_MT_CB                    pluginUpdateCb[E_ADPTR_TYPE_MAX];
    /* common params... */

    bool                        is_IP_adaptor_enabled;
    bool                        is_DVB_adaptor_enabled;
    bool                        is_FORWARDER_adaptor_enabled;
    bool                        is_RECIPIENT_adaptor_enabled;
    bool                        is_MW_adaptor_enabled;
    bool                        is_systemtime_listener_reg;
    bool                        is_time_available;

    RNC_MSG_SRC_RECIEVER_CB        deliverMsgCb; /* prv_data RNC_MSG_DELIVERED_VIA_NON_MPEG_MECHANISM or ??? */
    /*----------------------------------------------------*/
	/* For fixing Warning Type -[-Wint-to-pointer-cast] */
    #ifdef  ENABLE_LP64_SUPPORT
	uintptr_t                    stb_id_buf;
	#else
    uint32_t                    stb_id_buf;
	#endif /* ENABLE_LP64_SUPPORT */
    char                        *stb_id_str_buf;
    char                        *url_buf;
    RNC_CFG_XMPP_CONFIGURATION  *xmpp_configuration;
	/* For fixing Warning Type -[-Wint-to-pointer-cast] */
    #ifdef  ENABLE_LP64_SUPPORT
    uintptr_t                    communication_timeout_buf;
    #else
	uint32_t                    communication_timeout_buf;
    #endif /* ENABLE_LP64_SUPPORT */
    RNC_FORWARDER_CB             forwarderCB;
}MSGSRC_CONTEXT;

/**  @brief The struct include the token in OCTET_STRING*/
typedef struct RNC_ACK_ADPT_TOKEN_OCTET_STRING_TAG
{
    uint8_t *buf;
    int size;
} RNC_ACK_ADPT_TOKEN_OCTET_STRING;

/**  @brief The struct define one item of the token linked list*/
struct RNC_ACK_ADPT_TOKEN_ITEM_TAG;
typedef struct RNC_ACK_ADPT_TOKEN_ITEM_TAG RNC_ACK_ADPT_TOKEN_ITEM;
struct RNC_ACK_ADPT_TOKEN_ITEM_TAG
{
    RNC_ACK_ADPT_TOKEN_OCTET_STRING *token;/*the token*/
    RNC_ACK_ADPT_TOKEN_ITEM         *next_item;/*point to the next item in the list*/
};

/**  @brief The struct define one item of the error linked list*/
typedef enum RNC_SRC_NFY_ERROR_TAG
{
    RNC_SRC_NFY_NO_ERROR = 0,
    RNC_SRC_NFY_ERR001,

    RNC_SRC_NFY_ERROR_LAST
} RNC_SRC_NFY_ERROR;

#define RNC_ACK_ADPT_ERROR_DESC_STRLEN (64U)
struct RNC_ACK_ADPT_ERROR_ITEM_TAG;
typedef struct RNC_ACK_ADPT_ERROR_ITEM_TAG RNC_ACK_ADPT_ERROR_ITEM;
struct RNC_ACK_ADPT_ERROR_ITEM_TAG
{
    RNC_SRC_NFY_ERROR       error;
    char                    description[RNC_ACK_ADPT_ERROR_DESC_STRLEN];
    RNC_ACK_ADPT_ERROR_ITEM *next_item;/*point to the next item in the list*/
};

typedef struct RNC_MSG_TO_FORWARDER_DATA_TAG
{
    const uint8_t     *msg;
    uint32_t         msg_size;
    uint32_t         ID;
} RNC_MSG_TO_FORWARDER_DATA;
#endif /*SRC_ADPT_COMMON_H_*/
