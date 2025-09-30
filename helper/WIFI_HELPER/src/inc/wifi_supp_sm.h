/**
*   @file wifi_supp_sm.h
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
*   This file is part of Wifi Supplicant state machine module. 
*/


#ifndef _XWIFI_SUPP_SM_H_
#define _XWIFI_SUPP_SM_H_


#ifdef WIFI_SUPP_SM_SUPPORT

#include "wifi_eapol.h"
#include "wifi_eap_buf.h"
#include "wifi_ie.h"


/**
*    password based key derivation function rounds 
*/
#define PBKDF2_ROUNDS 4096



/**
*   @brief This structure holds the EAPOL handshake message information
*          This structure is embedded inside the structure WifiSuppBackEndHandler
*/
typedef struct handshake_msg_info
{
    int             ifIndex;        /**< wifi interface index */
    uint8_t         encryptionType; /*HMAC-MD5 OR HMAC-SHA1 */
    XWifiWPAKey     psk;            /**< pre shared key provided by the client, when it calls xwifi_connect for WPA/WPA2 encryption*/
    uint8_t         descType;       /**< EAPOL descriptor type */

    /* 
        Pseudo Random function data. wifi_sha1_prf function is used to generate the PTK (Pairwise Transient Key).
        Input this function is psk (pre-shared key), Supplicant MAC, Authenticator MAC, Supplicant Nonce and Authenticator Nonce.
        The below union stores this information.
    */
    union
    {
        uint8_t             data[76];   
        struct
        {
            XWifiMacAddress     minMAC;
            XWifiMacAddress     maxMAC;
            WifiNonce           minNonce;
            WifiNonce           maxNonce;
        };
    }prfKeyData;

    uint8_t     *stationAddr;       /**< pointer to point to the station mac address */
    uint8_t     *apAddr;            /**< pointer to point to the Access point mac address */
    uint16_t    keyInfo;            /**< Key Information. See Figure 8-23, EAPOL Key Frame, Page 203, IEEE 802.11 document */
    /**
    *    Replay counter sent by the Authenticator in Handshake Message 1 and 3. The same replay counter
    *    has to be replied by the supplicant in Handshake message 2 and 4.
    */
    uint8_t     keyReplayCounter[KEYFRAME_REP_CT_LEN];     
    uint8_t     *ANonce; /**< pointer to point to the Authenticator Nonce in the prfKeyData union above */
    uint8_t     *SNonce; /**< pointer to point to the Supplicant Nonce in the prfKeyData union above */
    uint16_t    keyLength;  /**< Key length */
    bool        keyDataEncrypted;  /**< indicates if the received EAPOL frame has a key encrypted data field present or not */

    /*
        Pairwise Temporal Key (PTK) derived by the function wifi_sha1_prf is stored in this union.
        Why union? so that the various key elements of the PTK can be accessed easily.
        PTK consists of  KCK (Key Confirmation Key), Key Encryption Key (KEK). Temporal Key (TK) is present if TKIP encryption isused.
        KCK is used to authenticate the received EAPOL message by validating the MAC received.
        KEK is used to decrypt the Group Wise Temporal Key (GTK) sent by the Authenticator.
    */
    
    union
    {
            uint8_t ptk[MAX_PTK_KEY_LENGTH]; /*pairwise temporal key */
            struct
            {
                uint8_t kck[KCK_KEY_LENGTH];    /*EAPOL-Key key confirmation key */
                uint8_t kek[KEK_KEY_LENGTH];    /*EAPOL-Key key encyrption key */
                /*uint8_t tk1[TK_KEY_LENGTH/2];     //Temporal key */
                union
                {
                    uint8_t tk[TK_KEY_LENGTH];
                    struct
                    {
                        uint8_t tk1[TK1_KEY_LENGTH]; 
                        uint8_t tx_mic[TKIP_TX_MIC_LENGTH];
                        uint8_t rx_mic[TKIP_RX_MIC_LENGTH];
                    };
                }tk;
            };
    }keys;

    uint8_t keyRSC[RSC_KEY_LENGTH]; /**< Key RSC. Please see the IEEE 802.11 section 8.5.2 for more info */

    /*
        This flag indicates whether GTK is received yet or not.
        If CCMP key is used, then GTK is received in the handshake message 3. Group Handshake process is not required in this case.
        If TKIP is used, then GTK is received in the Group handshake message 1.
    */
    bool    gtkPresent; 
    WifiWpaKeyInfo gtk; /**< received GTK key */
    uint8_t gtkKeyInfo;  /**< some flags about the GTK key */
    
}WifiHS_MSG_INFO;

#else
typedef struct handshake_msg_info
{
}WifiHS_MSG_INFO;

#endif /* WIFI_SUPP_SM_SUPPORT */

#endif
/* end of file*/
