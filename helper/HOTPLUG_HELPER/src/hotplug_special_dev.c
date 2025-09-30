#ifdef HOTPLUG_HELPER_DEBUG
#include <stdio.h>
#endif
#include <pthread.h>
#include <unistd.h>
#include <signal.h>
#include <errno.h>
#include <poll.h>
#include <stdlib.h>
#include <string.h>

#include "hotplug_handler.h"

#if defined(HOTPLUG_SPECIAL_DEVICE_SUPPORT) && !defined (HELPER_USB_COMPOSITE_DEVICE_SUPPORT)

/**
*   @brief active interface number(s) for Huawei Modem device
*/
#if defined (HUAWEI_EC152_USB_MODEM) || defined (HUAWEI_EC156_USB_MODEM)
static int huaweiModemIfaces[] = {0};
#endif
#ifdef TATA_PHOTON_ZTE_USB_MODEM
static int tataModemIfaces[] = {0};
#endif
#ifdef RELIANCE_3G_USB_MODEM
static int relianceModemIfaces[] = {2};
#endif
/*
Added for Vodafone ZTE K4201I
Dongle support
*/
#ifdef VODAFONE_ZTE_K4201I_USB_MODEM
static int vodafoneModemIfaces[] = {2};
#endif
/**
*   @brief HotplugSpecal device list
*/
static HotplugSpecialDevice hpSpecialDevList[] = {
                #if defined (HUAWEI_EC152_USB_MODEM) || defined (HUAWEI_EC156_USB_MODEM)
                {
                        .vendorId = "12d1",
                        .productId = "140b",
                        .deviceType = HOTPLUG_SPECIAL_DEV_MODEM,
                        .u.modemDevice.noOfActiveIfaces = 1,
                        .u.modemDevice.activeIfaces = huaweiModemIfaces
                },
                #endif /* HUAWEI_EC156_USB_MODEM */
                #ifdef HOTPLUG_FACE_VISION_WEBCAM_SUPPORT
                {
                        .vendorId = "408",
                        .productId = "103",
                        .deviceType = HOTPLUG_SPECIAL_DEV_AUDIO,
                        .u.audioDevice.activeIfaceName = "/dev/snd/controlC0"
                },
                {
                        .vendorId = "408",
                        .productId = "1030",
                        .deviceType = HOTPLUG_SPECIAL_DEV_VIDEO,
                        .u.videoDevice.activeIfaceName = "/dev/video1"
                },
                #endif
                #ifdef RELIANCE_3G_USB_MODEM
                {
                        .vendorId = "19d2",
                        .productId = "117",
                        .deviceType = HOTPLUG_SPECIAL_DEV_MODEM,
                        .u.modemDevice.noOfActiveIfaces = 1,
                        .u.modemDevice.activeIfaces = relianceModemIfaces
                },
                #endif /*RELIANCE_3G_USB_MODEM*/
                #ifdef TATA_PHOTON_ZTE_USB_MODEM
                {
                        .vendorId = "19d2",
                        .productId = "fff1",
                        .deviceType = HOTPLUG_SPECIAL_DEV_MODEM,
                        .u.modemDevice.noOfActiveIfaces = 1,
                        .u.modemDevice.activeIfaces = tataModemIfaces
                },
                #endif /*#ifdef TATA_PHOTON_ZTE_USB_MODEM*/
                #ifdef VODAFONE_ZTE_K4201I_USB_MODEM
                {
                        .vendorId = "19d2",
                        .productId = "17",
                        .deviceType = HOTPLUG_SPECIAL_DEV_MODEM,
                        .u.modemDevice.noOfActiveIfaces = 1,
                        .u.modemDevice.activeIfaces = vodafoneModemIfaces
                },
                #endif /*#ifdef VODAFONE_ZTE_K4201I_USB_MODEM*/
                #ifdef FEATURE_USB_CAM
                {
                        .vendorId = "29df",
                        .productId = "1002",
                        .deviceType = HOTPLUG_SPECIAL_DEV_CI_CAM_CMD,
                        .u.ciCamCMDDevice.activeIfaceName = "/dev/usbcicam_cmd0"
                },
                {
                        .vendorId = "29df",
                        .productId = "1002",
                        .deviceType = HOTPLUG_SPECIAL_DEV_CI_CAM_MEDIA,
                        .u.ciCamMediaDevice.activeIfaceName = "/dev/usbcicam_media0"
                },
                {
                        .vendorId = "1b20",
                        .productId = "300",
                        .deviceType = HOTPLUG_SPECIAL_DEV_CI_CAM_CMD,
                        .u.ciCamCMDDevice.activeIfaceName = "/dev/usbcicam_cmd0"
                },
                {
                        .vendorId = "1b20",
                        .productId = "300",
                        .deviceType = HOTPLUG_SPECIAL_DEV_CI_CAM_MEDIA,
                        .u.ciCamMediaDevice.activeIfaceName = "/dev/usbcicam_media0"
                }
                #endif /*#ifdef FEATURE_USB_CAM*/

        };



/**
*   @brief This function checks the hotplug device for special device handling by looking into the hpSpecialDevList
*           and modified the hpDevice->specialDeviceFlags accordingly.
*
*           This function extracts the vendor id and product id from the productInfo variable and searches for the presence in
*           the hpSpecialDevList. If present, then it modified the hpDevice->specialDeviceFlags accordingly.
*
*   @param[in] hpDevice - Hotplug device object to look for
*   @param[in] productInfo - vendor id and product id information in the format - <vendor-id>/<product-id>/..
*
*   @return - void
*/
void hp_check_for_sp_dev_and_update(HotPlugDevice *hpDevice,char *productInfo)
{
    char *ptr;
    char *productId;
    int noOfSpecialDevices;
    int i;
    int j;
    int l1,l2;
    HOTPLUGH_ENTER();
    do
    {
        ptr = strstr(productInfo,"/");

        if(!ptr)
            break;

        *ptr = 0;
        productId = ptr + 1;

        ptr = strstr(productId,"/");
        if(ptr)
        {
            *ptr = 0;
        }


        noOfSpecialDevices = sizeof(hpSpecialDevList) / sizeof(hpSpecialDevList[0]);


        for(i = 0; i < noOfSpecialDevices; i++)
        {
            if(!strncmp(productInfo,hpSpecialDevList[i].vendorId,strlen(hpSpecialDevList[i].vendorId)))
            {
                HOTPLUGH_INFO(("Vendor id matched : [%s] ",productInfo));

                if(strlen(productInfo) != strlen(hpSpecialDevList[i].vendorId))
                    continue;

                HOTPLUGH_INFO(("Comparing product ids = %s", productId));
                if(!strncmp(productId,hpSpecialDevList[i].productId,strlen(hpSpecialDevList[i].productId)))
                {

                    l1 = strlen(productId);
                    l2 = strlen(hpSpecialDevList[i].productId);


                    if(l1 != l2)
                    {
                        HOTPLUGH_INFO(("product ids did not match"));
                        continue;
                    }

                    HOTPLUGH_INFO(("product id matched : [%s]",productId));
                    /* match found. The device is a special device */
                    HOTPLUGH_INFO(("%s is a special device. Setting the special Device flag : special device index = [%d]",hpDevice->usbDeviceName,i));
                    hpDevice->specialDeviceFlags = (HP_SPECIAL_FLAGS_SPECIAL_DEVICE | HP_SPECIAL_FLAGS_SUPPRESS_DEVICE);


                    switch(hpSpecialDevList[i].deviceType)
                    {
                         case HOTPLUG_SPECIAL_DEV_MODEM:
                         {
                            HOTPLUGH_INFO(("No Of Active Ifaces = [%d]",hpSpecialDevList[i].u.modemDevice.noOfActiveIfaces));
                            for(j = 0; j < hpSpecialDevList[i].u.modemDevice.noOfActiveIfaces; j++)
                            {
                                HOTPLUGH_INFO((" activeIface[%d] = [%d]",j,hpSpecialDevList[i].u.modemDevice.activeIfaces[j]));
                                HOTPLUGH_INFO(("hpDevice->interfaceNo = [%d]",hpDevice->interfaceNo));
                                if(hpDevice->interfaceNo == hpSpecialDevList[i].u.modemDevice.activeIfaces[j])
                                {
                                    HOTPLUGH_INFO(("Interface number matched"));
                                    hpDevice->specialDeviceFlags &= (~HP_SPECIAL_FLAGS_SUPPRESS_DEVICE);
                                    break;
                                }
                            }
                            break;
                         }

                         default:
                            break;
                    }

                    HOTPLUGH_INFO(("hpDevice special flags = [%d]",hpDevice->specialDeviceFlags));
                    hpDevice->hpSpecialDevice = &hpSpecialDevList[i];
                    break;
                }
            }
        }



    }while(0);

    HOTPLUGH_EXIT_VOID();

}

/**
*   @brief This function handles a special device, by modifying the hpDevice->specialDeviceFlags as per the special deviceType
*           and information stored in the hpSpecialDevice list
*
*   @param[in] hpDevice - hotplug special device to handle
*/
void hp_handle_sp_device(HotPlugDevice *hpDevice)
{

    HOTPLUGH_ENTER();

    do
    {
        if(!hpDevice->hpSpecialDevice)
            break;

        switch(hpDevice->hpSpecialDevice->deviceType)
        {
            case HOTPLUG_SPECIAL_DEV_MODEM:
                break;

            case HOTPLUG_SPECIAL_DEV_VIDEO:
                HOTPLUGH_INFO(("device name = [%s]",hpDevice->deviceName));
                if(!strncmp(hpDevice->deviceName,hpDevice->hpSpecialDevice->u.videoDevice.activeIfaceName,strlen(hpDevice->hpSpecialDevice->u.videoDevice.activeIfaceName)))
                {
                    HOTPLUGH_INFO(("Interface name matched : clearing the suppress flag"));
                    hpDevice->specialDeviceFlags &= (~HP_SPECIAL_FLAGS_SUPPRESS_DEVICE);
                }
                break;

            case HOTPLUG_SPECIAL_DEV_AUDIO:
                HOTPLUGH_INFO(("device name = [%s]",hpDevice->deviceName));
                if(!strncmp(hpDevice->deviceName,hpDevice->hpSpecialDevice->u.audioDevice.activeIfaceName,strlen(hpDevice->hpSpecialDevice->u.audioDevice.activeIfaceName)))
                {
                    HOTPLUGH_INFO(("Interface name matched : clearing the suppress flag"));
                   hpDevice->specialDeviceFlags &= (~HP_SPECIAL_FLAGS_SUPPRESS_DEVICE);
                }
                break;

                case HOTPLUG_SPECIAL_DEV_CI_CAM_CMD:
                case HOTPLUG_SPECIAL_DEV_CI_CAM_MEDIA:
#ifdef FEATURE_USB_CAM
                HOTPLUGH_INFO(("device name = [%s]",hpDevice->deviceName));

                if(hpDevice->hpSpecialDevice->deviceType == HOTPLUG_SPECIAL_DEV_CI_CAM_CMD)
                    HOTPLUGH_INFO(("device activeIfaceName = [%s]",hpDevice->hpSpecialDevice->u.ciCamCMDDevice.activeIfaceName));
                else if (hpDevice->hpSpecialDevice->deviceType == HOTPLUG_SPECIAL_DEV_CI_CAM_MEDIA)
                    HOTPLUGH_INFO(("device activeIfaceName = [%s]",hpDevice->hpSpecialDevice->u.ciCamMediaDevice.activeIfaceName));

                HOTPLUGH_INFO(("Interface name matched : clearing the suppress flag"));

                hpDevice->specialDeviceFlags &= (~HP_SPECIAL_FLAGS_SUPPRESS_DEVICE);
#endif /* #ifdef FEATURE_USB_CAM */
                break;


            default:
                break;
        }

        HOTPLUGH_INFO(("%s's specialFlags = [%x]",hpDevice->deviceName,hpDevice->specialDeviceFlags));
    }while(0);
    HOTPLUGH_EXIT_VOID();
}

#else

void hp_check_for_sp_dev_and_update(HotPlugDevice *hpDevice,char *productInfo)
{

}
void hp_handle_sp_device(HotPlugDevice *hpDevice)
{

}
#endif


