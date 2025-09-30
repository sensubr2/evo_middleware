/**
*   @file wifi_supp_be_eapol.c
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
*
*/


#ifdef WIFI_SUPP_SM_SUPPORT

#include "wifi_supp_be_eapol.h"
#include "wifi_eap_buf.h"
#include "wifi_supp_pae_sm.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>
#include <poll.h>
#include <fcntl.h>
#include <netpacket/packet.h>
#include <net/if.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include "wifi_ie.h"
#include <linux/netlink.h>
//#include "wifi_supp_sm.h"
#include "wifi_pae.h"
#include "wifi_enc.h"


static unsigned char wifi_validate_l2_frame_for_eapol(WifiSuppSMInfo *suppSMInfo,L2MacHeader *l2Header);
static int wifi_eapol_calculate_ptk(void *data);
static int wifi_eapol_validate_hm3(WifiSuppSMInfo *suppSMInfo,void *data);
static int wifi_eapol_process_grp_hs_ms1(WifiSuppSMInfo *suppSMInfo,void *data);
static void wifi_inc_replay_counter(uint8_t *repCounter,int len);
static int wifi_eapol_decrypt_key_data(void *data,EapolKeyFrame *eapolKeyFrame,int length,uint8_t type);
static int wifi_eapol_extract_gtk_kde(void *data,int length,WifiSuppSMInfo *suppSMInfo);
/**
    Process the received 4way handshake message 
*/

int wifi_eapol_send_hm2(void *dataPtr);
int wifi_eapol_send_hm4(void *data);



static void wifi_eapol_dump_packet(void *packet);


#define PTK_LABEL   "Pairwise key expansion"


int wifi_eapol_process_hm(void *data)
{
    int retval;
    EapolFrame *eapolFrame;
    uint16_t packetLength;
    L2MacHeader *l2Header;
    WifiEAPBuf *eapBuf;
    WIFIH_ENTER();
    WifiSuppSMInfo *suppSMInfo = NULL;

    
    do
    {
        retval = -1;
        /* get the  received hand shake message  */
        eapBuf = wifi_eapb_get_from_list();
        E_CND_BREAK((!eapBuf));

        
        suppSMInfo = (WifiSuppSMInfo *)data;

        l2Header = (L2MacHeader *)eapBuf->data;
        wifi_eapb_pull(eapBuf, sizeof(L2MacHeader));
        
        eapolFrame = (EapolFrame *)eapBuf->data;
        wifi_eapb_pull(eapBuf, sizeof(EapolFrame));

                      
        E_CND_BREAK((!wifi_validate_l2_frame_for_eapol(suppSMInfo,l2Header)));
        

        /* check if the packet is EAPOL_KEY */
        if(eapolFrame->packetType != EAPOL_KEY)
        {
            WIFIH_INFO(("eapol Packet type is not EAPOL_KEY. Packetype = [%d]",eapolFrame->packetType));
            break;
        }

     
        wifi_eapol_dump_packet(l2Header);
        
        packetLength = GET_UNALIGNED_16(eapolFrame->packetLength[0],eapolFrame->packetLength[1]);

        E_CND_BREAK((packetLength < sizeof(EapolKeyFrame))); /* incomplete Eapol Key Frame, ignore it */
        
        WIFIH_INFO(("packetLength = %d]",packetLength));
        
        EapolKeyFrame *eapolKeyFrame;
        eapolKeyFrame = (EapolKeyFrame *)eapBuf->data;      
        wifi_eapb_pull(eapBuf, sizeof(EapolKeyFrame));

        WIFIH_INFO(("wifi_eapb_pull completed"));

        if(eapolKeyFrame->descType != DESC_TYPE_IEEE_802_11 && eapolKeyFrame->descType != DESC_TYPE_WPA)
        {
            /*invalid key descriptor, ignore it */
            WIFIH_INFO(("invalid key descriptor type : %x",eapolKeyFrame->descType));
            break;
        }
        suppSMInfo->hsMsgData.descType = eapolKeyFrame->descType;
        suppSMInfo->hsMsgData.keyInfo = GET_UNALIGNED_16(eapolKeyFrame->keyInfo[0],eapolKeyFrame->keyInfo[1]);
        
        if(((eapolKeyFrame->keyInfo[1] & EAPOL_KEY_DESC_TYPE_MASK) ==  0) || ((eapolKeyFrame->keyInfo[1] & EAPOL_KEY_DESC_TYPE_MASK) > EAPOL_KEY_DESC_TYPE_CCMP))
        {
            /*invalid key descriptor version type */
            WIFIH_INFO(("invalid key descriptor version type"));
            break;
        }

        suppSMInfo->hsMsgData.encryptionType = eapolKeyFrame->keyInfo[1] & EAPOL_KEY_DESC_TYPE_MASK;

        WIFIH_INFO(("keyInfo = %x",suppSMInfo->hsMsgData.keyInfo));

        
        if(suppSMInfo->hsMsgData.keyInfo & EAPOL_KEY_DESC_PTK_FRAME)
        {
            WIFIH_INFO(("PTK FRAME"));
            
            /* this packet is part of a 4 way handshake */
            
            /*  check if this message is message 1 or message 3
                if MIC bit and secure bit is set, then its message 3, else its message 1
            */
            if(suppSMInfo->hsMsgData.keyInfo & (EAPOL_KEY_DESC_MIC_MASK | EAPOL_KEY_DESC_SEC_MASK))
            {
                WIFIH_INFO(("HAND SHAKE MESSAGE 3"));
                /* validate message 3 and extract GTK if it has */
                retval = wifi_eapol_validate_hm3(suppSMInfo,eapBuf->head);          
                break;
            }
            else
            {
                
                WIFIH_INFO(("HAND SHAKE MESSAGE 1"));

                /* check if there are already keys derived. If so then clear it */
                if(suppSMInfo->hsMsgData.gtkPresent)
                {
                    WIFIH_INFO(("GTK key already derived.. Clearing the keys, to start fresh"));
                    wifi_supp_clear_keys(suppSMInfo->ifName);
                    suppSMInfo->hsMsgData.gtkPresent = false;
                }
            }
            
        }
        else
        {
            WIFIH_INFO(("HAND SHAKE MESSAGE GTK 1"));
            /* this packet is the Group handshake message 1 */
            if(suppSMInfo->hsMsgData.keyInfo & (EAPOL_KEY_DESC_MIC_MASK | EAPOL_KEY_DESC_SEC_MASK))
            {
                retval = wifi_eapol_process_grp_hs_ms1(suppSMInfo,eapBuf->head);
            }
            break;
        }


        /*process the handshake message 1 */
        
        /*1010 - bit 0, 1 - key descriptor version */
            /*     - bit 3 - Key type, 1 specifies this frame is part of a 4 way handshake - PTK derivation */

            /*the received frame is not part of the PTK derivation, so ignore this packet */
        WIFIH_INFO(("extracting keyInfo"));
        
        

        WIFIH_INFO(("copying the replay counter"));
        /*copy the replay counter, if ACK bit is set */

        if(suppSMInfo->hsMsgData.keyInfo & EAPOL_KEY_DESC_ACK_MASK)
        {
            memcpy(suppSMInfo->hsMsgData.keyReplayCounter,eapolKeyFrame->keyReplayCounter,sizeof(eapolKeyFrame->keyReplayCounter));
        }


        #ifdef WIFI_HELPER_DEBUG
        {
            int tmp = 0;
            WIFIH_INFO(("\nReplay counter = "));
            for(tmp = 0;  tmp < sizeof(eapolKeyFrame->keyReplayCounter); tmp++)
                WIFIH_INFO(("%d :",eapolKeyFrame->keyReplayCounter[tmp]));

        }
        #endif
        
        WIFIH_INFO(("copying the key nonce"));      
        /*copy the key nonce */

        if(memcmp(suppSMInfo->hsMsgData.ANonce,eapolKeyFrame->keyNonce,sizeof(eapolKeyFrame->keyNonce)))
        {
            /* ANonce has changed, need to generate the SNonce again */
            WIFIH_INFO(("ANonce has changed, need to generate the SNonce again"));

            /* 
                Always assume that ANonce is minNonce and SNonce is maxNonce.. 
                If in case it is otherwise, the function wifi_eapol_calculate_ptk will take care of this.
            */
            suppSMInfo->hsMsgData.SNonce = NULL;
            suppSMInfo->hsMsgData.ANonce = suppSMInfo->hsMsgData.prfKeyData.minNonce;
        }
        
        memcpy(suppSMInfo->hsMsgData.ANonce,eapolKeyFrame->keyNonce,sizeof(eapolKeyFrame->keyNonce));

        WIFIH_INFO(("extracting the key length"));
        /*16 -> CCMP, 32 -> TKIP */
        suppSMInfo->hsMsgData.keyLength = GET_UNALIGNED_16(eapolKeyFrame->keyLength[0],eapolKeyFrame->keyLength[1]);

        WIFIH_INFO(("keyLength = %d",suppSMInfo->hsMsgData.keyLength));
        if(!(suppSMInfo->hsMsgData.keyLength == CCMP_KEY_LENGTH || suppSMInfo->hsMsgData.keyLength == TKIP_KEY_LENGTH))
        {
            /*invalid key length,  */
            WIFIH_INFO(("Invalid key length"));
            break;
        }
        
        /* we have everything to calculate the PTK */
        wifi_eapol_calculate_ptk(suppSMInfo);

        /*Now we need to send the Handshake message 2 */     
        wifi_eapol_send_hm2(suppSMInfo);
        
        retval = 0;
    }while(0);

    WIFIH_INFO(("freeing the eapBuf data"));
    wifi_eapb_free(eapBuf);
    
    WIFIH_EXIT(retval);
    return retval;
}

/**
*   @brief This function generates the PTK, if required 
*/
static int wifi_eapol_calculate_ptk(void *data)
{   
    int fd;
    int res;
    WifiNonce   sNonce;
    WifiSuppSMInfo *suppSMInfo;
    
    memset(sNonce,0,sizeof(sNonce));
    suppSMInfo = (WifiSuppSMInfo *)data;

    WIFIH_ENTER();
    /*
        generate the SNonce, if SNonce is NULL. Else there is no need to generate again.
    */

    if(suppSMInfo->hsMsgData.SNonce == NULL)
    {

        /*
            SNonce is Supplicant Nonce.
            Nonce is a 32 byte random number which have to be generated by the Supplicant.
            Use /dev/random to get the random number from the kernel 
        */
        fd = open("/dev/urandom",O_RDONLY);
        res = -1;
        if(fd > 0)
        {
            res = read(fd,sNonce,sizeof(sNonce));
        }

        if(res != sizeof(sNonce))
        {
            /* if for some reason, /dev/random failed. Generate the random number by using rand function */
            for(res = 0; res < sizeof(suppSMInfo->hsMsgData.SNonce); res++)
            {
                sNonce[res] = (uint8_t) (rand() % 255);
            }
        }

        suppSMInfo->hsMsgData.SNonce = suppSMInfo->hsMsgData.prfKeyData.maxNonce;
       
    }
    else
    {
        WIFIH_EXIT_VOID();
        return 0;
    }

    /* Arrange the SNonce and ANonce in minNonce and maxNonce, since the SHA1_PRF expects the data as min Nonce, max Nonce */
    if(memcmp(sNonce,suppSMInfo->hsMsgData.prfKeyData.minNonce,sizeof(WifiNonce)) < 0)
    {
        memcpy(suppSMInfo->hsMsgData.prfKeyData.maxNonce,suppSMInfo->hsMsgData.prfKeyData.minNonce,sizeof(WifiNonce));
        memcpy(suppSMInfo->hsMsgData.prfKeyData.minNonce,sNonce,sizeof(WifiNonce));

        suppSMInfo->hsMsgData.ANonce = suppSMInfo->hsMsgData.prfKeyData.maxNonce;
        suppSMInfo->hsMsgData.SNonce = suppSMInfo->hsMsgData.prfKeyData.minNonce;
    }
    else
    {
        memcpy(suppSMInfo->hsMsgData.SNonce,sNonce,sizeof(WifiNonce));
    }
    
    /*Generate the PTK. HMAC-SHA1 is used to generate the PTK */
    /*
        Inputs to the PTK generation are 
            -   Pre Shared Key
            -   ANonce - Nonce received from the AP in the handshake message 1
            -   MAC1   - MAC address of the AP
            -   SNonce - Nonce generated above
            -   MAC2   - MAC address of the wireless interface
            -   Key Length - 16 for CCMP, 32 for TKIP
    */


     
    #ifdef WIFI_HELPER_DEBUG_EXTRA
    {
        int t;
        WIFIH_INFO(("PSK is : "));
        for(t = 0; t < sizeof(XWifiWPAKey);t++)
            printf("%x : ",suppSMInfo->hsMsgData.psk[t]);

        printf("\n");
    }
    #endif

    WIFIH_INFO(("Calculate PTK"));
    wifi_sha1_prf(suppSMInfo->hsMsgData.psk,sizeof(XWifiWPAKey),PTK_LABEL, suppSMInfo->hsMsgData.prfKeyData.data, \
                    sizeof(suppSMInfo->hsMsgData.prfKeyData.data) , suppSMInfo->hsMsgData.keys.ptk, \
                    suppSMInfo->hsMsgData.keyLength + 32);

    #ifdef WIFI_HELPER_DEBUG
    {
        int t;
        WIFIH_INFO(("ptk is : "));
        for(t = 0; t < suppSMInfo->hsMsgData.keyLength + 32;t++)
            printf("%x : ",suppSMInfo->hsMsgData.keys.ptk[t]);

        printf("\n");
    }
    #endif

    
    /*swap the tx_mic and rx_mic */
    uint8_t tmpBuf[TK_KEY_LENGTH/4];
    memcpy(tmpBuf,suppSMInfo->hsMsgData.keys.tk.tx_mic,sizeof(tmpBuf));
    memcpy(suppSMInfo->hsMsgData.keys.tk.tx_mic,suppSMInfo->hsMsgData.keys.tk.rx_mic,sizeof(tmpBuf));
    memcpy(suppSMInfo->hsMsgData.keys.tk.rx_mic,tmpBuf,sizeof(tmpBuf));
   
    WIFIH_EXIT_VOID();
    return 0;
}



/**
    this function sends the handshake message 2.
    EAPOL-Key frame of this message should include SNonce, MIC of the message and the RSN IE in the key data field.
    Replay counter of the HM1 should be included in this message.
*/
int wifi_eapol_send_hm2(void *dataPtr)
{
    WifiEAPBuf *eapBufHM2;
    uint16_t msgLength;
    unsigned char *data = NULL;
    EapolKeyFrame *eapolKeyFrame;
    EapolFrame    *eapolFrame;
    L2MacHeader *l2Header;
    uint8_t mic[SHA1_MAC_LEN];
    uint16_t ieLength;
    WifiSuppSMInfo *suppSMInfo;
    int retval;
    WIFIH_ENTER();

    do
    {
        retval = -1;
        
        suppSMInfo = (WifiSuppSMInfo *)dataPtr;
        
        if(suppSMInfo->ieattr)
            ieLength = suppSMInfo->ieattr->ieLength + sizeof(struct ieattr);
        else
            ieLength = 0;

        msgLength = sizeof(L2MacHeader) + sizeof(EapolFrame) + sizeof(EapolKeyFrame) + ieLength;
        WIFIH_INFO(("msgLength = %d",msgLength));
        eapBufHM2 = wifi_eapb_alloc(msgLength);

        eapBufHM2->ifIndex = suppSMInfo->ifIndex;
        eapBufHM2->sockFd = suppSMInfo->paeL2SockFd;
        eapBufHM2->protocol = PAE_PACKET_TYPE;

        WIFIH_INFO(("paeL2SockFd = %d",eapBufHM2->sockFd));
        WIFIH_INFO(("copying source address"));
        
    
        memcpy(eapBufHM2->sourceAddr,suppSMInfo->hsMsgData.stationAddr,sizeof(XWifiMacAddress));

        WIFIH_INFO(("copying destination address"));
        memcpy(eapBufHM2->destAddr,suppSMInfo->hsMsgData.apAddr,sizeof(XWifiMacAddress));

        

        /*start of the L2 MAC packet */
        l2Header = (L2MacHeader *)wifi_eapb_put(eapBufHM2,sizeof(L2MacHeader));

        
        /*copy the destination address */
        memcpy(l2Header->destAddr,suppSMInfo->hsMsgData.apAddr,sizeof(XWifiMacAddress));

        /*copy the source address */
        memcpy(l2Header->srcAddr,suppSMInfo->hsMsgData.stationAddr,sizeof(XWifiMacAddress));

        /*copy the PAE Type */
        l2Header->paeType[0] = 0x88;
        l2Header->paeType[1] = 0x8E;
            
        eapolFrame = (EapolFrame *)wifi_eapb_put(eapBufHM2,sizeof(EapolFrame));
        

        /*Protocol Version */
/*      *data = EAPOL_VERSION_2; */
        eapolFrame->version = EAPOL_VERSION_1;

        /*Packet Type */
        eapolFrame->packetType = PACKET_TYPE_EAPOL_KEY;

        /*Length of the packet body */
        eapolFrame->packetLength[0] = ((sizeof(EapolKeyFrame) + ieLength) >> 8);    
        eapolFrame->packetLength[1] = ((sizeof(EapolKeyFrame) + ieLength) & 0x00FF);

                
        
        
        WIFIH_INFO(("constructing EAPOL-Key Frame"));

        
        /*construct the EAPOL-Key frame */
        eapolKeyFrame = (EapolKeyFrame *)wifi_eapb_put(eapBufHM2,sizeof(EapolKeyFrame));;

        /*descriptor type */
        eapolKeyFrame->descType = suppSMInfo->hsMsgData.descType;

        /*
            @Key Information 
                Key MIC flag set
                Key Descriptor version - 2 -> HMAC-SHA1-128 : version 1 ->HMAC-MD5
                Key type - pairwise 
        */
        eapolKeyFrame->keyInfo[0] = 0x01; /*Key MIC flag set */
        eapolKeyFrame->keyInfo[1] = (suppSMInfo->hsMsgData.encryptionType | EAPOL_KEY_DESC_PTK_FRAME);


        /*key length */
        #if 1
        eapolKeyFrame->keyLength[0] = suppSMInfo->hsMsgData.keyLength >> 8;
        eapolKeyFrame->keyLength[1] = suppSMInfo->hsMsgData.keyLength & 0x00FF;
        #else
         eapolKeyFrame->keyLength[0] = 0;
        eapolKeyFrame->keyLength[1] = 0;
        #endif

        WIFIH_INFO(("copying  replay counter"));
        
        /*replay counter  - copy the replay counter received in handshake message 1 */
        memcpy(eapolKeyFrame->keyReplayCounter,suppSMInfo->hsMsgData.keyReplayCounter,sizeof(suppSMInfo->hsMsgData.keyReplayCounter));
        
        WIFIH_INFO(("copying SNonce"));
        /*copy the SNonce - nonce generated by us */
        memcpy(eapolKeyFrame->keyNonce,suppSMInfo->hsMsgData.SNonce,sizeof(WifiNonce));

        /*EAPOL-Key IV, key RSC, Reserved are all zeros */

        eapolKeyFrame->keyDataLength[0] = ieLength >> 8;
        eapolKeyFrame->keyDataLength[1] = ieLength & 0x00FF;

        
        data = wifi_eapb_put(eapBufHM2,ieLength);
        
        /*copy the RSN IE */
        #if 1
        memcpy(data,suppSMInfo->ieattr,ieLength);
        #else
        memcpy(data,suppSMInfo->ieattr,ieLength - 2);
        #endif

                
        /*Now generate the MIC of the message */
        
        memset(mic,0,sizeof(mic));


        WIFIH_INFO(("Generating MIC : length  = %d",sizeof(EapolFrame) + sizeof(EapolKeyFrame) + ieLength));
        uint8_t kck[KCK_KEY_LENGTH + 1];
        memset(kck,0,sizeof(kck));
        memcpy(kck,suppSMInfo->hsMsgData.keys.kck,KCK_KEY_LENGTH);


        if(suppSMInfo->hsMsgData.encryptionType == EAPOL_KEY_DESC_TYPE_CCMP)
        {
            /*//MIC is hmac-sha1 */
            if(wifi_hmac_sha1(suppSMInfo->hsMsgData.keys.kck,KCK_KEY_LENGTH ,(uint8_t *)eapolFrame, sizeof(EapolFrame) + sizeof(EapolKeyFrame) + ieLength,mic))
            {
                WIFIH_INFO(("SHA1 - MIC Generation failed.."));             
                break;
            }
        }
        else
        {
            /*MIC is hmac-md5 */
            if(wifi_hmac_md5(suppSMInfo->hsMsgData.keys.kck,KCK_KEY_LENGTH,(uint8_t *)eapolFrame, sizeof(EapolFrame) + sizeof(EapolKeyFrame) + ieLength,mic))
            {
                WIFIH_INFO(("MD5 MIC Generation failed.."));
                break;
            }
        }
        

        WIFIH_INFO(("Copying MIC"));
        /*copy the MIC */
        memcpy(eapolKeyFrame->keyMIC,mic,KEY_MIC_LENGTH);

        /* dump the packet */
        wifi_eapol_dump_packet(l2Header);
       
        WIFIH_INFO(("Sending Handshake message 2 : data length = %d",eapBufHM2->dataLength));
        /*Now send the message */
        
        if(wifi_pae_send(eapBufHM2) <= 0)
        {
            WIFIH_INFO(("Error = %d : %s\n",errno,strerror(errno)));
            /*sending failed */
            break;
        }
        

        retval = 0;
        
        
    }while(0);

    wifi_eapb_free(eapBufHM2);

    WIFIH_EXIT(retval);
    return retval;
}

/**
*   @nbrief This function sends the 4 way handshake message 4 or Groupwise Handshake message 2 to the authenticator
*/
int wifi_eapol_send_hm4(void *data)
{
    WifiEAPBuf *eapBufHM4;
    uint16_t msgLength;
    EapolKeyFrame *eapolKeyFrame;
    uint8_t mic[KEY_MIC_LENGTH + 50];
    L2MacHeader *l2Header;
    EapolFrame *eapolFrame;
    WifiSuppSMInfo *suppSMInfo;
    int retval;
    WIFIH_ENTER();
    
    do
    {
        retval = -1;
        suppSMInfo = (WifiSuppSMInfo *)data;

       
        msgLength = sizeof(L2MacHeader) + sizeof(EapolFrame) + sizeof(EapolKeyFrame);
        eapBufHM4 = wifi_eapb_alloc(msgLength);

        eapBufHM4->ifIndex = suppSMInfo->hsMsgData.ifIndex;
        eapBufHM4->sockFd = suppSMInfo->paeL2SockFd;
        eapBufHM4->protocol = PAE_PACKET_TYPE;


        WIFIH_INFO(("copying source address"));
        
        memcpy(eapBufHM4->sourceAddr,suppSMInfo->hsMsgData.stationAddr,sizeof(XWifiMacAddress));

        WIFIH_INFO(("copying destination address"));
        memcpy(eapBufHM4->destAddr,suppSMInfo->hsMsgData.apAddr,sizeof(XWifiMacAddress));

   
        /*start of the L2 MAC packet */
        l2Header = (L2MacHeader *)wifi_eapb_put(eapBufHM4,sizeof(L2MacHeader));

        
        /*copy the destination address */
        memcpy(l2Header->destAddr,suppSMInfo->hsMsgData.apAddr,sizeof(XWifiMacAddress));

        /*copy the source address */
        memcpy(l2Header->srcAddr,suppSMInfo->hsMsgData.stationAddr,sizeof(XWifiMacAddress));

        /*copy the PAE Type */
        l2Header->paeType[0] = 0x88;
        l2Header->paeType[1] = 0x8E;
            
        eapolFrame = (EapolFrame *)wifi_eapb_put(eapBufHM4,sizeof(EapolFrame));
        

        /*Protocol Version */
        eapolFrame->version = EAPOL_VERSION_1;

        /*Packet Type */
        eapolFrame->packetType = PACKET_TYPE_EAPOL_KEY;

        eapolFrame->packetLength[0] = ((sizeof(EapolKeyFrame)) >> 8);   
        eapolFrame->packetLength[1] = ((sizeof(EapolKeyFrame)) & 0x00FF);

        
        WIFIH_INFO(("constructing EAPOL-Key Frame"));

        
        /*construct the EAPOL-Key frame */
        eapolKeyFrame = (EapolKeyFrame *)wifi_eapb_put(eapBufHM4,sizeof(EapolKeyFrame));;

        /*descriptor type */
        eapolKeyFrame->descType = suppSMInfo->hsMsgData.descType;
        /*
            @Key Information 
                Key MIC flag set
                Key Secure flag set
                Key Descriptor version - 2 -> HMAC-SHA1-128
                Key type - pairwise 
        */
        eapolKeyFrame->keyInfo[0] = 0x01; /*Key MIC flag set, Secure flag set */

        if(suppSMInfo->hsMsgData.gtkPresent)
        {
            eapolKeyFrame->keyInfo[0] |= 0x02; /* set the Secure (bit 9) flag, since the initial key exchange is complete */
        }
        eapolKeyFrame->keyInfo[1] = (suppSMInfo->hsMsgData.encryptionType | (suppSMInfo->hsMsgData.keyInfo & EAPOL_KEY_DESC_PTK_FRAME));

        /*key length */
        eapolKeyFrame->keyLength[0] = suppSMInfo->hsMsgData.keyLength >> 8;
        eapolKeyFrame->keyLength[1] = suppSMInfo->hsMsgData.keyLength & 0x00FF;

        
        /*replay counter  - copy the replay counter received in handshake message 3 */
        memcpy(eapolKeyFrame->keyReplayCounter,suppSMInfo->hsMsgData.keyReplayCounter,sizeof(suppSMInfo->hsMsgData.keyReplayCounter));

        
        int length = sizeof(EapolFrame) + sizeof(EapolKeyFrame);


        /*Now generate the MIC of the message        */
        memset(mic,0,sizeof(mic));      
        uint8_t kck[KCK_KEY_LENGTH + 1];
        memset(kck,0,sizeof(kck));
        memcpy(kck,suppSMInfo->hsMsgData.keys.kck,KCK_KEY_LENGTH);

        WIFIH_INFO(("Generating MIC : length  = %d",length));

        if(suppSMInfo->hsMsgData.encryptionType == EAPOL_KEY_DESC_TYPE_CCMP)
        {
            WIFIH_INFO(("Generating HMAC-SHA1 mic"));
            if(wifi_hmac_sha1(suppSMInfo->hsMsgData.keys.kck,KCK_KEY_LENGTH ,(uint8_t *)eapolFrame,length,mic))
            {
                WIFIH_INFO(("MIC Generation failed.."));                
                break;
            }
        }
        else
        {
            WIFIH_INFO(("Generating HMAC-MD5 mic"));
            /*MIC is hmac-md5 */
            if(wifi_hmac_md5(suppSMInfo->hsMsgData.keys.kck,KCK_KEY_LENGTH,(uint8_t *)eapolFrame, length,mic))
            {
                WIFIH_INFO(("MD5 MIC Generation failed.."));
                break;
            }
        }

        
        /*copy the MIC */
        memcpy(eapolKeyFrame->keyMIC,mic,KEY_MIC_LENGTH);

         /* dump the packet */

        wifi_eapol_dump_packet(l2Header);
         
        /*Now send the message */
        if(wifi_pae_send(eapBufHM4) <= 0)
        {
            /*sending failed */
            break;
        }


        #if 0
         /* generate the event SUPP_PAE_BE_EVENT_SUCCESS */        
        if(suppSMInfo->hsMsgData.gtkPresent)
        {
            /* PTK and GTK keys are received, so generate a SUPP_PAE_BE_EVENT_SUCESS event */
            WIFIH_INFO(("gtk key received : generating the event SUPP_PAE_BE_EVENT_SUCCESS"));
            wifi_supp_pae_set_event(suppSMInfo->ifName,SUPP_PAE_EVENT_BACK_END,SUPP_PAE_BE_EVENT_SUCCESS);      
        }
        else
        {
            WIFIH_INFO(("gtk key not yet received"));

            /* GTK key not yet received, so generate a SUPP_PAE_BE_EVENE_RECEIVE_EAP event */
            wifi_supp_pae_set_event(suppSMInfo->ifName,SUPP_PAE_EVENT_BACK_END,SUPP_PAE_BE_EVENE_RECEIVE_EAP);
            
        }
        #endif
        retval = 0;

    }while(0);

    
    WIFIH_INFO(("freeing the eapBuf data"));
    wifi_eapb_free(eapBufHM4);

    WIFIH_EXIT(retval);
    return retval;
}



/**
*   @brief This function validates the handshake message 3.
*          Handshake message 3 for keyType CCMP, has GTK key in it. 
*          So we need to extract it and decrypt the GTK using wifi_aes_unwrap function.
*/
static int wifi_eapol_validate_hm3(WifiSuppSMInfo *suppSMInfo,void *data)
{
    int retval;
    uint8_t recvdMIC[KEY_MIC_LENGTH + 50];
    uint8_t calculatedMIC[KEY_MIC_LENGTH + 50];
    EapolKeyFrame *eapolKeyFrame;
    EapolFrame *eapolFrame;
    L2MacHeader *l2Header;
    uint16_t length;
    
    WIFIH_ENTER();

    do
    {
        retval = -1;
        l2Header = (L2MacHeader *)data;
        eapolFrame = (EapolFrame *)(l2Header + 1);
        
        eapolKeyFrame = (EapolKeyFrame*)(eapolFrame + 1);

        suppSMInfo->hsMsgData.keyInfo = GET_UNALIGNED_16(eapolKeyFrame->keyInfo[0],eapolKeyFrame->keyInfo[1]);

        WIFIH_INFO(("keyInfo = %x",suppSMInfo->hsMsgData.keyInfo));
        
        if(((suppSMInfo->hsMsgData.keyInfo & EAPOL_KEY_DESC_TYPE_MASK) ==  0) || ((suppSMInfo->hsMsgData.keyInfo & EAPOL_KEY_DESC_TYPE_MASK) > EAPOL_KEY_DESC_TYPE_CCMP))
        {
            /*invalid key descriptor version type */
            WIFIH_INFO(("invalid key descriptor version type"));
            break;
        }

        
        if((suppSMInfo->hsMsgData.keyInfo & EAPOL_KEY_FRAME_4_WAY_HS) != EAPOL_KEY_FRAME_4_WAY_HS)
        {
             /* bit 3 - Key type, 1 specifies this frame is part of a 4 way handshake - PTK derivation */

            /*the received frame is not part of the PTK derivation, so ignore this packet */
            WIFIH_INFO(("the received frame is not part of the PTK derivation, so ignore this packet"));
            break;
        }

        
        /*check if ACK bit and INSTALL bit is set or not */
        if(!(suppSMInfo->hsMsgData.keyInfo & (EAPOL_KEY_DESC_ACK_MASK)))
        {
            /*ACK bit and or INSTALL bit is not set, so ignore this packet */
            WIFIH_INFO(("ACK bit  is not set, so ignore this packet"));
            break;
        }

        /*key ACK, key MIC  should be set */
        if(!(suppSMInfo->hsMsgData.keyInfo & (EAPOL_KEY_DESC_MIC_MASK | EAPOL_KEY_DESC_SEC_MASK)))
        {
            /*bits not set, ignore it */
            WIFIH_INFO(("MIC bit not set, ignoring this packet"));
            break;
        }


        /*check if  Encrypted key data bit is set */
        if((suppSMInfo->hsMsgData.keyInfo & EAPOL_KEY_DESC_ENCR_MASK))
        {
            /*encrypted key data bit is set */
            suppSMInfo->hsMsgData.keyDataEncrypted = true;          
        }
        else
        {
            suppSMInfo->hsMsgData.keyDataEncrypted = false; 
        }
        
        /*key length of HM3 should match with that of HM1 */
        if(suppSMInfo->hsMsgData.keyLength != GET_UNALIGNED_16(eapolKeyFrame->keyLength[0],eapolKeyFrame->keyLength[1]))
        {
            /*key length mismatch, ignore the packet */
            break;
        }

        
        /*Now check if the replay counter is (replay counter of HM1 + 1) */
        
        uint8_t repCounter[KEYFRAME_REP_CT_LEN + 50];

        memset(repCounter,0,sizeof(repCounter));
        memcpy(repCounter,suppSMInfo->hsMsgData.keyReplayCounter,KEYFRAME_REP_CT_LEN);

        wifi_inc_replay_counter(repCounter,KEYFRAME_REP_CT_LEN);

        if(memcmp(repCounter,eapolKeyFrame->keyReplayCounter,KEYFRAME_REP_CT_LEN))
        {
            /*replay counter mismatch, ignore the packet */
            WIFIH_INFO(("replay counter mismatch, ignore the packet"));
            /*break; */
        }

                
        /*Now compare the Nonce, it should match with that of HM1 */
        if(memcmp(suppSMInfo->hsMsgData.ANonce,eapolKeyFrame->keyNonce,sizeof(WifiNonce)))
        {
            /*nonce mismatch */
            WIFIH_INFO(("Nonce mismatch, ignoring the packet"));
            break;
        }
        

        /* validate the receivede MIC */
        memset(recvdMIC,0,sizeof(recvdMIC));
        memcpy(recvdMIC,eapolKeyFrame->keyMIC,KEY_MIC_LENGTH);
        memset(calculatedMIC,0,sizeof(calculatedMIC));

        memset(eapolKeyFrame->keyMIC,0,KEY_MIC_LENGTH);


        #if 0
        printf("\nReceived MIC = ");
        int temp;
        for(temp = 0; temp < KEY_MIC_LENGTH; temp++)
        {
            printf("%x :",recvdMIC[temp]);
        }

        printf("\n");
        #endif
        
        length = GET_UNALIGNED_16(eapolFrame->packetLength[0],eapolFrame->packetLength[1]);
        length += sizeof(EapolFrame); /*data length */


        suppSMInfo->hsMsgData.encryptionType = suppSMInfo->hsMsgData.keyInfo & EAPOL_KEY_DESC_TYPE_MASK;            

        if(suppSMInfo->hsMsgData.encryptionType == EAPOL_KEY_DESC_TYPE_CCMP)
        {
            /*//MIC is hmac-sha1 */
            if(wifi_hmac_sha1(suppSMInfo->hsMsgData.keys.kck,KCK_KEY_LENGTH ,(uint8_t *)eapolFrame, length,calculatedMIC))
            {
                WIFIH_INFO(("MIC Generation failed.."));
                break;
            }
        }
        else
        {
            /*MIC is hmac-md5 */
            if(wifi_hmac_md5(suppSMInfo->hsMsgData.keys.kck,KCK_KEY_LENGTH,(uint8_t *)eapolFrame, length,calculatedMIC))
            {
                WIFIH_INFO(("MIC Generation failed.."));
                break;
            }
        }
        
            
        
        /*now compare the calculated mic with the received mic */
        if(memcmp(recvdMIC,calculatedMIC,KEY_MIC_LENGTH))
        {
            WIFIH_INFO(("MIC Mismatch.."));
            break;
        }
        
        
        /*store the replay counter for HM4 */
        memcpy(suppSMInfo->hsMsgData.keyReplayCounter,eapolKeyFrame->keyReplayCounter,sizeof(eapolKeyFrame->keyReplayCounter));

        /*copy the key RSC, required to set the GTK */
        memcpy(suppSMInfo->hsMsgData.keyRSC,eapolKeyFrame->keyRSC,RSC_KEY_LENGTH);
            
        /*Have to decrypt the Key data if encrypted */
        length = GET_UNALIGNED_16(eapolKeyFrame->keyDataLength[0],eapolKeyFrame->keyDataLength[1]);

        suppSMInfo->hsMsgData.gtkPresent = false;
        if(suppSMInfo->hsMsgData.keyDataEncrypted)
        {
            /* GTK present, decrypt the key data */
            WIFIH_INFO(("Need to decrypt the key data field"));     
            wifi_eapol_decrypt_key_data(suppSMInfo,eapolKeyFrame,length,eapolKeyFrame->keyInfo[1] & 0x07);          
        }

        /*
            After processing Handshake Message 3, we need to send Handshake message 4
            and then install the keys. 
        */      
        wifi_eapol_send_hm4(suppSMInfo);
        wifi_supp_install_keys(suppSMInfo->ifName,WIFI_SUPP_PAE_INSTALL_ALL_KEYS);

        if(suppSMInfo->hsMsgData.gtkPresent)
        {
            /* 4 Way handshake is completed. Set the supplicant state to authorized */
            wifi_supp_set_port_authorized(suppSMInfo->ifName,1);
        }
                
        retval = 0;

    }while(0);

    WIFIH_INFO(("freeing the eapBuf data"));

    WIFIH_EXIT(retval);
    return retval;
}


/**
*   @brief This function processes the Group handshake message 1. This message contains the GTK key which has to be 
*          extracted and decrypted using aes_unwrap for CCMP or rc4_skip for TKIP
*/
static int wifi_eapol_process_grp_hs_ms1(WifiSuppSMInfo *suppSMInfo,void *data)
{
    int retval;
    L2MacHeader *l2Header;
    EapolFrame *eapolFrame;
    EapolKeyFrame *eapolKeyFrame;
    uint8_t recvdMIC[SHA1_MAC_LEN];
    uint8_t calculatedMIC[SHA1_MAC_LEN];
    int length;
    WifiTkipKey *tkipKey;
    uint8_t swpBuf[TKIP_TX_MIC_LENGTH];
    
    WIFIH_ENTER();
    do
    {
        retval = -1;

        l2Header = (L2MacHeader *)data;
        eapolFrame = (EapolFrame *)(l2Header + 1);
        eapolKeyFrame = (EapolKeyFrame *)(eapolFrame + 1);
            
        suppSMInfo->hsMsgData.keyInfo = GET_UNALIGNED_16(eapolKeyFrame->keyInfo[0],eapolKeyFrame->keyInfo[1]);      


        /*if ACK bit set, store key replay counter */
        if(suppSMInfo->hsMsgData.keyInfo & EAPOL_KEY_DESC_ACK_MASK)
        {
            memcpy(suppSMInfo->hsMsgData.keyReplayCounter,eapolKeyFrame->keyReplayCounter,sizeof(eapolKeyFrame->keyReplayCounter));
        }

        /*check if  Encrypted key data bit is set */
        if((suppSMInfo->hsMsgData.keyInfo & EAPOL_KEY_DESC_ENCR_MASK))
        {
            WIFIH_INFO(("encrypted key data bit is set"));
            /*encrypted key data bit is set */
            suppSMInfo->hsMsgData.keyDataEncrypted = true;          
        }
        else
        {
            WIFIH_INFO(("encrypted key data bit is not set, still setting to true"));
            suppSMInfo->hsMsgData.keyDataEncrypted = true;  
        }
        
        suppSMInfo->hsMsgData.encryptionType = suppSMInfo->hsMsgData.keyInfo & EAPOL_KEY_DESC_TYPE_MASK;

        WIFIH_INFO(("encryptionType = %d",suppSMInfo->hsMsgData.encryptionType));
        
        /*validate the MIC */
        memset(recvdMIC,0,sizeof(recvdMIC));
        memcpy(recvdMIC,eapolKeyFrame->keyMIC,KEY_MIC_LENGTH);
        memset(calculatedMIC,0,sizeof(calculatedMIC));

        memset(eapolKeyFrame->keyMIC,0,KEY_MIC_LENGTH);

        length = GET_UNALIGNED_16(eapolFrame->packetLength[0],eapolFrame->packetLength[1]);
        length += sizeof(EapolFrame); /*data length */
        if(suppSMInfo->hsMsgData.encryptionType == EAPOL_KEY_DESC_TYPE_CCMP)
        {
            /*//MIC is hmac-sha1 */
            WIFIH_INFO(("Using hmac-sha1 to generate MIC"));
            if(wifi_hmac_sha1(suppSMInfo->hsMsgData.keys.kck,KCK_KEY_LENGTH ,(uint8_t *)eapolFrame, length,calculatedMIC))
            {
                WIFIH_INFO(("MIC Generation failed.."));                
                break;
            }
        }
        else
        {
            WIFIH_INFO(("Using hmac-md5 to generate MIC"));
            /*MIC is hmac-md5 */
            if(wifi_hmac_md5(suppSMInfo->hsMsgData.keys.kck,KCK_KEY_LENGTH,(uint8_t *)eapolFrame, length,calculatedMIC))
            {
                WIFIH_INFO(("MIC Generation failed.."));
                break;
            }
        }

        WIFIH_INFO(("Comparing the MIC"));
        /*now compare the calculated mic with the received mic */
        if(memcmp(recvdMIC,calculatedMIC,KEY_MIC_LENGTH))
        {
            WIFIH_INFO(("MIC Mismatch.."));
            /*break; */
        }

        /*store the replay counter for Group HM2  */
        memcpy(suppSMInfo->hsMsgData.keyReplayCounter,eapolKeyFrame->keyReplayCounter,sizeof(eapolKeyFrame->keyReplayCounter));

        /*copy the key RSC, required to set the GTK */
        memcpy(suppSMInfo->hsMsgData.keyRSC,eapolKeyFrame->keyRSC,RSC_KEY_LENGTH);
            
        /*Have to decrypt the Key data if encrypted */
        length = GET_UNALIGNED_16(eapolKeyFrame->keyDataLength[0],eapolKeyFrame->keyDataLength[1]);

        if(length != CCMP_KEY_LENGTH && length != TKIP_KEY_LENGTH)
        {
            WIFIH_INFO(("Invalid Key Length : length = %d",length));
            break;
        }

        suppSMInfo->hsMsgData.gtkPresent = false;
        memset(&suppSMInfo->hsMsgData.gtk,0,sizeof(suppSMInfo->hsMsgData.gtk));
        if(suppSMInfo->hsMsgData.keyDataEncrypted)
        {
            WIFIH_INFO(("Need to decrypt the key data field : length = %d",length));        
            
            wifi_eapol_decrypt_key_data(suppSMInfo,eapolKeyFrame,length,eapolKeyFrame->keyInfo[1] & 0x07);          
        }

        /*data has been decrypted */  
        if((eapolKeyFrame->keyInfo[1] & 0x07) == EAPOL_KEY_DESC_TYPE_NO_CCMP)
        {
            WIFIH_INFO(("EAPOL_KEY_DESC_TYPE_NO_CCMP"));
            suppSMInfo->hsMsgData.gtk.type = (length == CCMP_KEY_LENGTH) ? WIFI_KEY_TYPE_CCMP : WIFI_KEY_TYPE_TKIP;            
            suppSMInfo->hsMsgData.gtk.keyIndex = (suppSMInfo->hsMsgData.keyInfo & EAPOL_KEY_DESC_WPA_KEY_INDEX_MASK) >> 4;
            WIFIH_INFO(("KEY INDEX = %d",suppSMInfo->hsMsgData.gtk.keyIndex));

            /*copy the key */
            tkipKey = (WifiTkipKey *)(eapolKeyFrame + 1);
            

            /*first swap the tx_mic and rx_mix */
            memcpy(swpBuf,tkipKey->tx_mic,TKIP_TX_MIC_LENGTH);
            memcpy(tkipKey->tx_mic,tkipKey->rx_mic,TKIP_TX_MIC_LENGTH);
            memcpy(tkipKey->rx_mic,swpBuf,TKIP_TX_MIC_LENGTH);
                    
            memcpy(suppSMInfo->hsMsgData.gtk.u.TKIP.key,tkipKey->key,length);

            /*set the flags */
            suppSMInfo->hsMsgData.gtk.flags |= WIFI_KEY_GROUPWISE;

            /*copy the keyRSC */
            memcpy(suppSMInfo->hsMsgData.gtk.keyRSC,suppSMInfo->hsMsgData.keyRSC,RSC_KEY_LENGTH);

            memset(suppSMInfo->hsMsgData.gtk.addr ,0xff,sizeof(XWifiMacAddress));
            suppSMInfo->hsMsgData.gtkPresent = true;
        }        
        
        WIFIH_INFO(("KEY INDEX = %d",suppSMInfo->hsMsgData.gtk.keyIndex));
        /*suppSMInfo->hsMsgData.gtk.keyIndex = 1; */
        
            
        /*
            We need to first install the GTK keys and 
            then send the group handshake message 2
        */
                
        wifi_supp_install_keys(suppSMInfo->ifName,WIFI_SUPP_PAE_INSTALL_GTK_KEYS);
        wifi_eapol_send_hm4(suppSMInfo);

        /* 4 Way + 2 Way Group handhshake is completed */
        wifi_supp_set_port_authorized(suppSMInfo->ifName,1);
        retval = 0;
    }while(0);

    WIFIH_EXIT(retval);
    return retval;
}



static unsigned char wifi_validate_l2_frame_for_eapol(WifiSuppSMInfo *suppSMInfo,L2MacHeader *l2Header)
{
    /*validate the received message */
    uint16_t paeType;

    #if 0
    printf("\nDestination address received");
    int t = 0;

    
    for(t = 0; t < 6; t++)
        printf("%x :",l2Header->destAddr[t]);

    printf("\nDestination address :");
    for(t = 0; t < 6; t++)
        printf("%x :",ifaceSuppInfo->hsMsgData.stationAddr[t]);

    printf("\nSource address received");

    for(t = 0; t < 6; t++)
        printf("%x :",l2Header->srcAddr[t]);

    printf("\nsource address :");
    for(t = 0; t < 6; t++)
        printf("%x :",ifaceSuppInfo->hsMsgData.apAddr[t]);

    printf("\n");
    #endif
    

    if(!suppSMInfo->hsMsgData.stationAddr)
    {
        WIFIH_INFO(("Station Address not set... returning error"));
        return 0;
    }

    if(!suppSMInfo->hsMsgData.apAddr)
    {
        WIFIH_INFO(("AP  Address not set... returning error"));
        return 0;
    }
     
    /*destination address */
    if(memcmp(l2Header->destAddr,suppSMInfo->hsMsgData.stationAddr,sizeof(XWifiMacAddress)))
    {
        WIFIH_INFO(("dest addr mismatch"));
        /*this packet is not meant for us, ignore it */
        return 0;
    }

    /*source address */
    if(memcmp(l2Header->srcAddr,suppSMInfo->hsMsgData.apAddr,sizeof(XWifiMacAddress)))
    {
        WIFIH_INFO(("src addr mismatch"));
        
        /*this packet has not come from Access point, ignore it */
        return 0;
    }

    paeType = GET_UNALIGNED_16(l2Header->paeType[0],l2Header->paeType[1]);
    
    if(paeType  != PAE_PACKET_TYPE)
    {
        WIFIH_INFO(("pae type does not match"));
        return 0; /*pae type does not match */
    }


    return 1;
}


static void wifi_inc_replay_counter(uint8_t *repCounter,int len)
{   

    while(len)
    {
        len--;
        repCounter[len]++;
        if(repCounter[len])
            break;      
    }
}

static int wifi_eapol_decrypt_key_data(void *data,EapolKeyFrame *eapolKeyFrame,int length,uint8_t type)
{
    int res = -1;
    unsigned long ie_attributes[WIFI_IE_ATTR_MAX];
    struct ieattr *ieattr;
    uint8_t *decryptBuf = NULL;
    uint8_t *encryptData;
    WifiSuppSMInfo *suppSMInfo;

    
    if(length == 0)
        return res;

    WIFIH_ENTER();
    encryptData = (uint8_t *)(eapolKeyFrame + 1);

    WIFIH_INFO(("enc type = %d : length = %d",type,length));

    suppSMInfo = (WifiSuppSMInfo *)data;
    switch(type)
    {
        case EAPOL_KEY_DESC_TYPE_NO_CCMP:
        {
            uint8_t keyiv[32];
            WIFIH_INFO(("EAPOL_KEY_DESC_TYPE_NO_CCMP"));
            
            /*copy the iv */
            memcpy(keyiv,eapolKeyFrame->keyIV,16);
            memcpy(keyiv + 16,suppSMInfo->hsMsgData.keys.kek,16);

            WIFIH_INFO(("calling rc4_skip"));
            res = wifi_rc4_skip(keyiv, 32, 256,encryptData, length);

            if(res)
            {
                WIFIH_INFO(("wifi_rc4_skip failed"));
                res = -1;
                break;
            }
            
            break;
        }
        case EAPOL_KEY_DESC_TYPE_CCMP:
        {
            
            length -= 8; /*AES unwrap adds extra 8 bytes */
            decryptBuf = malloc(length);

            if(decryptBuf == NULL)
                return -1;

                        
                       
            res = wifi_aes_unwrap(suppSMInfo->hsMsgData.keys.kek, length / 8,encryptData,decryptBuf);

            
            if(res)
            {
                WIFIH_INFO(("wifi_aes_unwrap failed"));
                res = -1;
                free(decryptBuf);
                break;
            }
            
            
                       
            memset(ie_attributes,0,sizeof(ie_attributes));          
            wifi_ie_parse_attributes(decryptBuf, length, ie_attributes);

            if(ie_attributes[WIFI_IE_ATTR_WLAN_EID_WPA])
            {
                WIFIH_INFO(("WIFI_IE_ATTR_WLAN_EID_WPA tag found. extracting GTK KDE"));
                ieattr = (struct ieattr *)ie_attributes[WIFI_IE_ATTR_WLAN_EID_WPA];
                wifi_eapol_extract_gtk_kde(IE_ATTR_DATA_LOC(ieattr),ieattr->ieLength,suppSMInfo);
            }
            
            free(decryptBuf);
            break;
        }
    }

    WIFIH_EXIT(res);
    return res;
}


static int wifi_eapol_extract_gtk_kde(void *data,int length,WifiSuppSMInfo *suppSMInfo)
{
    struct kde_802_11 *kde = (struct kde_802_11 *)data;
    struct gtk_kde *gtk_kde;

    WIFIH_ENTER();

    WIFIH_INFO(("length = %d",length));
    if(length - (sizeof(struct kde_802_11) + sizeof(struct gtk_kde)) > TK_KEY_LENGTH) /*length of the key is invalid */
    {
        WIFIH_INFO(("Invalid length"));
        return -1;
    }

    
    if(memcmp(kde->oui,KDE_OUI,OUI_LENGTH))
    {
        WIFIH_INFO(("KDEOUI MISMATCH"));
        return -1;
    }

    if(kde->type != KDE_TYPE_GTK)
    {
        WIFIH_INFO(("KDE TYPE IS NOT GTK"));
        return -1;
    }

    gtk_kde = (struct gtk_kde *)(kde + 1); 

    /*extract the keyId */
    suppSMInfo->hsMsgData.gtkKeyInfo = gtk_kde->keyInfo;
    suppSMInfo->hsMsgData.gtk.keyIndex = (gtk_kde->keyInfo & GTK_KDE_KEY_ID_MASK);


    WIFIH_INFO(("GTK Key Info = [%x] : Key Index = [%d]",suppSMInfo->hsMsgData.gtkKeyInfo,suppSMInfo->hsMsgData.gtk.keyIndex));

    if(gtk_kde->keyInfo & GTK_KDE_TX_MASK)
    {
        suppSMInfo->hsMsgData.gtk.flags |= WIFI_KEY_SET_TX;
    }
        

    /*extract the key */
    length -= (sizeof(struct kde_802_11) + sizeof(struct gtk_kde));

    if(length == CCMP_KEY_LENGTH)
    {
        suppSMInfo->hsMsgData.gtk.type = WIFI_KEY_TYPE_CCMP;
        memcpy(suppSMInfo->hsMsgData.gtk.u.CCMP.key,(uint8_t *)(gtk_kde + 1),length);
    }
    else if(length == TKIP_KEY_LENGTH)
    {
        suppSMInfo->hsMsgData.gtk.type = WIFI_KEY_TYPE_TKIP;

        /*need to swap the tx_mic and rx_mic */
        WifiTkipKey *tkipKey = (WifiTkipKey *)(gtk_kde + 1);
        uint8_t swpBuf[TKIP_TX_MIC_LENGTH];
        
        /*swap the tx_mic and rx_mix */
        memcpy(swpBuf,tkipKey->tx_mic,TKIP_TX_MIC_LENGTH);
        memcpy(tkipKey->tx_mic,tkipKey->rx_mic,TKIP_TX_MIC_LENGTH);
        memcpy(tkipKey->rx_mic,swpBuf,TKIP_TX_MIC_LENGTH);

        
        memcpy(suppSMInfo->hsMsgData.gtk.u.TKIP.key,tkipKey->key,length);
        
    }
    else
    {
        WIFIH_INFO(("Invalid Key length.."));
        return -1;
    }
    

    /*copy the keyRSC */
    memcpy(suppSMInfo->hsMsgData.gtk.keyRSC,suppSMInfo->hsMsgData.keyRSC,RSC_KEY_LENGTH);

    suppSMInfo->hsMsgData.gtk.flags |= WIFI_KEY_GROUPWISE;
    memset(suppSMInfo->hsMsgData.gtk.addr ,0xff,sizeof(XWifiMacAddress));
    suppSMInfo->hsMsgData.gtkPresent = true;
    
    WIFIH_EXIT_VOID();
    
    return 0;   
}


#ifdef WIFI_HELPER_DEBUG
static void wifi_eapol_dump_packet(void *packet)
{
    L2MacHeader *l2Header;
    EapolFrame  *eapolFrame;
    EapolKeyFrame *eapolKeyFrame;
    int i;
    int j;
    char tempBuffer[1024];
    int len;
    uint8_t *ptr;


    l2Header = (L2MacHeader *)packet;

    memset(tempBuffer,0,sizeof(tempBuffer));
    sprintf(tempBuffer,"Dest MAC Addr - ");
    for(i = 0; i < 6; i++)
    {
        len = strlen(tempBuffer);
        sprintf(tempBuffer + len,"%2x ",l2Header->destAddr[i]);
    }
    WIFIH_INFO(("%s",tempBuffer));

    memset(tempBuffer,0,sizeof(tempBuffer));
    sprintf(tempBuffer,"Source MAC Addr - ");
    for(i = 0; i < 6; i++)
    {
        len = strlen(tempBuffer);
        sprintf(tempBuffer + len,"%2x ",l2Header->srcAddr[i]);
    }
    WIFIH_INFO(("%s",tempBuffer));
    
    
    WIFIH_INFO(("PAE TYPE : [%x %x]",l2Header->paeType[0],l2Header->paeType[1]));
    
    eapolFrame = (EapolFrame *)( (char *)l2Header + sizeof(L2MacHeader));
    
    WIFIH_INFO(("Eapol Version - [%x]",eapolFrame->version));
    WIFIH_INFO(("Eapol Packet Type - [%x]",eapolFrame->packetType));
    WIFIH_INFO(("Eapol Length - [%d %d]",eapolFrame->packetLength[0],eapolFrame->packetLength[1]));

    eapolKeyFrame = (EapolKeyFrame *)( (char *)eapolFrame + sizeof(EapolFrame));

    WIFIH_INFO(("Eapol Key Descriptor - [%x]",eapolKeyFrame->descType));
    WIFIH_INFO(("Eapol Key Info - [%x %x]",eapolKeyFrame->keyInfo[0],eapolKeyFrame->keyInfo[1]));
    WIFIH_INFO(("Eapol Key Length - [%x %x]",eapolKeyFrame->keyLength[0],eapolKeyFrame->keyLength[1]));

    memset(tempBuffer,0,sizeof(tempBuffer));
    sprintf(tempBuffer,"Eapol Key Replay Counter - ");
    for(i = 0; i < 8; i++)
    {
        len = strlen(tempBuffer);
        sprintf(tempBuffer + len,"%2x ",eapolKeyFrame->keyReplayCounter[i]);
    }
    
    WIFIH_INFO(("%s",tempBuffer));

    memset(tempBuffer,0,sizeof(tempBuffer));
    sprintf(tempBuffer,"Eapol Key Nonce - ");
    for(i = 0; i < sizeof(WifiNonce); i++)
    {
        len = strlen(tempBuffer);
        sprintf(tempBuffer + len,"%2x ",eapolKeyFrame->keyNonce[i]);
    }
    
    WIFIH_INFO(("%s",tempBuffer));

     memset(tempBuffer,0,sizeof(tempBuffer));
    sprintf(tempBuffer,"Eapol Key IV - ");
    for(i = 0; i < 16; i++)
    {
        len = strlen(tempBuffer);
        sprintf(tempBuffer + len,"%2x ",eapolKeyFrame->keyIV[i]);
    }
    
    WIFIH_INFO(("%s",tempBuffer));

    memset(tempBuffer,0,sizeof(tempBuffer));
    sprintf(tempBuffer,"Eapol Key RSC - ");
    for(i = 0; i < 8; i++)
    {
        len = strlen(tempBuffer);
        sprintf(tempBuffer + len,"%2x ",eapolKeyFrame->keyRSC[i]);
    }
    
    WIFIH_INFO(("%s",tempBuffer));

    memset(tempBuffer,0,sizeof(tempBuffer));
    sprintf(tempBuffer,"Eapol Key Id - ");
    for(i = 0; i < 8; i++)
    {
        len = strlen(tempBuffer);
        sprintf(tempBuffer + len,"%2x ",eapolKeyFrame->keyId[i]);
    }
    
    WIFIH_INFO(("%s",tempBuffer));

    memset(tempBuffer,0,sizeof(tempBuffer));
    sprintf(tempBuffer,"Eapol Key MIC - ");
    for(i = 0; i < KEY_MIC_LENGTH; i++)
    {
        len = strlen(tempBuffer);
        sprintf(tempBuffer + len,"%2x ",eapolKeyFrame->keyMIC[i]);
    }
    
    WIFIH_INFO(("%s",tempBuffer));

    WIFIH_INFO(("Eapol Key Data Length - [%x %x]",eapolKeyFrame->keyDataLength[0],eapolKeyFrame->keyDataLength[1]));
    
    j = GET_UNALIGNED_16(eapolKeyFrame->keyDataLength[0],eapolKeyFrame->keyDataLength[1]);
    
    ptr = (uint8_t *)( (char *)eapolKeyFrame + sizeof(EapolKeyFrame));

    memset(tempBuffer,0,sizeof(tempBuffer));
    sprintf(tempBuffer,"Eapol Key Data  - ");
    for(i = 0; i < j; i++)
    {
        len = strlen(tempBuffer);
        sprintf(tempBuffer + len,"%2x ",ptr[i]);
    }

    WIFIH_INFO(("%s",tempBuffer));
}


#else
static void wifi_eapol_dump_packet(void *packet)
{
    
}
#endif


#endif /* WIFI_SUPP_SM_SUPPORT */


