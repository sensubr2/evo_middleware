#ifndef _WIFI_WPS_H
#define _WIFI_WPS_H


#include "wifi_dh.h"


#define STR_WFA_SIMLE_CONFIG_E "WFA-SimpleConfig-Enrollee-1-0"

#define WIFI_WPS_AP_STATE_UNCONFIGURED  1
#define WIFI_WPS_AP_STATE_CONFIGURED    2


/* config methods */
#define WIFI_WPS_CONFIG_METHOD_USBA             0x0001
#define WIFI_WPS_CONFIG_METHOD_ETHERNET         0x0002
#define WIFI_WPS_CONFIG_METHOD_LABEL            0x0004
#define WIFI_WPS_CONFIG_METHOD_DISPLAY          0x0008
#define WIFI_WPS_CONFIG_METHOD_EXT_NFC_TOKEN    0x0010
#define WIFI_WPS_CONFIG_METHOD_INT_NFC_TOKEN    0x0020
#define WIFI_WPS_CONFIG_METHOD_NFC_INTERFACE    0x0040
#define WIFI_WPS_CONFIG_METHOD_PUSH_BUTTON      0x0080
#define WIFI_WPS_CONFIG_METHOD_KEYPAD           0x0100

/**
*   @brief WPS Various lengths
*/
#define WIFI_WPS_NONCE_LENGTH   16
#define WIFI_WPS_PSK_LEN        16
#define WIFI_WPS_KWK_LEN        16
#define WIFI_WPS_AUTH_KEY_LEN   32
#define WIFI_WPS_EMSK_LEN       32
#define WIFI_WPS_HASH_LEN       32
#define WIFI_WPS_DHKEY_LEN      32
#define WIFI_WPS_KDK_LEN        32
#define WIFI_WPS_REKEY_PWD_LEN  32

#define WIFI_WPS_MAC_LENGTH     8
#define WIFI_SHA256_MAC_LENGTH  32
#define WIFI_WPS_KWA_LENGTH     8
#define WFA_VENDOR_INFO 9

/**
* @brief WPS states
*/
enum wps_states
{
    WPS_STATE_IDLE,
    WPS_STATE_SCAN_TRIGGERED,
    WPS_STATE_SCAN_PROCESSED,
    WPS_STATE_CONNECTED_TO_AP,
    WPS_STATE_INITIATED,
    WPS_STATE_PROCESS_EAP,
    WPS_STATE_SEND_EAP,
    WPS_STATE_RECEIVE_EAP,
    WPS_STATE_TIMEDOUT,
    WPS_STATE_SUCCESS,
    WPS_STATE_FAILED,
    WPS_STATE_DRIVER_CARRIED_OUT_WPS,
    WPS_STATE_MAX
};

/**
* @brief WPS events
*/
enum wps_events
{
    WPS_EVENT_TRIGGER_SCAN,
    WPS_EVENT_PROCESS_SCAN_RESULTS,
    WPS_EVENT_CONNECT_TO_AP,
    WPS_EVENT_INITIATE,
    WPS_EVENT_IDLE,
    WPS_EVENT_PROCESS_EAP,
    WPS_EVENT_SEND_EAP,
    WPS_EVENT_RECEIVE_EAP,
    WPS_EVENT_TIMEDOUT,
    WPS_EVENT_SUCCESS,
    WPS_EVENT_FAILED,
    WPS_EVENT_DRIVER_CARRIED_OUT_WPS,
    WPS_EVENT_MAX
};


enum wps_messages
{
    WPS_EAPOL_START,
    WPS_EAP_REQ_IDENTITY,
    WPS_EAP_RESP_IDENTITY,
    WPS_EAP_REQ_START,
    WPS_EAP_RESP_M1,
    WPS_EAP_REQ_M2,
    WPS_EAP_RESP_M3,
    WPS_EAP_REQ_M4,
    WPS_EAP_RESP_M5,
    WPS_EAP_REQ_M6,
    WPS_EAP_RESP_M7,
    WPS_EAP_REQ_M8,
    WPS_EAP_RESP_DONE,
    WPS_EAP_FAIL    
};



/**
*   @brief structure to represent WPS state
*/
struct wifi_wps_state
{
    int state;
    struct wifi_wps_state * (*idle)(void *);
    struct wifi_wps_state * (*trigger_scan)(void *);
    struct wifi_wps_state * (*process_scan_results)(void *);
    struct wifi_wps_state * (*connect_to_ap)(void *);
    struct wifi_wps_state * (*initiate)(void *);
    struct wifi_wps_state * (*process_eap)(void *);
    struct wifi_wps_state * (*send_eap)(void *);
    struct wifi_wps_state * (*receive_eap)(void *);
    struct wifi_wps_state * (*timedout)(void *);
    struct wifi_wps_state * (*success)(void *);
    struct wifi_wps_state * (*failure)(void *);
    struct wifi_wps_state * (*driver_carried_out_wps)(void *);
};





/**
*   @brief Structure to represent the EAP Expanded type (See section 6.10.1, Page 44) of WPS Specification document)
*/
struct eap_expanded_type_wps
{
    uint8_t vendorId[3]; /* Vendor Id for WPS will be WFA SIMI Code "0x00372A" */
    uint8_t vendorType[4]; /* Vendor type for WPS will be 0x00000001 - SimpleConfig */
    uint8_t opCode;
    uint8_t flags;          /* Fragmentation and re-assembly flag */
    //uint8_t totalMessageLength[2]; /* this will be present if MORE_FRAGMENTS and LENGTH FIELD bits are set in the Flag */
}__attribute__((packed));

typedef struct eap_expanded_type_wps EAPExpandedTypeWPS;


/**
*   @brief WPS Message Element Types
*/
enum wps_element_types
{
    WPS_ELE_VERSION,            /* Version */
    WPS_ELE_SELECTED_REGISTRAR, /* Selected Registrar */
    WPS_ELE_SEL_REG_CONFIG_METHODS, /* Selected Registrar Config Methods */
    WPS_ELE_MSG_TYPE,           /* Message Type */
    WPS_ELE_UUID_E,             /* UUID Enrollee */
    WPS_ELE_UUID_R,             /* UUID Registrar */
    WPS_ELE_E_NONCE,            /* Enrollee Nonce */
    WPS_ELE_R_NONCE,            /* Registrar Nonce */
    WPS_ELE_E_HASH1,            /* Enrollee HASH1 */
    WPS_ELE_E_HASH2,            /* Enrollee HASH 2 */
    WPS_ELE_R_HASH1,            /* Registrar Hash 1 */
    WPS_ELE_R_HASH2,            /* Registrar Hash 2*/
    WPS_ELE_R_S_NONCE1,         /* R - S Nonce 1 */
    WPS_ELE_R_S_NONCE2,         /* R - S Nonce 2 */
    WPS_ELE_E_S_NONCE1,         /* E - S Nonce 1 */
    WPS_ELE_E_S_NONCE2,         /* E - S Nonce 2 */
    WPS_ELE_KEY_WRAP_AUTH,      /* Key Wrap Authenticator */
    WPS_ELE_PUBLIC_KEY,         /* Public Key */
    WPS_ELE_ENCRYPTED_SETTINGS, /* Encrypted Settings */    
    WPS_ELE_AUTH_TYPE,          /* Authentication Type */
    WPS_ELE_SSID,               /* SSID */
    WPS_ELE_AUTH_TYPE_FLAGS,    /* Authentication Type Flags */
    WPS_ELE_ENC_TYPE,           /* Encryption Type */
    WPS_ELE_ENC_TYPE_FLAGS,     /* Encryption Type Flags */
    WPS_ELE_NETWORK_KEY,        /* Network Key */
    WPS_ELE_NETWORK_KEY_IDX,    /* Network Key Index */
    WPS_ELE_CONN_TYPE_FLAGS,    /* Connection Type Flags */
    WPS_ELE_CONFIG_METHODS,     /* Configuratin Methods */
    WPS_ELE_WPS_STATE,          /* WiFi Protected Setup State */
    WPS_ELE_AP_SETUP_LOCKED,    /* AP Setup locked */    
    WPS_ELE_MANUFACTURER,       /* Manufacturer */
    WPS_ELE_MODEL_NAME,         /* Model Name */
    WPS_ELE_MODEL_NUMBER,       /* Model Number */
    WPS_ELE_SERIAL_NUMBER,      /* Serial Number */
    WPS_ELE_PRIMARY_DEV_TYPE,   /* Primary Device Type */
    WPS_ELE_DEVICE_NAME,        /* Device Name */
    WPS_ELE_RF_BANDS,           /* RF Bands */
    WPS_ELE_ASSOC_STATE,        /* Association State */
    WPS_ELE_DEV_PWD_ID,         /* Device Password Id */
    WPS_ELE_CONFIG_ERROR,       /* Configuration Error */
    WPS_ELE_OS_VERSION,         /* OS Version */
    WPS_ELE_AUTHENTICATOR,      /* Authenticator */
    WPS_ELE_IDENTITY_PROOF,     /* Identity Proof */
    WPS_ELE_CREDENTIAL,         /* Credential */
    WPS_ELE_NEW_PASSWORD,       /* New password */
    WPS_ELE_MAC_ADDRESS,         /* MAC Address */
    
    /* add new element types above this */
    WPS_ELE_MAX,                /* Maximum Elements */    
};

/**
*   @brief WPS Message OpCodes
*/
enum wps_opcodes
{
    WPS_OPCODE_WSC_START = 1,
    WPS_OPCODE_WSC_ACK,
    WPS_OPCODE_WSC_NACK,
    WPS_OPCODE_WSC_MSG,
    WPS_OPCODE_WSC_DONE,
    WPS_OPCODE_WSC_FRAG_ACK
};


/**
*   @brief WPS Message Types
*/
enum wps_msg_types
{
    WPS_MSG_TYPE_M1 = 4,
    WPS_MSG_TYPE_M2,
    WPS_MSG_TYPE_M2D,
    WPS_MSG_TYPE_M3,
    WPS_MSG_TYPE_M4,
    WPS_MSG_TYPE_M5,
    WPS_MSG_TYPE_M6,
    WPS_MSG_TYPE_M7,
    WPS_MSG_TYPE_M8,
    WPS_MSG_TYPE_WSC_ACK,
    WPS_MSG_TYPE_WSC_NACK,
    WPS_MSG_TYPE_WSC_DONE
};


#define WPS_TLV_TAG_VALUE_LENGTH 2

/**
*   Structure to represent WPS EAP Packet TLV
*/
struct wifi_wps_tlv
{
    uint8_t elementType[WPS_TLV_TAG_VALUE_LENGTH]; /* unaligned */
    uint8_t elementLength[2]; /* unaligned */
    /* what follows next is data */    
}__attribute__((packed));

typedef struct wifi_wps_tlv WifiWPSTLVElement;


typedef struct wps_tlv_element_info
{
    uint16_t id;        /* TLV Tag Element id, Will be one of WPS_ELE_* constant */
    char    *eleValue;  /* TLV Tag Element Type Value */
}WPSTLVTagValue;



#define WIFI_PUT_BE32(var, val)					\
	do {							\
		(var)[0] = (uint8_t) ((((uint32_t) (val)) >> 24) & 0xff);	\
		(var)[1] = (uint8_t) ((((uint32_t) (val)) >> 16) & 0xff);	\
		(var)[2] = (uint8_t) ((((uint32_t) (val)) >> 8) & 0xff);	\
		(var)[3] = (uint8_t) (((uint32_t) (val)) & 0xff);		\
	} while (0)
	


#ifdef IS_LITTLE_ENDIAN
#define WIFI_LENGTH_16(length) (((length)[0]) << 8 | (length)[1])
#else
#define WIFI_LENGTH_16(length) ((uint16_t)length)
#endif

#define WIFI_WPS_TLV_LENGTH(length) WIFI_LENGTH_16(length)  
#define WIFI_WPS_TLV_NEXT_TAG(tlvElement) (WifiWPSTLVElement *)((char *)tlvElement + sizeof(WifiWPSTLVElement) + WIFI_WPS_TLV_LENGTH((tlvElement->elementLength)));

#define WIFI_WPS_TLV_DATA_LOC(tlvElement) (uint8_t *)((char *)tlvElement + sizeof(WifiWPSTLVElement))



#define WIFI_WPS_SESSION_STATE_SEND_EAPOL           1
#define WIFI_WPS_SESSION_RECEIVE_EAP_REQ_IDENTITY   2
#define WIFI_WPS_SESSION_SEND_EAP_RESP_IDENTITY     3
#define WIFI_WPS_SESSION_RECEIVE_EAP_REQ_START      4
#define WIFI_WPS_SESSION_SEND_M1                    5
#define WIFI_WPS_SESSION_RECEIVE_M2                 6
#define WIFI_WPS_SESSION_SEND_M3                    7
#define WIFI_WPS_SESSION_RECEIVE_M4                 8
#define WIFI_WPS_SESSION_SEND_M5                    9
#define WIFI_WPS_SESSION_RECEIVE_M6                 10
#define WIFI_WPS_SESSION_SEND_M7                    11
#define WIFI_WPS_SESSION_RECEIVE_M8                 12
#define WIFI_WPS_SESSION_SEND_WSC_DONE              13
#define WIFI_WPS_SESSSION_RECEIVE_EAP_FAIL          14

#define WIFI_WPS_SESSION_SEND_ACK                   15
#define WIFI_WPS_SESSION_SEND_NACK                  16
/**
*   @brief This structure stores the WPS Keys information
*/
typedef struct WifiWPSSessionInfo
{
    uint16_t wpsSessionState; /**< which message to be sent next or to be received. Should be one of WIFI_WPS_SESSION_STATE_* constans*/
    uint8_t eapIdentifier; /* EAP ID to be used for the EAP Response messages */
    WifiEAPBuf *lastMsg;
    /**
    *   @brief Configuration Error Code
    */
    uint16_t configErrorCode;
       
    union WifiWPSKeyData
    {
        uint8_t wpsKeysBuffer[WIFI_WPS_DH_G5_LENGTH * 4];
        struct 
        {
            uint8_t dhPK_E[WIFI_WPS_DH_G5_LENGTH];
            uint8_t dhPK_R[WIFI_WPS_DH_G5_LENGTH];

            union
            {
                uint8_t dhPrivateKey[WIFI_WPS_DH_G5_LENGTH];
                struct
                {
                    uint8_t wpsDHKey[WIFI_WPS_DHKEY_LEN];                    
                    uint8_t authKey[WIFI_WPS_AUTH_KEY_LEN];
                    uint8_t keyWrapKey[WIFI_WPS_KWK_LEN];
                    uint8_t emsk[WIFI_WPS_EMSK_LEN];
                    uint8_t eNonce_N1[WIFI_WPS_NONCE_LENGTH];
                    uint8_t rNonce_N2[WIFI_WPS_NONCE_LENGTH];
                    uint8_t psk1[WIFI_WPS_PSK_LEN];
                    uint8_t eHash1[WIFI_WPS_HASH_LEN];
                    
                };
            };

            union
            {

                uint8_t dhSharedKey[WIFI_WPS_DH_G5_LENGTH];
                struct
                {
                    uint8_t psk2[WIFI_WPS_PSK_LEN];                    
                    uint8_t eHash2[WIFI_WPS_HASH_LEN];
                    uint8_t rHash1[WIFI_WPS_HASH_LEN];
                    uint8_t rHash2[WIFI_WPS_HASH_LEN];
                    uint8_t E_S1[WIFI_WPS_NONCE_LENGTH];
                    uint8_t E_S2[WIFI_WPS_NONCE_LENGTH];
                    uint8_t R_S1[WIFI_WPS_NONCE_LENGTH];
                    uint8_t R_S2[WIFI_WPS_NONCE_LENGTH];
                };
                    
            };
        };
            
    }wpsKeysInfo;
    
    
    
}WifiWPSSessionInfo;


/**
*   @brief Structure to represent the WPS State machine Info object
*/
typedef struct WifiWPSSMInfo
{
    uint8_t bRegistrar; /* if its configured as a registrar or enrollee */
    /**
        @brier pointer to interface name to which this supplicant state machine info is maintained
    */
    const char *ifName;

    /**
        @brief wifi interface index
    */
    int ifIndex;

    /**
    *   @brief Wifi WPS State machine object
    */
    struct wifi_wps_state *wpsState;

    /**
        @brief PAE l2 socket file descriptor
    */
    int paeL2SockFd;


    /**
    *   @brief WPS Session Info object
    */
    WifiWPSSessionInfo wpsSessionInfo;


    /**
    *   @brief WPS Regisration info provided by client when it calls xwifi_wps_initiate_registration_Ex function.
    *          Since XWifiRegisterEx will be used for the Enrollee, union is used. When WPS for AP is implemented, AP 
    *          related things can be added to the union.
    *         
    */
    union
    {
        XWifiRegisterEx registerInfo;
    }u;
    
    /**
    *   @brief Rekey Device password
    */
    uint8_t rekeyDevicePwd[WIFI_WPS_REKEY_PWD_LEN];

    XWifiCredentials wpsCredentials; 
    bool bCred;
    
 
}WifiWPSSMInfo;

extern int wifi_wps_initialise(void);
extern int wifi_wps_set_event(const char *ifName,int wpsEvent); 
extern int wifi_extract_wps_data(const char *ieBuf, int ieLength, XWifiAPInformation *apInfo);
extern int wifi_init_wps_sm(const char *ifName);
extern int wifi_wps_generate_dev_pwd(XWifiDevicePwd * const devicePwd);

#endif /* WIFI_WPS_H */

