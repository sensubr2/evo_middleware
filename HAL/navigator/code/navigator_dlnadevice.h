/*****************************************************************************
*  Copyright (c) 2008  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name       :   MH CORE
*  Task/Module Name   :   Navigator
*  File Name          :   navigator_dlnadevice.h
*  Author             :   Chandrashekar D Kadlajji
*  Originated         :   06/01/2009
*
*  Description        :   Consists of various structures & function prototypes
*
******************************************************************************
**
******************************************************************************/

#ifndef DLNA_DEVICE_H_INCLUDED
#define DLNA_DEVICE_H_INCLUDED

#include "systemutil_xml.h"

extern const NAV_UBYTE   ms_device_type[];
extern const NAV_UBYTE   cds_service_type[];
extern const NAV_UBYTE   srs_service_type[];
extern const NAV_UBYTE   metadata_service_type[];
extern const NAV_UBYTE   vs_microsoft_service_type[];

extern const NAV_UBYTE   all_cds_service[];
extern const NAV_UBYTE   all_metadata_service[];
extern const NAV_UBYTE all_ConnectioManager_service[];
extern const NAV_UBYTE all_AVTransport_service[];
extern const NAV_UBYTE all_BasicManagement_service[] ;
extern const NAV_UBYTE   all_srs_service[];
extern const NAV_UBYTE all_vsoapi_service[];

#define NAV_SUCCESS (1)
#define NAV_FAILURE (0)


#define OS_TICKS_PER_SECOND     (100)



/********************************************************/
/**************     ENUMERATIONS       *****************/
/********************************************************/




typedef enum dlna_result
{
    DLNA_OK,
    DLNA_NOK,
    DLNA_INVALID_PARAMS,
    DLNA_FEATURE_NOT_SUPPORTED,
    DLNA_ALREADY_INITIALIZED,
    DLNA_NOT_INITIALIZED,
    DLNA_BROWSE_NOT_ALLOWED,
    DLNA_OK_REACHED_MAX_APP_REQUEST
}DLNA_RESULT;



/**************************************************
    Initialization methods
 *************************************************/

/******************************************************************************
 *
 *  Function Name : NAV_DeviceList_Init
 *
 ******************************************************************************/
 /*!
 *     \brief This functionhas the initialisation methods for navigator device list.
 *
 *
 *      \return  void
 *
 ******************************************************************************/
void NAV_DeviceList_Init( void );

/******************************************************************************
 *
 *  Function Name : NAV_DeviceList_UnInit
 *
 ******************************************************************************/
 /*!
 *     \brief This functionhas the termination methods for navigator device list.
 *
 *
 *      \return  void
 *
 *
 ******************************************************************************/
void NAV_DeviceList_UnInit( void );



/**************************************************
    Private API declarations
 *************************************************/


 /******************************************************************************
 *
 *  Function Name : NAV_DeviceList_AddDevice
 *
 ******************************************************************************/
 /*!
 *     \brief This function is used to add the device to the list.
 *               Add Device to the free slot in DeviceList array
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If succesful with the Un-Initialisation
 *                           2. NAV_STATUS_NOT_OK - If Un-Initialisation failed because all applications for
 *                               Navigator are not destroyed
 ******************************************************************************/
NAV_API_STATUS NAV_DeviceList_AddDevice( NAV_DEVICE *p_device,
                                   NAV_IN NAV_USHORT device_list_index);


 /******************************************************************************
 *
 *  Function Name : NAV_DeviceList_RemoveDevice
 *
 ******************************************************************************/
 /*!
 *     \brief This function is used to remove the device from the list.
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If succesful with the Un-Initialisation
 *                           2. NAV_STATUS_NOT_OK - If Un-Initialisation failed because all applications for
 *                               Navigator are not destroyed
 ******************************************************************************/
void NAV_DeviceList_RemoveDevice(NAV_USHORT dev_list_index, NAV_UBYTE *udn, NAV_ULONG *dev_no);

#if 0
 /******************************************************************************
 *
 *  Function Name : NAV_HandleCDSEvent
 *
 ******************************************************************************/
 /*!
 *     \brief This function is used to remove the device from the list.
 *
 *
 *      \retur
 *
 ******************************************************************************/
DLNA_RESULT NAV_HandleCDSEvent( NAV_IN NAV_WRAPPER_SID sid,
                                NAV_IN NAV_INT32 event_key,
                                NAV_IN SYSTEMUTIL_XML_Document_t changes );

#if 0
/* This function doesnt have impleentation, not sure of the purpose of the function*/
DLNA_RESULT Dlna_DeviceGetDeviceCount( NAV_IN NAV_USHORT *p_count );
#endif
#endif
 /******************************************************************************
 *
 *  Function Name : NAV_DeviceList_GetDeviceAt
 *
 ******************************************************************************/
 /*!
 *     \brief This function is used to get the device info at the position specified
 *
 *
 *      \return
 *
 ******************************************************************************/
NAV_API_STATUS NAV_DeviceList_GetDeviceAt(NAV_USHORT device_list_index, NAV_USHORT pos, NAV_DEVICE* p_device);

 /******************************************************************************
 *
 *  Function Name : NAV_DeviceList_SeekDevNo
 *
 ******************************************************************************/
 /*!
 *     \brief This function is used to seek for a device given the dev no and in the index specified.
 *
 *
 *      \return
 *
 ******************************************************************************/
 NAV_API_STATUS NAV_DeviceList_SeekDevNo(NAV_USHORT device_list_index, NAV_USHORT* dev_no, NAV_DEVICE* p_device);

  /******************************************************************************
 *
 *  Function Name : NAV_DeviceList_ClearList
 *
 ******************************************************************************/
 /*!
 *     \brief This function is used to clear the list given the index to that
 *
 *
 *      \return
 *
 ******************************************************************************/
void NAV_DeviceList_ClearList(NAV_USHORT device_list_index);

 /******************************************************************************
 *
 *  Function Name : NAV_HandleDevTimeout
 *
 ******************************************************************************/
 /*!
 *     \brief       Function that runs in its own thread and monitors advertisement
 *       and subscription timeouts for devices in the global device list.
 *
 *
 *      \return
 *
 ******************************************************************************/
NAV_API_STATUS NAV_HandleDevTimeout( NAV_INT_PAYLOAD_TYPE type,void* pHandler_param,void *ret_handle);


 /******************************************************************************
 *
 *  Function Name : NAV_HandleDevTimeout
 *
 ******************************************************************************/
 /*!
 *     \brief    Checks the advertisement  each device
 *        in the global device list.  If an advertisement expires,
 *       the device is removed from the list.  If an advertisement is about to
 *       expire, a search request is sent for that device.
 *
 * Parameters:
 *    incr -- The increment to subtract from the timeouts each time the
 *            function is called.
 *
 *      \return
 *
 ******************************************************************************/
void NAV_VerifyTimeouts( void *sess_hdl, NAV_USHORT dev_list_index, NAV_USHORT incr );

 /******************************************************************************
 *
 *  Function Name : NAV_UPNP_Checkversion
 *
 ******************************************************************************/
 /*!
 *     \brief This function checks for the device version.
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_FALSE - If there is mismatch in the version number.
 *                           2. NAV_TRUE - If both major and minor in the version number are 1
 *                               as specified in the UPnP architecture for UPnP 1.1.
 *
 ******************************************************************************/
NAV_BOOL NAV_UPNP_Checkversion(NAV_IN SYSTEMUTIL_XML_Document_t desc_doc);

 /******************************************************************************
 *
 *  Function Name : NAV_ParseDeviceDescription
 *
 ******************************************************************************/
 /*!
 *     \brief This function is used to add the device to the list.
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If succesful with the Un-Initialisation
 *                           2. NAV_STATUS_NOT_OK - If Un-Initialisation failed because all applications for
 *                               Navigator are not destroyed
 ******************************************************************************/
DLNA_RESULT NAV_ParseDeviceDescription( NAV_DEVICE *p_device,
                                        SYSTEMUTIL_XML_Document_t desc_doc,
                                        NAV_UBYTE *location);


/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_DeviceTimeoutAlarmCallback
 *
 ******************************************************************************/
 /*!
 *     \brief This is the Navigator set alarm function for device timeout monitoring.
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If succesful with the Un-Initialisation
 *
 ******************************************************************************/
 void NAV_DeviceTimeoutAlarmCallback(void * handle);


/******************************************************************************
 *
 *  Function Name : NAV_DeviceList_GetDeviceFromUDN
 *
 ******************************************************************************/
 /*!
 *   \brief
 *
 *
 *   \return
 *
 ******************************************************************************/
NAV_API_STATUS NAV_DeviceList_GetDeviceFromUDN(NAV_USHORT device_list_index,
                                               NAV_UBYTE * p_udn,
                                               NAV_DEVICE** p_device);


/******************************************************************************
*
*  Function Name : NAV_DeviceList_GetDeviceInfoByUDN
*
******************************************************************************/
/*!
*     \brief This function is used to get the device info based on UDN
*
*
*      \return
*
******************************************************************************/
NAV_API_STATUS NAV_DeviceList_GetDeviceInfoByUDN( NAV_UBYTE *device_udn , NAV_OUT NAV_DEVICE *device_info );


/******************************************************************************
*
*  Function Name : NAV_DeviceList_Getsize
*
******************************************************************************/
/*!
*     \brief This function is used to get the size of the list
*
*
*      \return
*
******************************************************************************/
NAV_UINT32 NAV_DeviceList_Getsize(NAV_USHORT device_list_index);

 /******************************************************************************
 *
 *  Function Name : NAV_IsMaxDeviceListReached
 *
 ******************************************************************************/
 /*!
 *     \brief This function is used to check whether already maximum number of devices exists
 *              in device list
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_TRUE - if maximum number devices already exist.
 *                           2. NAV_FALSE - If number of devices are less than maximum number of
 *                               devices
 ******************************************************************************/
NAV_BOOL NAV_IsMaxDeviceListReached(NAV_USHORT device_list_index, NAV_UBYTE max_devices);

/******************************************************************************
*
*  Function Name :
*
******************************************************************************/
/*!
*   \brief
*
*
*   \return
*
*
******************************************************************************/
NAV_API_STATUS NAV_DeviceList_UpdateDevice(NAV_DEVICE *p_device,NAV_USHORT dev_list_index);

 /******************************************************************************
 *
 *  Function Name : NAV_DeviceList_CheckIfDeviceExist
 *
 ******************************************************************************/
 /*!
 *     \brief This function is used to add the device to the list.
 *               chaek if device exist in the list
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If succesful with the Un-Initialisation
 *                           2. NAV_STATUS_NOT_OK - If Un-Initialisation failed
 *                             because all applications for Navigator are not destroyed
 ******************************************************************************/
NAV_API_STATUS NAV_DeviceList_CheckIfDeviceExist(NAV_UBYTE *udn, NAV_USHORT dev_list_index);

/******************************************************************************
*
*  Function Name : NAV_DeviceList_UpdateDeviceAuthStatus
*
******************************************************************************/
/*!
*     \brief This function is used set the authentication status
*
*     \return   Returns the status of the request as NAV_API_STATUS.
*                  Possible values are
*                           1. NAV_STATUS_OK - If succesful with the setting
*                                        of the authorisation status.
*                           2. NAV_STATUS_NOT_OK - if failed to set.
******************************************************************************/
NAV_API_STATUS NAV_DeviceList_UpdateDeviceAuthStatus(
                     NAV_DEVICE_AUTH_STATUS auth_status, NAV_DEVICE* p_device);

/******************************************************************************
*
*  Function Name : NAV_DeviceList_GetDeviceInfoAndListIndex
*
******************************************************************************/
/*!
*     \brief This function is used get the NAV_Device and list index from the udn.
*
*     \return   Returns the status of the request as NAV_API_STATUS.
*                  Possible values are
*                           1. NAV_STATUS_OK - If succesful with the Un-Initialisation
*                           2. NAV_STATUS_NOT_OK - If Un-Initialisation failed
*                             because all applications for Navigator are not destroyed
******************************************************************************/
NAV_DEVICE* NAV_DeviceList_GetDeviceInfoAndListIndex(
                NAV_USHORT *p_dev_list_index, NAV_UBYTE *p_udn);

/******************************************************************************
*
*  Function Name : NAV_DeviceList_GetDeviceInfoByListIndex
*
******************************************************************************/
/*!
*     \brief This function is used get the NAV_Device with the udn and list index.
*
*     \return   Returns the device if found in the list else NULL
******************************************************************************/
NAV_DEVICE* NAV_DeviceList_GetDeviceInfoByListIndex(NAV_USHORT p_dev_list_index,
                                                    NAV_UBYTE *p_udn);
/******************************************************************************
*
*  Function Name : NAV_DeviceList_GetDeviceInfoFromUDN
*
******************************************************************************/
/*!
*     \brief This function is used to get the device information based on the input UDN.
*     \param[in]: p_udn: UDN string which consists of device UDN
*                 pDevice: pointer to buffer where to fill the device information.
*     \param[out]: pDevice: Filled device information.
*      \return  Returns the status of the request as NAV_API_STATUS.
*                  Possible values are
*                           1. NAV_STATUS_OK - If device information successful;ly retrieved.
*                           2. NAV_STATUS_NOT_OK - If device not found based on UDN
******************************************************************************/
NAV_API_STATUS NAV_DeviceList_GetDeviceInfoFromUDN(NAV_UBYTE * p_udn,NAV_DEVICE* pDevice);

#endif /* DLNA_DEVICE_H_INCLUDED */
