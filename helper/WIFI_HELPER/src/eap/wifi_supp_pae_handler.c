/**
*   @file wifi_supp_pae_handler.c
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

#include "wifi_manager.h"
//#include "wifi_supp_pae_sm.h"
#include "wifi_handler.h"
#include "wifi_connect_sm.h"
#include "wifi_timer.h"
#include "wifi_pae.h"
#include "wifi_poll_handler.h"
#include "wifi_event_manager.h"
#include "wifi_enc.h"
#include "wifi_supp_be_eapol.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <poll.h>
#include <pthread.h>
#include <fcntl.h>
#include <unistd.h>
/*
    global variables    
*/

int wifi_supp_pae_set_event(const char *ifName,int suppPaeEvent,int privEvent)
{
    WIFIH_INFO(("!!!STUBBED!!!"));
    return -1;
}

int wifi_supp_pae_handle_event(uint32_t clientId, WifiEventData *eventData)
{
    WIFIH_INFO(("!!!STUBBED!!!"));
    return -1;
}


#ifdef WIFI_SUPP_SM_SUPPORT
static int wifi_pae_install_keys(void *data,int event);

int wifi_init_supp_sm(const char *ifName)
{
    WifiIfaceObject *ifaceObject;    
    WifiSuppSMInfo *suppSMInfo;

    WIFIH_ENTER();
    /* get the WifiIfaceObject for this interface */
    ifaceObject = getWifiInterfaceObject(ifName);

    if(!ifaceObject)
    {
        WIFIH_INFO(("Invalid interface [%s]",ifName));
        WIFIH_EXIT_VOID();
        return -1;
    }

    suppSMInfo = getWifiSuppSMInfo(ifName);

    suppSMInfo->ifName = ifaceObject->ifName;
    suppSMInfo->ifIndex = ifaceObject->ifIndex;
    suppSMInfo->suppPortStatus = PORT_UNAUTHORIZED;
    suppSMInfo->suppState = SUPP_PAE_STATE_LOGOFF;

    suppSMInfo->paeL2SockFd = ifaceObject->paeL2SockFd;

    memset(&suppSMInfo->hsMsgData,0,sizeof(suppSMInfo->hsMsgData));


    WIFIH_EXIT_VOID();
    return 0;
}

int wifi_supp_init_handshake(const char *ifName)
{
    WifiSuppSMInfo *suppSMInfo;  
    WifiIfaceObject *ifaceObject; 
    WifiConnectedAPData *connectedAPInfo = NULL;
    WifiScanInfoList *accessPointInfo;
    
    ifaceObject = getWifiInterfaceObject(ifName);
    suppSMInfo = getWifiSuppSMInfo(ifName);

    if(!ifaceObject)
    {
        WIFIH_INFO(("Invalid interface [%s]",ifName));
        WIFIH_EXIT_VOID();
        return -1;
    }

    #if 0
    /* allow initialize handshake if the supplicant state machine state is logoff */
    if(suppSMInfo->suppState != SUPP_PAE_STATE_LOGOFF)
    {
        WIFIH_INFO(("Supplcant state for interface [%s] is not SUPP_PAE_STATE_LOGOFF. The state is [%d] ",ifName,suppSMInfo->suppState));
        WIFIH_EXIT_VOID();
        return -1;
    }
    #endif

    /* set the supplicant state to SUPP_PAE_STATE_AUTHENTICATING */
    suppSMInfo->suppState = SUPP_PAE_STATE_AUTHENTICATING;
    
    connectedAPInfo = getWifiConnectedAPInfo(ifName);

    if(!connectedAPInfo || !connectedAPInfo->connectedAPInfo)
    {
        WIFIH_INFO(("connectedAPInfo is NULL for interface [%s]",ifName));
        WIFIH_EXIT_VOID();
        return -1;
    }
    memset(&suppSMInfo->hsMsgData,0,sizeof(suppSMInfo->hsMsgData));

    memset(&suppSMInfo->hsMsgData,0,sizeof(WifiHS_MSG_INFO));
    if(memcmp(ifaceObject->ifAddr,connectedAPInfo->connectedAPInfo->AP.BSSID,sizeof(XWifiMacAddress)) < 0)
    {
        suppSMInfo->hsMsgData.stationAddr = suppSMInfo->hsMsgData.prfKeyData.minMAC;
        suppSMInfo->hsMsgData.apAddr = suppSMInfo->hsMsgData.prfKeyData.maxMAC;
    }
    else
    {
        suppSMInfo->hsMsgData.stationAddr = suppSMInfo->hsMsgData.prfKeyData.maxMAC;
        suppSMInfo->hsMsgData.apAddr = suppSMInfo->hsMsgData.prfKeyData.minMAC;
    }    

    memcpy(suppSMInfo->hsMsgData.stationAddr,ifaceObject->ifAddr,sizeof(XWifiMacAddress));
    memcpy(suppSMInfo->hsMsgData.apAddr,connectedAPInfo->connectedAPInfo->AP.BSSID,sizeof(XWifiMacAddress));

    suppSMInfo->hsMsgData.ANonce = suppSMInfo->hsMsgData.prfKeyData.minNonce;
    suppSMInfo->hsMsgData.SNonce = NULL;

    suppSMInfo->hsMsgData.encryptionType = connectedAPInfo->encryptionInfo.encryptionType;
        
    if(connectedAPInfo->encryptionInfo.u.WPA.isAscii)
    {   
        WIFIH_INFO(("WPA key is provided as Ascii. Need to calculate passphrase"));
        /* WPA key is ASCII key. Need to generate the passphrase */
        wifi_pbkdf2((const char *)connectedAPInfo->encryptionInfo.u.WPA.u.passphrase.key,(const char *)connectedAPInfo->connectedAPInfo->AP.SSID,
                    suppSMInfo->hsMsgData.psk,XWIFI_WPA_KEY_LENGTH,PBKDF2_ROUNDS);
    }
    else
    {
        WIFIH_INFO(("Copying PSK"));
        memcpy(suppSMInfo->hsMsgData.psk,connectedAPInfo->encryptionInfo.u.WPA.u.PSK,sizeof(XWifiWPAKey));
    }

    accessPointInfo = (WifiScanInfoList *)container_of(connectedAPInfo->connectedAPInfo,WifiScanInfoList,scanInfo);       
    suppSMInfo->ieattr = (struct ieattr *)wifi_ie_get_ie(accessPointInfo->ielist,(connectedAPInfo->encryptionInfo.encryptionType == XWIFI_ENCRYPTION_WPA) ? WIFI_IE_WPA : WIFI_IE_RSN );

    WIFIH_EXIT_VOID();
    return 0;
}


int wifi_supp_handle_l2_packet(const char *ifName)
{
    WifiIfaceObject *ifaceObject;
    WifiSuppSMInfo *suppSMInfo;
    
    WIFIH_ENTER();

    ifaceObject = getWifiInterfaceObject(ifName);
    if(!ifaceObject)
        return -1;

    suppSMInfo = getWifiSuppSMInfo(ifName);

    WIFIH_INFO(("Supplicant State machine state is [%d]",suppSMInfo->suppState));
    switch(suppSMInfo->suppState)
    {
        case SUPP_PAE_STATE_AUTHENTICATING:
        case SUPP_PAE_STATE_CONNECTING:
        case SUPP_PAE_STATE_AUTHENTICATED:     
            break;

        default:
            WIFIH_INFO(("Supplicant State machine state is not in proper state.. Ignoring this message"));
            wifi_eapb_delete_list();
            return -1;
            
    }
    
    return wifi_eapol_process_hm(suppSMInfo);    
}

int wifi_supp_install_keys(const char *ifName, int event)
{
    WifiSuppSMInfo *suppSMInfo = getWifiSuppSMInfo(ifName);

    WIFIH_ENTER();
    wifi_pae_install_keys(suppSMInfo, event);

    WIFIH_EXIT_VOID();
    return 0;
}


int wifi_supp_clear_keys(const char *ifName)
{
    WifiIfaceObject *ifaceObject;

    WIFIH_ENTER();

    ifaceObject = getWifiInterfaceObject(ifName);

    if(!ifaceObject)
    {
        return -1;
    }
    
    if(ifaceObject->configOps->clear_keys)
        ifaceObject->configOps->clear_keys(ifName);
    

    WIFIH_EXIT_VOID();

    return 0;
}



int wifi_supp_set_port_authorized(const char *ifName, int value)
{
    WifiSuppSMInfo *suppSMInfo;  
    WifiIfaceObject *ifaceObject;


    ifaceObject = getWifiInterfaceObject(ifName);

    if(!ifaceObject)
        return -1;
    
    suppSMInfo = getWifiSuppSMInfo(ifName);


    if(value)          
        suppSMInfo->suppState = SUPP_PAE_STATE_AUTHENTICATED;
    else
        suppSMInfo->suppState = SUPP_PAE_STATE_DISCONNECTED;

    if(ifaceObject->configOps->set_port_authorized)
    {
        ifaceObject->configOps->set_port_authorized(ifName,value);
    }

    /* set the manager sleep to the default one */
    wifi_manager_set_sleep_time(WIFI_MANAGER_DEFAULT_SLEEP_TIME);
    return 0;
}



static int wifi_pae_install_keys(void *data,int event)
{
    WifiSuppSMInfo *suppSMInfo = (WifiSuppSMInfo *)data;
    WifiWpaKeys wpaKeys;
    WifiWpaKeyInfo *wpaK = NULL;
    WifiIfaceObject *ifaceObject;
    int res = -1;
    
    int i = 0;
    uint8_t noOfKeys = 0;
    
    WIFIH_ENTER();
    do
    {
        ifaceObject = getWifiInterfaceObject(suppSMInfo->ifName);
        if(!ifaceObject)
            break;
        
        if(suppSMInfo->hsMsgData.gtkPresent)
            noOfKeys++;
        
        if(event == WIFI_SUPP_PAE_INSTALL_ALL_KEYS)
        {
            noOfKeys++;
        }

        E_CND_BREAK((!noOfKeys));
        
        memset(&wpaKeys,0,sizeof(WifiWpaKeys));

        
        
        wpaK = calloc(noOfKeys,sizeof(WifiWpaKeyInfo));
        wpaKeys.keys = wpaK;
        wpaKeys.noOfKeys = noOfKeys;
        

        if(event == WIFI_SUPP_PAE_INSTALL_ALL_KEYS)
        {
            if(suppSMInfo->hsMsgData.keyLength == CCMP_KEY_LENGTH)
            {
                WIFIH_INFO(("CCMP_KEY_LENGTH"));
                wpaK->type = WIFI_KEY_TYPE_CCMP;
            }
            else if(suppSMInfo->hsMsgData.keyLength == TKIP_KEY_LENGTH)
            {
                WIFIH_INFO(("TKIP_KEY_LENGTH"));
                wpaK->type = WIFI_KEY_TYPE_TKIP;
            }
            else
            {
                /*invalid key length */
                break;
            }

            memcpy(wpaK->addr,suppSMInfo->hsMsgData.apAddr,sizeof(XWifiMacAddress));

            wpaK->flags |= WIFI_SET_KEY_DEFAULT; 
            wpaK->flags |= WIFI_KEY_SET_TX;
            wpaK->keyIndex = 0;
            
            /*copy the ptk key */
            memcpy(wpaK->u.CCMP.key,suppSMInfo->hsMsgData.keys.tk.tk,suppSMInfo->hsMsgData.keyLength);        

            i++;        
        }
        
        /*copy the gtk key, if present */
        if(suppSMInfo->hsMsgData.gtkPresent)
        {
            memcpy(wpaK + i,&suppSMInfo->hsMsgData.gtk,sizeof(WifiWpaKeyInfo));      
        }


        if(ifaceObject->configOps->install_wps_keys)
            ifaceObject->configOps->install_wps_keys(&wpaKeys,suppSMInfo->ifName); 
        
        free(wpaK);
        res = 0;
        
    }while(0);

    
    WIFIH_EXIT(res);
    return res;    
}

#else

/**
*   @brief If WIFI_SUPP_SM_SUPPORT is not defined, then just delete the received EAPOL Packet from the EAP List 
*/
int wifi_supp_handle_l2_packet(const char *ifName)
{
    return 0;
}


int wifi_init_supp_sm(const char *ifName)
{
    WifiIfaceObject *ifaceObject;    
    WifiSuppSMInfo *suppSMInfo;

    WIFIH_ENTER();
    /* get the WifiIfaceObject for this interface */
    ifaceObject = getWifiInterfaceObject(ifName);

    if(!ifaceObject)
    {
        WIFIH_INFO(("Invalid interface [%s]",ifName));
        WIFIH_EXIT_VOID();
        return -1;
    }

    suppSMInfo = getWifiSuppSMInfo(ifName);

    suppSMInfo->ifName = ifaceObject->ifName;
    suppSMInfo->ifIndex = ifaceObject->ifIndex;
    suppSMInfo->suppPortStatus = PORT_UNAUTHORIZED;
    suppSMInfo->suppState = SUPP_PAE_STATE_LOGOFF;

    suppSMInfo->paeL2SockFd = ifaceObject->paeL2SockFd;


    return 0;
}


int wifi_supp_init_handshake(const char *ifName)
{
    WIFIH_INFO(("!!!STUBBED!!!!"));

    return 0;
}

#endif /* WIFI_SUPP_SM_SUPPORT */






int wifi_supp_set_state(const char *ifName, int suppState)
{
    WifiSuppSMInfo *suppSMInfo;  

    suppSMInfo = getWifiSuppSMInfo(ifName);

    if(!suppSMInfo)
        return -1;

    suppSMInfo->suppState = suppState;
    #if 0
    switch(suppState)
    {
        case SUPP_PAE_STATE_DISCONNECTED:
            
            
    }
    #endif
    return 0;
}
    
int wifi_supp_logoff(const char *ifName)
{
    WifiSuppSMInfo *suppSMInfo;  

    suppSMInfo = getWifiSuppSMInfo(ifName);

    if(suppSMInfo)
    {
        suppSMInfo->suppState = SUPP_PAE_STATE_LOGOFF;
    }

    return 0;
}


