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

extern const char   ms_device_type[];
extern const char   cds_service_type[];
extern const char   conn_service_type[];
extern const char   metadata_service_type[];
extern const char   vs_microsoft_service_type[];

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
 void NAV_DeviceList_RemoveDevice( NAV_IN NAV_USHORT device_list_index,
                                                                        NAV_IN NAV_BYTE *udn,
                                                                        NAV_IN NAV_ULONG *dev_no);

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
void NAV_HandleDevTimeout( NAV_INT_PAYLOAD_TYPE type,void* pHandler_param,void **ret_handle);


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
                                   NAV_IN SYSTEMUTIL_XML_Document_t desc_doc,
                                   NAV_IN NAV_BYTE *location,
                                   NAV_IN NAV_USHORT device_list_index,
                                   NAV_IN NAV_INT32 upnp_handle);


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
                                               NAV_DEVICE** p_device);/*CQ1256712*/


#endif /* DLNA_DEVICE_H_INCLUDED */
