/*****************************************************************************
*  Copyright (c) 2009  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         :  Genie Tool Support
*  Task/Module Name     :  HDI to CDI Conversion Layer
*  File Name            :  shim_genie.c
*  Author               :  neetan
*  Originated           :  14/May/2014
*
******************************************************************************
*
*  Modification History  (Ref. CVS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   neetan $$Date:   14 05 2014   $*
******************************************************************************/
/*
CQ(s) Fixed:
------------
CQ=>ULive02068559  - Genie Tool Support: For (IR & FP) Keys and Front End Support (SAT) CI_479, Removed warnings CI_480
CQ=>ULive02210192 - Genie Tool Support: For HDMI CI_481, Removing Warnings CI_482
CQ=>ULive02230421  - Genie Tool Support: For USB Device CI_499
CQ=>ULive02244982 - Genie Tool Support: Front End Support (CABLE & TERRESTRIAL) CI_515
CQ=>ULive02253345 - Fixing the compilation issues for genie tool support CI_517
CQ=>ULive02325974 - Fixing compilation issue for genie tool support.
CQ=>ULive02347575 - Fixing Compilation issue on CABLE Front End for Genie Tool Support CI_532
CQ=>ULive02351622 - Genie Tool Support : Fixing IR/FP Key Issue CI_534
CQ=>ULive02358009 - [ASTRO][GENIE] Genie changes for Simulation Wifi Dongle Plug-in/Plug-out
CQ=>ULive02380415-[Genie] Genie Changes for simulating device-unconnected status on stb boot-up
*/

#include <stdlib.h>
#include "shim_usrio_priv.h"
#include "shim_fe_inc.h"
#include "shim_satellite_fe_inc.h"
#include "shim_genie.h"
#include "shim_decoder.h"
#include "hdishim_av.h"
#include "hdmi.h"
#include "shim_hdmi.h"
#include "osw_iface.h"
#include "osw_pnp.h"
#include "xhotplug.h"
#ifdef TERRESTRIAL_FRONTEND_SUPPORTED
#include "shim_terrestrial_fe_inc.h"
#endif
#ifdef CABLE_FRONTEND_SUPPORTED
#include "shim_cable_fe_inc.h"
#endif
#if defined(SHIM_USB_HOTPLUG_WIFI_SUPPORT) || defined (SHIM_CONFIG_WIFI_SUPPORT) 
#include "osw_wifi.h"
#include "nds/xwifi.h"
#endif  /* SHIM_USB_HOTPLUG_WIFI_SUPPORT */



/******************************************************************************
 *  Variable declaration
 *******************************************************************************/

#ifdef SHIM_GENIE_TOOL_SUPPORT
#ifdef SAT_FRONTEND_SUPPORTED
extern SHIM_SATELLITE_FE_STATUS gSATFE;
#endif
extern SHIM_USER_KEY  gUserKey;
extern SHIM_USERIO_IR_DEVICE gRemote;
#ifdef CABLE_FRONTEND_SUPPORTED
extern SHIM_CABLE_FE_STATUS  gCABLEFE[];
#endif
#ifdef TERRESTRIAL_FRONTEND_SUPPORTED
extern SHIM_TERRESTRIAL_FE_STATUS gTERRFE[];
#endif
#endif

extern unsigned long gTotalSatTuners;

#if defined(SHIM_USB_HOTPLUG_WIFI_SUPPORT)|| defined (SHIM_CONFIG_WIFI_SUPPORT)
extern UBYTE SHIM_GetSlotToUpdateWifiDevInfo(UBYTE device_number);
#endif

/* If the genie mode is supported*/
bool isgenie = FALSE;
/* If the genie boot device connectivity is supported*/
bool isgenie_RF_CONNECT = TRUE;
bool isgenie_PNP_CONNECT = TRUE;
bool isgenie_HDMI_CONNECT = TRUE;


extern UBYTE getDeviceNumber(void);
extern HDI_STATUS SHIM_OSW_PNP_Trigger_USBPendingEvents(Void);

#if defined(SHIM_USB_HOTPLUG_WIFI_SUPPORT)|| defined (SHIM_CONFIG_WIFI_SUPPORT) 
extern OSW_PNP_WIFI_INFO    gWifi;     /* internal structure for wifi device which is used for validating interface APIs */
#endif /* SHIM_USB_HOTPLUG_WIFI_SUPPORT */


#ifdef SHIM_GENIE_TOOL_SUPPORT

int SHIM_GenerateDeviceEvent(SHIM_DEVICE_INFO *pDevInfo)

{
    uint32_t  KeyValue = 0, tun_dev_num = 0;
    int iRetVal = OK;
     int xconnection_index =0;
    HDI_PL_HDMI_DVI_HOTPLUG_XT hdmiStatus;
    SHIM_HDMI_t *pHdmi=NULL;
    static SHIM_HDMI_t g_Hdmi[SHIM_HDMI_MAX_DEVICES];
    pHdmi = &g_Hdmi[SHIM_HDMI_DEVICE_0];
    OS_STATUS   os_status;

    /* USB changes */
    SHIM_DEV_INFO* pnpShim_dev_info=NULL;
    OSW_STATUS result;
    UBYTE dev_no;
    UBYTE os_err;
#if defined(SHIM_USB_HOTPLUG_WIFI_SUPPORT)|| defined (SHIM_CONFIG_WIFI_SUPPORT)
    UBYTE wifi_dev_index = INVALID_WIFI_DEVICE_INDEX;
#endif
    HDI_PL_SAT_FRONT_END_NOT_LOCKED_XT  pSatNotLocked;
    HDI_PL_CABLE_FRONT_END_NOT_LOCKED_XT  pCabNotLocked;
    HDI_PL_DIGITAL_TUNE_FRONT_END_NOT_LOCKED_XT  pTerNotLocked;
    HDI_PL_SAT_FRONT_END_LOCKED_XT   pSatLocked;
    HDI_PL_CABLE_FRONT_END_LOCKED_XT  pCabLocked;
    HDI_PL_DIGITAL_TUNE_FRONT_END_LOCKED_XT  pTerLocked;

    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,LOG_FUNCTION_ENTRY,"  ");


    switch(pDevInfo->DevType)
    {
        case USER_INPUT_DEVICE:
        {
			
            KeyValue = pDevInfo->u.UserIOKey.KeyValue;
            gUserKey.KeyType = pDevInfo->u.UserIOKey.KeyType;

            /* To wakeup the poll */
            iRetVal = write(gUserKey.writeFifoFD,&KeyValue, sizeof(KeyValue));

            if( iRetVal > 0 )
            {
                USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,LOG_DEBUG_MSG,"%d bytes of Data written", iRetVal);
                            iRetVal = OK;
            }
            else
            {
                USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"No data has written");
                iRetVal = NOT_OK;
            }

        }
            break;


        case RF_FRONT_END:
            {
                switch(pDevInfo->u.FrontEnd.Mode)
                {
#ifdef SAT_FRONTEND_SUPPORTED
                    case TUNER_MODE_SAT_DVB_S:
                    case TUNER_MODE_SAT_DVB_S2:
                    case TUNER_MODE_SAT_DVB_S | TUNER_MODE_SAT_DVB_S2:
                    {
                        if(pDevInfo->u.FrontEnd.Event==FRONT_END_NOT_CONNECTED)
                        {
                            isgenie_RF_CONNECT =FALSE;
                            for(tun_dev_num = 0; tun_dev_num < gTotalSatTuners; tun_dev_num++)
                            {  
                                /* Take the semaphore */
                                OSSemPend(gSATFE.TunerDevice[tun_dev_num].sat_fe_sem, OS_NO_TIMEOUT, &os_err);
  
                                if ((gSATFE.TunerDevice[tun_dev_num].in_use) && 
                                    (gSATFE.TunerDevice[tun_dev_num].lock_status == SAT_FRONT_END_LOCKED))
                                {
                                    for(xconnection_index = 0; xconnection_index < gSATFE.TunerDevice[tun_dev_num].num_shares; xconnection_index++)
                                    {

                                        pSatNotLocked.xconnection = gSATFE.TunerDevice[tun_dev_num].xconnection[xconnection_index];
                                        pSatNotLocked.xconn_handle = HDISHIMGetXconnHandle(PDT_SATFRONTEND, tun_dev_num, pSatNotLocked.xconnection);
                                        pSatNotLocked.sat_lock_failure_reason = SAT_NO_SIGNAL;

                                        os_status = OSQPostToCore(HDI_EV_SAT_FRONT_END_NOT_LOCKED_XT, &pSatNotLocked,
                                                                  (USHORT)sizeof(HDI_PL_SAT_FRONT_END_NOT_LOCKED_XT));
                                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Notify as Signal Not Locked with os_status=%d on tuner device:%d for XConn :%d ", os_status,tun_dev_num,pSatNotLocked.xconnection);
                                    }
                                }
                                /* Release the semaphore */
                                OSSemPost(gSATFE.TunerDevice[tun_dev_num].sat_fe_sem);

                            }
                        }
                        if(pDevInfo->u.FrontEnd.Event==FRONT_END_CONNECTED)
                        {
                            isgenie_RF_CONNECT =TRUE;
                            for(tun_dev_num = 0; tun_dev_num < gTotalSatTuners; tun_dev_num++)
                            {  
                                /* Take the semaphore */
                                OSSemPend(gSATFE.TunerDevice[tun_dev_num].sat_fe_sem, OS_NO_TIMEOUT, &os_err);
  
                                if ((gSATFE.TunerDevice[tun_dev_num].in_use) &&
                                    (gSATFE.TunerDevice[tun_dev_num].lock_status == SAT_FRONT_END_LOCKED))
                                {
                                    for(xconnection_index=0;xconnection_index < gSATFE.TunerDevice[tun_dev_num].num_shares;xconnection_index++)
                                    {

                                        pSatLocked.xconnection = gSATFE.TunerDevice[tun_dev_num].xconnection[xconnection_index];
                                        pSatLocked.xconn_handle = HDISHIMGetXconnHandle(PDT_SATFRONTEND, tun_dev_num, pSatLocked.xconnection);
                                        pSatLocked.locked_rate = gSATFE.TunerDevice[tun_dev_num].rate.rate_params_index;

                                        os_status=OSQPostToCore(HDI_EV_SAT_FRONT_END_LOCKED_XT, &pSatLocked,
                                                                (USHORT)sizeof(HDI_PL_SAT_FRONT_END_LOCKED_XT));
                                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Notify as Signal Locked with os_status=%d on tuner device :%d for Xcon:%d", os_status,tun_dev_num,pSatLocked.xconnection);
                                    }

                                }
                                /* Release the semaphore */
                                OSSemPost(gSATFE.TunerDevice[tun_dev_num].sat_fe_sem);

                            }
                        }
                        if(pDevInfo->u.FrontEnd.Event==FRONT_END_UNLOCKED)
                        {
                            isgenie=TRUE;
                            for(xconnection_index = 0; xconnection_index < gSATFE.TunerDevice[pDevInfo->u.FrontEnd.Device_no].num_shares; xconnection_index++)
                            {
                                pSatNotLocked.xconnection = gSATFE.TunerDevice[pDevInfo->u.FrontEnd.Device_no].xconnection[xconnection_index];
                                pSatNotLocked.xconn_handle = HDISHIMGetXconnHandle(PDT_SATFRONTEND, pDevInfo->u.FrontEnd.Device_no, pSatNotLocked.xconnection);
                                pSatNotLocked.sat_lock_failure_reason = SAT_NO_SIGNAL;

                                os_status =OSQPostToCore(HDI_EV_SAT_FRONT_END_NOT_LOCKED_XT, &pSatNotLocked,
                                      (USHORT)sizeof(HDI_PL_SAT_FRONT_END_NOT_LOCKED_XT));
                                TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Notify as Signal Not Locked with os_status=%d", os_status);
                            }

                        }
                    } //FrontEnd Mode: DVBS/DVBS2
                    break;
#endif
#ifdef CABLE_FRONTEND_SUPPORTED
                case TUNER_MODE_CAB_ANNEX_A:
                case TUNER_MODE_CAB_ANNEX_B:
                case TUNER_MODE_CAB_ANNEX_C:
                case TUNER_MODE_CAB_ANNEX_D:
                case TUNER_MODE_CAB_DVB_C2:
                case TUNER_MODE_CAB_ANNEX_A | TUNER_MODE_CAB_ANNEX_B | TUNER_MODE_CAB_ANNEX_C | TUNER_MODE_CAB_ANNEX_D | TUNER_MODE_CAB_DVB_C2:
                {

                     if(pDevInfo->u.FrontEnd.Event==FRONT_END_UNLOCKED)
                     {
                        isgenie=TRUE;
                        for (xconnection_index = 0; xconnection_index < gCABLEFE[pDevInfo->u.FrontEnd.Device_no].num_shares;xconnection_index++)
                        {
                             pCabNotLocked.xconnection = gCABLEFE[pDevInfo->u.FrontEnd.Device_no].xconnection[xconnection_index];
                             TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "Posting TUNER_EVENT_SYNC_UNLOCKED to the core. XConn = %d \n",pCabNotLocked.xconnection);
                             OSQPostToCore(HDI_EV_CABLE_FRONT_END_NOT_LOCKED_XT, &pCabNotLocked,
                             (USHORT)sizeof(HDI_PL_CABLE_FRONT_END_NOT_LOCKED_XT));
                        }
                    }
                } //FrontEnd Mode: Cable
                break;
#endif
#ifdef TERRESTRIAL_FRONTEND_SUPPORTED
                case TUNER_MODE_TER_DVB_T:
                case TUNER_MODE_TER_ATSC:
                case TUNER_MODE_TER_DVB_T2:
                case TUNER_MODE_TER_ISDB_T:
                case TUNER_MODE_TER_DVB_T | TUNER_MODE_TER_ATSC | TUNER_MODE_TER_DVB_T2 | TUNER_MODE_TER_ISDB_T:
                {

                     if(pDevInfo->u.FrontEnd.Event==FRONT_END_UNLOCKED)
                     {
                        
                        isgenie=TRUE;
                        for (xconnection_index = 0; xconnection_index < gTERRFE[pDevInfo->u.FrontEnd.Device_no].num_shares;xconnection_index++)
                        {
                            pTerNotLocked.xconnection = gTERRFE[pDevInfo->u.FrontEnd.Device_no].xconnection[xconnection_index];
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Posting TUNER_EVENT_SYNC_UNLOCKED to the core. XConn = %d ",pTerNotLocked.xconnection);
                            pTerNotLocked.tag = gTERRFE[pDevInfo->u.FrontEnd.Device_no].tag;
                            OSQPostToCore(HDI_EV_DIGITAL_TUNE_FRONT_END_NOT_LOCKED_XT, &pTerNotLocked,
                            (USHORT)sizeof(HDI_PL_DIGITAL_TUNE_FRONT_END_NOT_LOCKED_XT));
                        }
                    }
                } //FrontEnd Mode: Terrestrial
                break;
#endif
            default:
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_GenerateDeviceEvent:Unkown/Unsupported Tuner mode");
                break;

              } //switch case
            }
        break;

        case HDMI_DEV_OUTPUT:
            {
                isgenie=TRUE;
                if(pDevInfo->u.DevHdmi.Event==HDMI_HOTUNPLUGGED)
                {
                    if(!(pHdmi->status.attached && pHdmi->status.powered))
                    {


                        hdmiStatus.hotplug = FALSE;
                        hdmiStatus.decoder = DEC_0;
                        hdmiStatus.port = HDMI;

                        os_status=OSQPostToCore(HDI_EV_HDMI_DVI_HOTPLUG_XT,
                                    &hdmiStatus, sizeof(hdmiStatus));

                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Got HDMI_EVENT_HOTUNPLUGGED with os_status=%d",os_status);

                        pHdmi->running = false;
                        pHdmi->hdmi_state = HDMI_ATTACHED;
                        pHdmi->hdcp_state = HDCP_NONE;
                        pHdmi->hdcpEnabled = false;
                        pHdmi->presence = false;
                        pHdmi->hdcp_encryption = HDCP_ENCRYPTION_DISABLED;
                    }

                }
            }
        break;

        case PNP_DEVICE:
            {
#if defined(SHIM_USB_HOTPLUG_SUPPORT) || defined(SHIM_ESATA_SUPPORT)
                /* Check for the event */
                if(pDevInfo->u.PNPDevice.Event == PNP_DEV_HOTUNPLUGGED)
                {
                    /*Asssigning device number to local variable*/
                    dev_no = pDevInfo->u.PNPDevice.DeviceNo;

                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"dev_no--> %d", dev_no);

                    if(dev_no != 0xFF)
                    {
                        isgenie=TRUE;
                     
                        /*Get the device information*/
                        pnpShim_dev_info = SHIMgetDeviceFromList_byDeviceNo(dev_no);

                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"pnpShim_dev_info->device_no %d", pnpShim_dev_info->device_no);

                        result = CORENotifyPnPDeviceInfo(OSW_PNP_DEV_UNPLUGGED, pnpShim_dev_info->device_no, pnpShim_dev_info->pnpDevInfo);

                        if(result == OSW_NOT_OK)
                        {
                            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CORENotifyPnPDeviceInfo failed with error %d",result);
                        }
                        else
                        {
                            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"CORENotifyPnPDeviceInfo success");
                        }
                    }
                    else
                    {
                        isgenie_PNP_CONNECT = FALSE;
                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Genie notifed Device UNPLUGGED ");
                    }
                }
                if(pDevInfo->u.PNPDevice.Event == PNP_DEV_HOTPLUGGED)
                {

                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," [%d]Got device plugged event.... device type");

                    dev_no = pDevInfo->u.PNPDevice.DeviceNo;
                    if(dev_no != 0xFF)
                    {

                        isgenie=TRUE;

                        /* Get the device information from device no */
                        pnpShim_dev_info = SHIMgetDeviceFromList_byDeviceNo(dev_no);

                        if(pnpShim_dev_info==NULL)
                        {
                            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," Device Information is Null");
                            return OSW_NOT_OK;
                        }

                        /* Get the device number */
                        pnpShim_dev_info->device_no=getDeviceNumber();

#if defined(SHIM_USB_HOTPLUG_WIFI_SUPPORT)|| defined (SHIM_CONFIG_WIFI_SUPPORT) 
                        /* Update the WIFI device info also. */
                        if (pnpShim_dev_info->pnpDevInfo->bus.usb.usb_devtype == OSW_USB_DEV_TYPE_WIFI)
                        {
                            wifi_dev_index = SHIM_GetSlotToUpdateWifiDevInfo(INVALID_WIFI_DEVICE_NUMBER);

                            if(INVALID_WIFI_DEVICE_INDEX != wifi_dev_index)
                            {
                                gWifi.wifi_dev_info[wifi_dev_index].device_no = pnpShim_dev_info->device_no;
                            }
                        }
#endif /* SHIM_USB_HOTPLUG_WIFI_SUPPORT */

                        result = CORENotifyPnPDeviceInfo(OSW_PNP_DEV_PLUGGED, pnpShim_dev_info->device_no, pnpShim_dev_info->pnpDevInfo);

                        if(result == OSW_NOT_OK)
                        {
                            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CORENotifyPnPDeviceInfo failed with error %d",result);
                        }
                        else
                        {
                            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"CORENotifyPnPDeviceInfo success");
                        }
                    }
                    else
                    {
                        isgenie_PNP_CONNECT = TRUE;
                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Genie notifed Device PLUGGED ");
            
                        SHIM_OSW_PNP_Trigger_USBPendingEvents();
                    }
                }
#else
                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Feature Not Supported!!");
#endif
            }

            break;

        default:
            break;
    }

    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,LOG_FUNCTION_EXIT,"");

    return iRetVal;
}


int SHIM_StopDeviceEvent(SHIM_DEVICE_INFO *pDevInfo)
{
    HDI_PL_SAT_FRONT_END_LOCKED_XT   pSatLocked;
    int xconnection_index=0;
    HDI_PL_HDMI_DVI_HOTPLUG_XT hdmiStatus;
    SHIM_HDMI_t *pHdmi=NULL;
    static SHIM_HDMI_t g_Hdmi[SHIM_HDMI_MAX_DEVICES];
    pHdmi = &g_Hdmi[SHIM_HDMI_DEVICE_0];
    int rstatus=OK;
    OS_STATUS   os_status;
    SHIM_DEV_INFO *pnpShim_dev_info=NULL;
    OSW_STATUS result;
    UBYTE dev_no;
    HDI_PL_CABLE_FRONT_END_LOCKED_XT  pCabLocked;
    HDI_PL_DIGITAL_TUNE_FRONT_END_LOCKED_XT  pTerLocked;
#if defined(SHIM_USB_HOTPLUG_WIFI_SUPPORT)|| defined (SHIM_CONFIG_WIFI_SUPPORT)
    UBYTE wifi_dev_index = INVALID_WIFI_DEVICE_INDEX;
#endif

    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,LOG_FUNCTION_ENTRY,"  ");

    isgenie=FALSE;

    switch(pDevInfo->DevType)
    {

     case RF_FRONT_END:
        {

            switch(pDevInfo->u.FrontEnd.Mode)
            {
#ifdef SAT_FRONTEND_SUPPORTED
                case TUNER_MODE_SAT_DVB_S:
                case TUNER_MODE_SAT_DVB_S2:
                case TUNER_MODE_SAT_DVB_S | TUNER_MODE_SAT_DVB_S2:
                {

                    if (gSATFE.TunerDevice[pDevInfo->u.FrontEnd.Device_no].lock_status == SAT_FRONT_END_LOCKED)
                    {
                        for(xconnection_index=0;xconnection_index < gSATFE.TunerDevice[pDevInfo->u.FrontEnd.Device_no].num_shares;xconnection_index++)
                        {

                            pSatLocked.xconnection = gSATFE.TunerDevice[pDevInfo->u.FrontEnd.Device_no].xconnection[xconnection_index];
                            pSatLocked.xconn_handle = HDISHIMGetXconnHandle(PDT_SATFRONTEND, pDevInfo->u.FrontEnd.Device_no, pSatLocked.xconnection);
                            pSatLocked.locked_rate = gSATFE.TunerDevice[pDevInfo->u.FrontEnd.Device_no].rate.rate_params_index;

                            os_status=OSQPostToCore(HDI_EV_SAT_FRONT_END_LOCKED_XT, &pSatLocked,
                                    (USHORT)sizeof(HDI_PL_SAT_FRONT_END_LOCKED_XT));
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Notify as Signal Locked with os_status=%d", os_status);
                        }

                    }
                } //FrontEnd Mode: DVBS/DVBS2
                break;
#endif
#ifdef CABLE_FRONTEND_SUPPORTED
            case TUNER_MODE_CAB_ANNEX_A:
            case TUNER_MODE_CAB_ANNEX_B:
            case TUNER_MODE_CAB_ANNEX_C:
            case TUNER_MODE_CAB_ANNEX_D:
            case TUNER_MODE_CAB_DVB_C2:
            case TUNER_MODE_CAB_ANNEX_A | TUNER_MODE_CAB_ANNEX_B | TUNER_MODE_CAB_ANNEX_C | TUNER_MODE_CAB_ANNEX_D | TUNER_MODE_CAB_DVB_C2:
            {

                if (gCABLEFE[pDevInfo->u.FrontEnd.Device_no].lock_status == CABLE_FRONT_END_LOCKED)
                 {
                        for (xconnection_index = 0; xconnection_index < gCABLEFE[pDevInfo->u.FrontEnd.Device_no].num_shares;xconnection_index++)
                        {
                             pCabLocked.xconnection = gCABLEFE[pDevInfo->u.FrontEnd.Device_no].xconnection[xconnection_index];
                             OSQPostToCore(HDI_EV_CABLE_FRONT_END_LOCKED_XT, &pCabLocked,
                             (USHORT)sizeof(HDI_PL_CABLE_FRONT_END_LOCKED_XT));
                             TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Notify as Signal Locked!! ");
                        }
                 }
            } //FrontEnd Mode: Cable
            break;
#endif
#ifdef TERRESTRIAL_FRONTEND_SUPPORTED
            case TUNER_MODE_TER_DVB_T:
            case TUNER_MODE_TER_ATSC:
            case TUNER_MODE_TER_DVB_T2:
            case TUNER_MODE_TER_ISDB_T:
            case TUNER_MODE_TER_DVB_T | TUNER_MODE_TER_ATSC | TUNER_MODE_TER_DVB_T2 | TUNER_MODE_TER_ISDB_T:
            {

                if(pDevInfo->u.FrontEnd.Event==DIGITAL_FRONT_END_LOCKED)
                {
                    for (xconnection_index = 0; xconnection_index < gTERRFE[pDevInfo->u.FrontEnd.Device_no].num_shares;xconnection_index++)
                    {
                        pTerLocked.xconnection = gTERRFE[pDevInfo->u.FrontEnd.Device_no].xconnection[xconnection_index];
                        pTerLocked.tag = gTERRFE[pDevInfo->u.FrontEnd.Device_no].tag;

                        OSQPostToCore(HDI_EV_DIGITAL_TUNE_FRONT_END_LOCKED_XT, &pTerLocked,
                        (USHORT)sizeof(HDI_PL_DIGITAL_TUNE_FRONT_END_LOCKED_XT));
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Notify as Signal Locked!! ");
                    }
                }
            } //FrontEnd Mode: Terrestrial
            break;
#endif

            default:
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_StopDeviceEvent:Unkown/Unsupported Tuner mode");
                break;
          } //switch case

        }
        break;


     case HDMI_DEV_OUTPUT:
     {
            if(pDevInfo->u.DevHdmi.Event==HDMI_HOTPLUGGED)
            {
                if((pHdmi->status.powered && pHdmi->status.attached))
                {

                        pHdmi->running = false;
                        pHdmi->presence = true;
                        pHdmi->hdmi_state = HDMI_READY;
                        pHdmi->bRxHDCPSupport = false;
                        pHdmi->LinkIntegrityCount = 0;
                        pHdmi->hdcp_retry_attempts = MAX_HDCP_AUTH_FAILURE_RETRIES;
                        pHdmi->hdcp_failed = FALSE;

                        OSTimeDly(SHIM_HDMI_SETTLING_TIME);  /* Settling time */

                        hdmiStatus.hotplug = TRUE;

                        os_status=OSQPostToCore(HDI_EV_HDMI_DVI_HOTPLUG_XT,
                                            &hdmiStatus, sizeof(hdmiStatus));
                        HDMI_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"Got HDMI_EVENT_HOTPLUGGED with os_status=%d",os_status);
                }
           }

        }
        break;

        case PNP_DEVICE:
        {
        #if defined(SHIM_USB_HOTPLUG_SUPPORT) || defined(SHIM_ESATA_SUPPORT)
            /* Check for the event */

            if(pDevInfo->u.PNPDevice.Event == PNP_DEV_HOTPLUGGED)
            {

                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," [%d]Got device plugged event.... device type");

                dev_no = pDevInfo->u.PNPDevice.DeviceNo;

                /* Get the device information from device no */
                pnpShim_dev_info = SHIMgetDeviceFromList_byDeviceNo(dev_no);

                if(pnpShim_dev_info==NULL)
                {
                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," Device Information is Null");
                    return OSW_NOT_OK;
                }

                /* Get the device number */
                pnpShim_dev_info->device_no=getDeviceNumber();

#if defined(SHIM_USB_HOTPLUG_WIFI_SUPPORT)|| defined (SHIM_CONFIG_WIFI_SUPPORT) 
                /* Update the WIFI device info also. */
                if (pnpShim_dev_info->pnpDevInfo->bus.usb.usb_devtype == OSW_USB_DEV_TYPE_WIFI)
                {
                    wifi_dev_index = SHIM_GetSlotToUpdateWifiDevInfo(INVALID_WIFI_DEVICE_NUMBER);

                    if(INVALID_WIFI_DEVICE_INDEX != wifi_dev_index)
                    {
                        gWifi.wifi_dev_info[wifi_dev_index].device_no = pnpShim_dev_info->device_no;
                    }
                }                
#endif /* SHIM_USB_HOTPLUG_WIFI_SUPPORT */

                result = CORENotifyPnPDeviceInfo(OSW_PNP_DEV_PLUGGED, pnpShim_dev_info->device_no, pnpShim_dev_info->pnpDevInfo);

                if(result == OSW_NOT_OK)
                {
                       USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CORENotifyPnPDeviceInfo failed with error %d",result);
                }else
                {
                       USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"CORENotifyPnPDeviceInfo success");
                }
            }
        #else
            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Feature Not Supported!!");
        #endif
        }
        break;
    }

    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,LOG_FUNCTION_EXIT,"");
    return  rstatus;
}


int SHIM_StopExternalKeys( BOOLEAN bstatus )
{
    HDI_STATUS status = OK;
    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,LOG_FUNCTION_ENTRY,"  ");

    do
    {
        if(bstatus)
        {
           /* Wake up the poll. To stop polling on the old IR FD */
            write(gRemote.writeFifoFD,"1",1);

            if((gRemote.activeIR !=0xFF) && gRemote.device[gRemote.activeIR].fd != -1)
            {
                USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"Closing the device with activeIR value  :%d ",gRemote.activeIR);

                status = CloseIRDevice (gRemote.activeIR);

                if(OK != status )
                {
                USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"Failed to close the active IR[%d]",gRemote.activeIR);
                status = NOT_OK;
                break;
                }
            }
            else
            {
                USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"Faile to do the close operation active IR[%d]",gRemote.activeIR);
                status = NOT_OK;
                break;
            }

            gRemote.device[gRemote.activeIR].fd = -1;

           status = SHIMCloseFPInputDevice();

            if(OK != status)
            {
            USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"Failed to Close FP Input Device ");
            status = NOT_OK;
            break;
            }
        }
        else
        {
             if( -1 == gRemote.device[gRemote.activeIR].fd )
             {
                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"Opening new ir device : %d ",gRemote.activeIR);

                       status = OpenIRDevice(gRemote.activeIR);

                    if(OK != status )
                    {
                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"Failed to close the active IR[%d]",gRemote.activeIR);
                    status = NOT_OK;
                    break;
                    }
                }
                else
                {
                USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"Faile to do the open IR active IR[%d]",gRemote.activeIR);
                status = NOT_OK;
                break;
                }

                status = OpenFPDevice( );

                if(OK != status)
               {
                USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"Failed to Open FP Input Device ");
                status = NOT_OK;
                break;
               }
        }

        /* To remove or add the FP and IR fd's in to poll*/
        write(gRemote.writeFifoFD,"1",1);

    }while(0);

    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,LOG_FUNCTION_EXIT,"");
    return status;
}
#endif /* SHIM_GENIE_TOOL_SUPPORT */

