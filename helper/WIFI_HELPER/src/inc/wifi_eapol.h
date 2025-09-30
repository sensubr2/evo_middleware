/**
*   @file wifi_eapol.h
*
*   Copyright (c) NDS Limited 2011
*
*   P R O P R I E T A R Y  & C O N F I D E N T I A L
*
*   The copyright of this code and related documentation together with
*   any other associated intellectual property rights are vested in
*   NDS Limited and may not be used except in accordance with the terms
*   of the licence that you have entered into with NDS Limited.
*   Use of this material without an express licence from NDS Limited
*   shall be an infringement of copyright and any other intellectual
*   property rights that may be incorporated with this material.
*
*   ---------------------------------------------------------------------
*  
*   This file is part of Wifi Supplicant PAE State machine module.
*/

#ifndef _WIFI_EAPOL_H_
#define _WIFI_EAPOL_H_

#define WIFI_PAE_PORT   0x888E
#define PAE_PACKET_TYPE WIFI_PAE_PORT





#include <net/if.h>
#include "nds/xwifi.h"
#include "wifi_handler.h"
#include "wifi_ieee80211.h"





#define EAPOL_KEY           3


/*#define KEY_TYPE_WPA          0xFE */


#define GET_UNALIGNED_16(a,b) ((uint16_t) (((a) << 8) | (b)))
#define EAPOL_HEADER_SIZE   4 /* Protocol Version (1) + Packet Type (1) + Packet Length (2)  */

#define EAPOL_VERSION_2     2
#define EAPOL_VERSION_1     1


/**
*   @brief 
these macros are used in the keyInfo field of EAPOL Key Frame
*   Please see the IEEE 802.11 section 8.5.2 for more information on this 
*/
#define EAPOL_KEY_DESC_TYPE_MASK        0x0007
#define EAPOL_KEY_DESC_TYPE_NO_CCMP     0x0001
#define EAPOL_KEY_DESC_TYPE_CCMP        0x0002
#define EAPOL_KEY_DESC_PTK_FRAME        0x0008
#define EAPOL_KEY_DESC_ACK_MASK         0x0080
#define EAPOL_KEY_DESC_MIC_MASK         0x0100
#define EAPOL_KEY_DESC_SEC_MASK         0x0200
#define EAPOL_KEY_DESC_ENCR_MASK            0x1000
#define EAPOL_KEY_DESC_WPA_KEY_INDEX_MASK   0x0030

#define EAPOL_KEY_FRAME_4_WAY_HS        0x08


/**
*   @brief packetType possible values in the EAPOL frame 
*/
#define PACKET_TYPE_EAP_PACKET      0
#define PACKET_TYPE_EAPOL_START     1
#define PACKET_TYPE_EAPOL_LOGOFF    2
#define PACKET_TYPE_EAPOL_KEY       3



#define DESC_TYPE_RC4               0x01
#define DESC_TYPE_IEEE_802_11       0x02
#define DESC_TYPE_WPA               0xFE

typedef uint8_t WifiNonce[32];
#define KEY_MIC_LENGTH  16
#define KEYFRAME_REP_CT_LEN 8





#define MAX_PTK_KEY_LENGTH      64
#define KCK_KEY_LENGTH          16
#define KEK_KEY_LENGTH          16
#define TK_KEY_LENGTH           32

#define RSC_KEY_LENGTH          8

#define SHA1_MAC_LEN 20


#define WIFI_SET_KEY_DEFAULT    0x01
#define WIFI_KEY_GROUPWISE      0x02
#define WIFI_KEY_SET_TX         0x04


/**
*   A L2 packet received for EAPOL will have the following
*
*   ------------------------------------------
*  | L2 Header | EAPOL Frame | EAPOL Key Frame|
*   ------------------------------------------
*
*   l2_mac_header, EapolFrame and  EapolKeyFrame structures corresponds to the L2 Heeader EAPOL frame and EAPOL Key Frame.
*  
*   Received L2 RAW socket data is casted to l2_mac_header to access the L2 Header attributes easily. Same way is done for EAPOL and EAPOL Key frame
*/

/**
*   @brief This structure represents the L2 MAC Header
*   L2 MAC Header consists of Destination MAC Addr, Source Mac Addr and PAE Type. PAE Type for 4 Way Handhake protocol is 0x888E
*/
struct l2_mac_header
{
    XWifiMacAddress destAddr;
    XWifiMacAddress srcAddr;
    uint8_t             paeType[2];     /*unaligned */
}__attribute__ ((packed));

typedef struct l2_mac_header L2MacHeader;




enum eap_code
{
    WIFI_EAP_PACKET_REQUEST = 1,
    WIFI_EAP_PACKET_RESPONSE,
    WIFI_EAP_PACKET_SUCCESS,
    WIFI_EAP_PACKET_FAILURE,
};


#define WIFI_EAP_PACKET_TYPE_IDENTITY   1
#define WIFI_EAP_PACKET_TYPE_EXPANDED   0xFE


/**
*   @brief Structure representing the EAP Packet as described in RFC 3748
*
*   @variables
*       code -          Can be Request, Response, Success or Failure
*       identifier -    aids in matching Responses with Requests.
*       length     -    length of the EAP packet (unaligned)
*       type       -    type of the EAP packet
*/
struct eap_packet_format
{
    uint8_t code; 
    uint8_t identifier;
    uint8_t length[2]; /* unaligned */
    uint8_t type;
    
}__attribute__((packed));

typedef struct eap_packet_format EAPPacket;


/**
*   @brief This structure represents the EAPOL frame.
*   Please see the IEEE 802.1X document section 7 for more information on EAPOL frames.
*/
struct ieee8021x_eapol_frame
{   
    uint8_t             version;    /**< version of the EAPOL frame */
    uint8_t             packetType; 
    uint8_t             packetLength[2];    /*unaligned */
    
}__attribute__ ((packed));

typedef struct ieee8021x_eapol_frame EapolFrame;


/**
*   @brief This structure represents the EAPOL Key Frame
*   Please see the IEEE 802.11 section 8.5 for the description of EAPOL Key frame 
*/
struct ieee802_11_eapol_key_frame
{
    uint8_t     descType;
    uint8_t     keyInfo[2]; /*unaligned */
    uint8_t     keyLength[2];/*unaligned */
    uint8_t     keyReplayCounter[8];
    WifiNonce   keyNonce;
    uint8_t     keyIV[16];
    uint8_t     keyRSC[8];
    uint8_t     keyId[8]; /*reserved */
    uint8_t     keyMIC[KEY_MIC_LENGTH];
    uint8_t     keyDataLength[2]; /*unaligned */
    /* data if any follows after this */
}__attribute__ ((packed));

typedef struct ieee802_11_eapol_key_frame EapolKeyFrame;



#define OUI_LENGTH  3



/**
*   please see the IEEE 802.11 section 8.5.2 page 207 for more information on this 
*   These defines represent the KDE types embeded inside the data field of the EAPOL Key frames.
*
*   We are interested in KDE_TYPE_GTK to extract the GTK key which is received either in 4 Way Handshake message 3 or Groupwise Handshake message 1
*/
#define KDE_TYPE_RESERVED_1     0
#define KDE_TYPE_GTK            1
#define KDE_TYPE_RESERVED_2     2
#define KDE_TYPE_MAC            3
#define KDE_TYPE_PMKID          4
#define KDE_TYPE_SMK            5
#define KDE_TYPE_NONCE          6
#define KDE_TYPE_LIFETIME       7
#define KDE_TYPE_ERROR          8



struct kde_802_11
{
    uint8_t oui[OUI_LENGTH];
    uint8_t type;
}__attribute__ ((packed));



#define GTK_KDE_KEY_ID_MASK 0x03
#define GTK_KDE_TX_MASK     0x04

#define KDE_OUI "\x00\x0F\xAC"


/**
*   @brief Structure to represent the GTK KDE 
*/
struct gtk_kde
{
    uint8_t keyInfo;
    uint8_t reserved;   
}__attribute__ ((packed));



#define CCMP_KEY_LENGTH 16
#define TKIP_KEY_LENGTH 32


#define WIFI_KEY_TYPE_TKIP      1
#define WIFI_KEY_TYPE_CCMP      2

#define TK1_KEY_LENGTH  TKIP_KEY_LENGTH / 2
#define TKIP_TX_MIC_LENGTH  TKIP_KEY_LENGTH / 4
#define TKIP_RX_MIC_LENGTH  TKIP_KEY_LENGTH / 4


/**
*   @brief Union to represent the TKIP Key. 
*/
typedef union
{
    uint8_t key[TKIP_KEY_LENGTH];
    struct
    {
        uint8_t tk1[TK1_KEY_LENGTH];
        uint8_t tx_mic[TKIP_TX_MIC_LENGTH];
        uint8_t rx_mic[TKIP_RX_MIC_LENGTH];
    };
}WifiTkipKey;



/**
*   @brief Structure to represent the WPA/WPA2 key.
*/
typedef struct wpa_key
{
    uint8_t type;   /*EAPOL_KEY_DESC_TYPE_NO_CCMP/EAPOL_KEY_DESC_TYPE_CCMP   */
    union
    {
        struct
        {
            uint8_t key[CCMP_KEY_LENGTH];
        }CCMP;

        struct
        {
            uint8_t key[TKIP_KEY_LENGTH];
        }TKIP;
    }u;

    /* Key RSC is used for the GTK */
    uint8_t keyRSC[RSC_KEY_LENGTH];
    /* MAC address of the A.P */
    XWifiMacAddress addr;

    /* Key index to be used in the case of TKIP key */
    uint8_t keyIndex;

    /* WIFI_SET_KEY_DEFAULT/WIFI_KEY_GROUPWISE/WIFI_KEY_SET_TX bits could be set in this flag*/
    uint8_t flags;
}WifiWpaKeyInfo;



/** 
*   @brief Structure to represent WPA/WPA2 Keys
*/  
typedef struct wpa_keys
{
    WifiWpaKeyInfo *keys; /* Array of WifiWpaKeyInfo structures. To access the next key, the client has to do keys++ */
    int noOfKeys; /* No of WifiWpaKeyInfo structure */
}WifiWpaKeys;



#endif
/* end of file */
