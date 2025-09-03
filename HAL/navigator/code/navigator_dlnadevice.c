/*****************************************************************************
*  Copyright (c) 2008  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*  Project Name        : MH CORE
*  Task/Module Name    : Navigator
*  File Name           : navigator_dlnadevice.c
*  Author              : Chandrashekar D kadlajji / T.Keerthi Kumar
*  Originated          :
*
*  Description         : This contains the device management  implementations of the Navigator module.
*
******************************************************************************
*
*  Modification History
*  ---------------------------------------------------------------------------
*  Date             Version     Author          Changes
*  ---------------------------------------------------------------------------
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/
/*Ansi Includes*/
#include "stdio.h"
#include "stdlib.h"
#include "string.h"

/*General  Include */
/*#include "ucos.h"*/

/*API Include*/
#include "parambagtypes.h"
#include "parambagapi.h"

/*Intermodule Include*/
#include "systemutil_xml.h"

/*Intramodule Include*/
#include "navitypes.h"
#include "naviapi.h"
#include "simclist.h"
#include "navigator_port.h"
#include "navigator_internal.h"
#include "navigator_common.h"
#include "navigator_discovery_mgr.h"
#include "simclist.h"
#include "navigator_dlnadevice.h"
#include "navigator_utils.h"
/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/

static list_t dlna_device_list[NAV_MAX_DISC_SESSIONS];

static NAV_BOOL device_initialized = NAV_FALSE;

extern OS_EVENT *NAV_EV_QUEUE;  /*!< @brief nav queu. */

const NAV_UBYTE cds_service_type[]           = "urn:schemas-upnp-org:service:ContentDirectory:1";

const NAV_UBYTE srs_service_type[]           = "urn:schemas-upnp-org:service:ScheduledRecording:2";

const NAV_UBYTE metadata_service_type[]      = "urn:tversity.com:service:X_TVersity_Metadata:1";

const NAV_UBYTE vs_microsoft_service_type[]  = "urn:microsoft.com:service:X_MS_MediaReceiverRegistrar:1";

const NAV_UBYTE all_cds_service[]            = "ContentDirectory";

const NAV_UBYTE all_srs_service[]            = "ScheduledRecording";

const NAV_UBYTE all_metadata_service[]       = "X_TVersity_Metadata";

const NAV_UBYTE all_ConnectioManager_service[]       = "ConnectionManager";

const NAV_UBYTE all_AVTransport_service[]       = "AVTransport";

const NAV_UBYTE all_BasicManagement_service[]       = "BasicManagement";

const NAV_UBYTE all_vsoapi_service[]       = "VSOAPIDevice";

#define NAV_MAJOR_STR       "major"
#define NAV_MAJOR_VER_CHAR  '1'

#define NAV_MINOR_STR       "minor"
#define NAV_MINOR_VER_CHAR  '0'

/*
   semaphore for protecting the global device list
   in a multi-task, asynchronous environment.
   All functions should pend on this semaphore before reading
   or writing the device list.
 */
static OS_EVENT *d_devicelist_sync_sem = NULL;

static NAV_ULONG  g_device_number_generator = 1;  /* acts as device number assigner, internal to Navigator */

/* Static Function Declarations */
static void NAV_Device_SubscribeEvents(NAV_DEVICE *p_device,SYSTEMUTIL_XML_Document_t desc_doc,NAV_UBYTE *location);

static void NAV_Device_UnSubscribeEvents( NAV_IN NAV_DEVICE *p_device );

static void NAV_DeviceList_SemLock(void);
static void NAV_DeviceList_SemUnLock(void);
static NAV_BOOL NAV_IsDeviceInitialized(void);

static void NAV_DEV_UpdateUPC(NAV_DEVICE *p_device, NAV_UBYTE *p_str);
static void NAV_DEV_UpdateDevType(NAV_DEVICE *p_device, NAV_UBYTE *p_str);
static void NAV_DEV_UpdateFriendlyName(NAV_DEVICE *p_device, NAV_UBYTE *p_str);
static void NAV_DEV_UpdateURLBase(NAV_DEVICE *p_device, NAV_UBYTE *p_str);
static void NAV_DEV_UpdatePresentationURL(NAV_DEVICE *p_device, NAV_UBYTE *p_str);
static void NAV_DEV_UpdateManufacturer(NAV_DEVICE *p_device, NAV_UBYTE *p_str);
static void NAV_DEV_UpdateManufacturerURL(NAV_DEVICE *p_device, NAV_UBYTE *p_str);
static void NAV_DEV_UpdateModelDesc(NAV_DEVICE *p_device, NAV_UBYTE *p_str);
static void NAV_DEV_UpdateModelNumber(NAV_DEVICE *p_device, NAV_UBYTE *p_str);
static void NAV_DEV_UpdateSTBFeatureList(NAV_DEVICE *p_device, NAV_UBYTE *p_str);
static void NAV_DEV_UpdateModelURL(NAV_DEVICE *p_device, NAV_UBYTE *p_str);
static void NAV_DEV_UpdateVideoscapeURL(NAV_DEVICE *p_device, NAV_UBYTE *p_str);
static void NAV_DEV_UpdateSerialNumber(NAV_DEVICE *p_device, NAV_UBYTE *p_str);
static void NAV_DEV_UpdateModelName(NAV_DEVICE *p_device, NAV_UBYTE *p_str);
static void NAV_DEV_UpdateUDN(NAV_DEVICE *p_device, NAV_UBYTE *p_str);
static void NAV_DEV_UpdateSAC4PortNumber(NAV_DEVICE *p_device, NAV_UBYTE *p_str);
static void NAV_DEV_UpdateDeviceIP(NAV_DEVICE *p_device, NAV_UBYTE *p_str);
static void NAV_DEV_UpdateDRMDeviceIdentifier(NAV_DEVICE *p_device, NAV_UBYTE *p_str);

static void NAV_DEV_CopyCDSServiceParam(NAV_DEVICE *p_device, NAV_DEV_SUBSCRIBE_PARAM_HDLR * p_service_params);
static void NAV_DEV_CopyMetaDataServiceParam(NAV_DEVICE *p_device, NAV_DEV_SUBSCRIBE_PARAM_HDLR * p_service_params);
#if defined(MRDVR_SRS_CLIENT)
static void NAV_DEV_CopySRSSServiceParam(NAV_DEVICE *p_device, NAV_DEV_SUBSCRIBE_PARAM_HDLR * p_service_params);
#endif /* MRDVR_SRS_CLIENT */
typedef void (*NAV_FP_ParseServiceParam)(NAV_DEVICE *p_device, NAV_DEV_SUBSCRIBE_PARAM_HDLR * p_service_params);

typedef void (*NAV_FP_ParseDevDescDocument) (NAV_DEVICE *p_device, NAV_UBYTE *p_str);

typedef struct _dev_description_param
{
    NAV_UBYTE * p_param_name;
    NAV_FP_ParseDevDescDocument fp_param_hdlr;
}NAV_DEV_DESCRIPTION_PARAM_HDLR;

typedef struct _service_parse_hdlr
{
    NAV_UBYTE * p_service_name;
    NAV_FP_ParseServiceParam  fp_service_hdlr;
}NAV_DEV_SERVICE_PARSE_HDLR;

static NAV_DEV_SERVICE_PARSE_HDLR l_service_parse_hdlr [] =
                                        {
                                             {NAV_STR(cds_service_type),            NAV_DEV_CopyCDSServiceParam},
                                             {NAV_STR(metadata_service_type),       NAV_DEV_CopyMetaDataServiceParam},
#if defined(MRDVR_SRS_CLIENT)
                                             {NAV_STR(srs_service_type),            NAV_DEV_CopySRSSServiceParam},
#endif /* MRDVR_SRS_CLIENT */
                                             {NAV_STR(""),           NULL}
                                        };

static NAV_DEV_DESCRIPTION_PARAM_HDLR l_device_parse_hdlr[] =
                                        {
                                            {NAV_STR("modelName"),       NAV_DEV_UpdateModelName},
                                            {NAV_STR("UDN"),             NAV_DEV_UpdateUDN},
                                            {NAV_STR("UPC"),             NAV_DEV_UpdateUPC},
                                            {NAV_STR("deviceType"),      NAV_DEV_UpdateDevType},
                                            {NAV_STR("friendlyName"),    NAV_DEV_UpdateFriendlyName},
                                            {NAV_STR("URLBase"),         NAV_DEV_UpdateURLBase},
                                            {NAV_STR("presentationURL"), NAV_DEV_UpdatePresentationURL},
                                            {NAV_STR("manufacturer"),    NAV_DEV_UpdateManufacturer},
                                            {NAV_STR("manufacturerURL"), NAV_DEV_UpdateManufacturerURL},
                                            {NAV_STR("modelDescription"),NAV_DEV_UpdateModelDesc},
                                            {NAV_STR("modelNumber"),     NAV_DEV_UpdateModelNumber},
                                            {NAV_STR("nds:X_NDS_STBFeatureList"),      NAV_DEV_UpdateSTBFeatureList},
                                            {NAV_STR("modelURL"),        NAV_DEV_UpdateModelURL},
                                            {NAV_STR("serialNumber"),    NAV_DEV_UpdateSerialNumber},
                                            {NAV_STR("nds:X_NDS_PortNumber"),NAV_DEV_UpdateSAC4PortNumber},
                                            {NAV_STR("nds:X_NDS_Device_Identifier"),NAV_DEV_UpdateDRMDeviceIdentifier},
                                            {NAV_STR("VideoscapeURL"),   NAV_DEV_UpdateVideoscapeURL},
                                            {NAV_STR(""),                NULL}
                                        };

/**************************************************
    SimCList related implementation
 *************************************************/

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
 ******************************************************************************/
static NAV_BOOL NAV_IsDeviceInitialized(void)
{
    return device_initialized;
}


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
 ******************************************************************************/
static NAV_BOOL NAV_DevNumberSeekerSanity(NAV_DEVICE *p_device, const void *indicator)
{
    NAV_BOOL ret_status = NAV_TRUE;

    if((NULL == p_device) || (NULL == indicator))
        ret_status = NAV_FALSE;

    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : DeviceList_DevNo_Seeker
 *
 ******************************************************************************/
 /*!
 *     \brief This is the Seeker of Elements - used to locate elements in the
 *            list based on device number.
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_SUCCESS - If able to locate the device.
 *                           2. NAV_FAILURE - If unable to locate the device in the list.
 *
 ******************************************************************************/
static int NAV_DevNo_Seeker(const void *el, const void *indicator)
{
    NAV_USHORT ret = NAV_FAILURE;
    NAV_DEVICE *p_device = (NAV_DEVICE *) el;
    NAV_ULONG dev_no;

    if(NAV_TRUE == NAV_DevNumberSeekerSanity(p_device, indicator))
    {
        dev_no = *((NAV_USHORT *) indicator);
        if(p_device->device_number == dev_no)
        {
            ret = NAV_SUCCESS;
        }
    }
    return ret;
}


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
 ******************************************************************************/
static NAV_BOOL NAV_SeekerSanity(NAV_DEVICE *p_device, NAV_UBYTE *p_str)
{
    NAV_BOOL ret_status = NAV_TRUE;

    if((NULL == p_device) || (NULL == p_str))
        ret_status = NAV_FALSE;

    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : NAV_UDN_Comparator
 *
 ******************************************************************************/
 /*!
 *     \brief This is the Comparison function used to sort, or during search.
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_SUCCESS - If able to locate the device.
 *                           2. NAV_FAILURE - If unable to locate the device in the list.
 *
 ******************************************************************************/
static int NAV_UDN_Comparator( NAV_IN const void *indicator,NAV_IN const void *el)
{
    NAV_USHORT ret = NAV_FAILURE;
    NAV_DEVICE *p_device = (NAV_DEVICE *) el;
    NAV_UBYTE *udn = (NAV_UBYTE *) indicator;

    if(NAV_TRUE == NAV_SeekerSanity(p_device, udn))
    {
        if(0 == NAV_STRCMP((p_device->device).udn, udn))
            ret = NAV_SUCCESS;
    }
    return ret;
}

/******************************************************************************
 *
 *  Function Name : NAV_DeviceList_Meter
 *
 ******************************************************************************/
 /*!
 *     \brief This is the function returns the size of the nav device.
 *
 *
 *      \return
 *                  Possible values are
 *                           1. sizeof the device
 *
 ******************************************************************************/
static size_t NAV_DeviceList_Meter( NAV_IN const void *el )
{
    el=el;        /*The input parameter is not referenced*/
    return sizeof(NAV_DEVICE);
}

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
NAV_BOOL NAV_IsMaxDeviceListReached(NAV_IN NAV_USHORT device_list_index, NAV_UBYTE max_devices)
{
    NAV_BOOL status = NAV_FALSE;
    NAV_BOOL loop_cond = NAV_FALSE;
    NAV_ULONG num_of_devices = 0;

    NAV_LOG_DECLARE_FUNCTION("NAV_IsMaxDeviceListReached");
    NAV_LOG_ENTRY();

    do
    {
        if (NAV_INVALID_INDEX == device_list_index)
        {
            status = NAV_TRUE;
            break;
        }

        NAV_DeviceList_SemLock();
        num_of_devices = list_size( &(dlna_device_list[device_list_index]));

        if( num_of_devices  >= max_devices)
        {
            /*Device exist in list */
            status = NAV_TRUE;
        }
        NAV_DeviceList_SemUnLock();

    }while (loop_cond);

    NAV_LOG_EXIT();

    return status;
}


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
void NAV_DeviceList_Init( void )
{
    NAV_USHORT nav_i;

    if (d_devicelist_sync_sem == NULL)
    {
         d_devicelist_sync_sem = OSSemCreate(1);
    }

    NAV_DeviceList_SemLock();
    if( NAV_FALSE == NAV_IsDeviceInitialized() )
    {
       for (nav_i = 0; nav_i < NAV_MAX_DISC_SESSIONS; nav_i++)
       {
          list_init( &dlna_device_list[nav_i] );

          /* request to store copies, and provide the metric function */
          list_attributes_copy( &(dlna_device_list[nav_i]), NAV_DeviceList_Meter, 1 );

          /* setting the seeker, so that the element can be located */
          list_attributes_seeker( &(dlna_device_list[nav_i]), NAV_DevNo_Seeker );

          /* setting the comparator, so the list can sort, find the min, max etc */
          list_attributes_comparator( &(dlna_device_list[nav_i]), NAV_UDN_Comparator );

          dlna_device_list[nav_i].in_use = NAV_FALSE;
       }
       device_initialized = NAV_TRUE;
    }
    NAV_DeviceList_SemUnLock();
}

/******************************************************************************
 *
 *  Function Name : NAV_DeviceList_UnInit
 *
 ******************************************************************************/
 /*!
 *     \brief This function has the termination methods for navigator device list.
 *
 *
 *      \return  void
 *
 *
 ******************************************************************************/
void NAV_DeviceList_UnInit( void )
{
    NAV_DEVICE *p_device = NULL;
    NAV_USHORT nav_i;

    if(NAV_TRUE == NAV_IsDeviceInitialized())
    {
        NAV_DeviceList_SemLock();
        for (nav_i=0;nav_i<NAV_MAX_DISC_SESSIONS;nav_i++)
        {
            /* starting an iteration "session" */
            list_iterator_start( &dlna_device_list[nav_i] );

            /* tell whether more values available */
            while( list_iterator_hasnext( &dlna_device_list[nav_i] ) )
            {
                /* get the next value */
                p_device = (NAV_DEVICE *) list_iterator_next( &dlna_device_list[nav_i] );
                if( NULL != p_device )
                {
                    NAV_Device_UnSubscribeEvents( p_device );
                }
            }
            /* stopping the iteration "session" */
            list_iterator_stop( &dlna_device_list[nav_i] );

            list_clear( &dlna_device_list[nav_i] );
        }
        NAV_DeviceList_SemUnLock();
        device_initialized = NAV_FALSE;
    }
}


/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
 /*!
 *     \brief
 *
 *
 *     \return
 *
 *
 ******************************************************************************/
static void NAV_DEV_CopyCDSServiceParam(NAV_DEVICE *p_device, NAV_DEV_SUBSCRIBE_PARAM_HDLR * p_service_params)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_DEV_CopyCDSServiceParam");
    NAV_LOG_ENTRY();

    if(NAV_TRUE == NAV_DlnaUtil_FindAndParseService(p_service_params))
    {
        NAV_STRCPY(p_device->device_specific_service.service_type,p_service_params->p_service_name);

        if(NULL != p_service_params->p_service_id)
        {
            NAV_STRCPY(p_device->device_specific_service.service_id,p_service_params->p_service_id);
            free(p_service_params->p_service_id);
        }

        if(NULL != p_service_params->p_event_sub_url)
        {
            NAV_STRCPY(p_device->device_specific_service.event_sub_url,p_service_params->p_event_sub_url);
            NAV_PORT_free(p_service_params->p_event_sub_url);
        }

        if(NULL != p_service_params->p_control_url)
        {
            NAV_STRCPY(p_device->device_specific_service.control_url,p_service_params->p_control_url);
            NAV_PORT_free(p_service_params->p_control_url);
        }
        p_device->device_specific_service.subscr_timeout = 100; /* TODO: Dummy value */
    }
    NAV_LOG_EXIT();
}

#if defined(MRDVR_SRS_CLIENT)

/******************************************************************************
 *
 *  Function Name :  NAV_DEV_CopySRSSServiceParam
 *
 ******************************************************************************/
 /*!
 *     \brief
 *
 *
 *     \return
 *
 *
 ******************************************************************************/
static void NAV_DEV_CopySRSSServiceParam(NAV_DEVICE *p_device, NAV_DEV_SUBSCRIBE_PARAM_HDLR * p_service_params)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_DEV_CopyCDSServiceParam");
    NAV_LOG_ENTRY();

    if(NAV_TRUE == NAV_DlnaUtil_FindAndParseService(p_service_params))
    {
        NAV_STRCPY(p_device->srs_service.service_type,p_service_params->p_service_name);

        if(NULL != p_service_params->p_service_id)
        {
            NAV_STRCPY(p_device->srs_service.service_id,p_service_params->p_service_id);
            free(p_service_params->p_service_id);
        }

        if(NULL != p_service_params->p_event_sub_url)
        {
            NAV_STRCPY(p_device->srs_service.event_sub_url,p_service_params->p_event_sub_url);
            NAV_PORT_free(p_service_params->p_event_sub_url);
        }

        if(NULL != p_service_params->p_control_url)
        {
            NAV_STRCPY(p_device->srs_service.control_url,p_service_params->p_control_url);
            NAV_PORT_free(p_service_params->p_control_url);
        }
        p_device->srs_service.subscr_timeout = 100; /* TODO: Dummy value */
    }
    NAV_LOG_EXIT();
}

#endif /* MRDVR_SRS_CLIENT */

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
 /*!
 *     \brief
 *
 *
 *     \return
 *
 *
 ******************************************************************************/

static void NAV_DEV_CopyMetaDataServiceParam(NAV_DEVICE *p_device, NAV_DEV_SUBSCRIBE_PARAM_HDLR * p_service_params)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_DEV_CopyMetaDataServiceParam");
    NAV_LOG_ENTRY();

    if(NAV_TRUE == NAV_DlnaUtil_FindAndParseService(p_service_params))
    {
        NAV_STRCPY(p_device->metadata_service.service_type,p_service_params->p_service_name);

        if(NULL != p_service_params->p_service_id)
        {
            NAV_STRCPY(p_device->metadata_service.service_id,p_service_params->p_service_id);
            free(p_service_params->p_service_id);
        }

        if(NULL != p_service_params->p_event_sub_url)
        {
            NAV_STRCPY(p_device->metadata_service.event_sub_url,p_service_params->p_event_sub_url);
            NAV_PORT_free(p_service_params->p_event_sub_url);
        }

        if(NULL != p_service_params->p_control_url)
        {
            NAV_STRCPY(p_device->metadata_service.control_url,p_service_params->p_control_url);
            NAV_PORT_free(p_service_params->p_control_url);
        }
        p_device->metadata_service.subscr_timeout = 100; /* TODO: Dummy value */
    }
    NAV_LOG_EXIT();
}
/******************************************************************************
 *
 *  Function Name : NAV_Device_SubscribeEvents
 *
 ******************************************************************************/
 /*!
 *   \brief
 *
 *
 *   \return  void
 *
 *
 ******************************************************************************/
static void NAV_Device_SubscribeEvents(NAV_DEVICE *p_device, SYSTEMUTIL_XML_Document_t desc_doc, NAV_UBYTE *location)
{
    NAV_DEV_SUBSCRIBE_PARAM_HDLR service_params;
    NAV_UBYTE l_index = 0;

    while(l_service_parse_hdlr[l_index].fp_service_hdlr != NULL)
    {
        service_params.p_service_name = l_service_parse_hdlr[l_index].p_service_name;
        service_params.xml_doc = desc_doc;
        service_params.p_location = location;
        service_params.p_control_url = NULL;
        service_params.p_event_sub_url = NULL;
        service_params.p_service_id = NULL;

        l_service_parse_hdlr[l_index].fp_service_hdlr(p_device, &service_params);
        l_index++;
    }
}

 /******************************************************************************
 *
 *  Function Name : NAV_Device_UnSubscribeEvents
 *
 ******************************************************************************/
 /*!
 *     \brief  UNSUBSCRIBE FOR EVENTS
 *
 *
 *      \return  void
 *
 *
 ******************************************************************************/
static void NAV_Device_UnSubscribeEvents( NAV_IN NAV_DEVICE *p_device)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Device_UnSubscribeEvents");

    if(NULL == p_device)
    {
        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,"p_device ptr is NULL"));
    }
    NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                "NAV_Device_UnSubscribeEvents() unsupported SID=%s",
                p_device->device_specific_service.event_sid));
}


/*********************************************************/
/*              Private API declarations                 */
/*********************************************************/

 /******************************************************************************
 *
 *  Function Name : NAV_UPNP_Checkversion
 *
 ******************************************************************************/
 /*!
 *     \brief This function checks for the device version.
 *
 * NOTE:  This is not used now as version check is happening in APP now.
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_FALSE - If there is mismatch in the version number.
 *                           2. NAV_TRUE - If both major and minor in the version number are 1
 *                               as specified in the UPnP architecture for UPnP 1.1.
 *
 ******************************************************************************/
NAV_BOOL NAV_UPNP_Checkversion(SYSTEMUTIL_XML_Document_t desc_doc)
{
    NAV_UBYTE *major;
    NAV_UBYTE *minor;
    NAV_BOOL ret_value = NAV_FALSE;

    if(NULL != (major = NAV_DlnaUtil_GetFirstDocumentItem(desc_doc, (const NAV_UBYTE *)NAV_MAJOR_STR)))
    {
        if(NULL != (minor = NAV_DlnaUtil_GetFirstDocumentItem(desc_doc, (const NAV_UBYTE *)NAV_MINOR_STR)))
        {
            if(((char)*major == NAV_MAJOR_VER_CHAR) && ((char)*minor == NAV_MINOR_VER_CHAR))
                 ret_value = NAV_TRUE;

            free( minor );
        }
        free(major);
    }
    return ret_value;
}

static void NAV_DEV_UpdateModelName(NAV_DEVICE *p_device, NAV_UBYTE *p_str)
{
    NAV_STRCPY(p_device->device.model_name, p_str);
}

static void NAV_DEV_UpdateUDN(NAV_DEVICE *p_device, NAV_UBYTE *p_str)
{
    NAV_STRCPY(p_device->device.udn, p_str);
}

static void NAV_DEV_UpdateUPC(NAV_DEVICE *p_device, NAV_UBYTE *p_str)
{
    NAV_STRCPY(p_device->device.upc, p_str);
}

static void NAV_DEV_UpdateDevType(NAV_DEVICE *p_device, NAV_UBYTE *p_str)
{
    NAV_STRCPY(p_device->device.device_type, p_str);
}

static void NAV_DEV_UpdateFriendlyName(NAV_DEVICE *p_device, NAV_UBYTE *p_str)
{
    NAV_STRCPY(p_device->device.friendly_name, p_str);
}

static void NAV_DEV_UpdateURLBase(NAV_DEVICE *p_device, NAV_UBYTE *p_str)
{
    NAV_STRCPY(p_device->device.base_url, p_str);
    NAV_DEV_UpdateDeviceIP(p_device, p_str);
}

/* TODO: When IPV6 is used need to update this function to support it. */
static void NAV_DEV_UpdateDeviceIP(NAV_DEVICE *p_device, NAV_UBYTE *p_str)
{
    ULONG a = 0;
    ULONG b = 0;
    ULONG c = 0;
    ULONG d = 0;

    sscanf((char*)p_str, "http://%ld.%ld.%ld.%ld:", &a, &b, &c, &d);
    sprintf((char*)p_device->device.dev_ip_address, "%ld.%ld.%ld.%ld", a, b, c, d);
}

static void NAV_DEV_UpdatePresentationURL(NAV_DEVICE *p_device, NAV_UBYTE *p_str)
{
    NAV_STRCPY(p_device->device.presentation_url, p_str);
}

static void NAV_DEV_UpdateManufacturer(NAV_DEVICE *p_device, NAV_UBYTE *p_str)
{
    NAV_STRCPY(p_device->device.manufacturer_name,p_str);
}

static void NAV_DEV_UpdateManufacturerURL(NAV_DEVICE *p_device, NAV_UBYTE *p_str)
{
    NAV_STRCPY(p_device->device.manufacturer_url, p_str);
}

static void NAV_DEV_UpdateModelDesc(NAV_DEVICE *p_device, NAV_UBYTE *p_str)
{
    NAV_STRCPY(p_device->device.model_description,p_str);
}

static void NAV_DEV_UpdateModelNumber(NAV_DEVICE *p_device, NAV_UBYTE *p_str)
{
    NAV_STRCPY(p_device->device.model_number,p_str);
}

static void NAV_DEV_UpdateSTBFeatureList(NAV_DEVICE *p_device, NAV_UBYTE *p_str)
{
    NAV_STRCPY(p_device->device.stb_feature_list,p_str);
}

static void NAV_DEV_UpdateModelURL(NAV_DEVICE *p_device, NAV_UBYTE *p_str)
{
    NAV_STRCPY(p_device->device.model_url,p_str);
}

/* 'VideoscapeURL' required to get the services of Videoscape device(which provides
 * MGW functionalities with RESTFUL apis) */
static void NAV_DEV_UpdateVideoscapeURL(NAV_DEVICE *p_device, NAV_UBYTE *p_str)
{
    NAV_STRCPY(p_device->device.config_url,p_str);
}

static void NAV_DEV_UpdateSerialNumber(NAV_DEVICE *p_device, NAV_UBYTE *p_str)
{
    NAV_STRCPY(p_device->device.serial_number,p_str);
}

static void NAV_DEV_UpdateSAC4PortNumber(NAV_DEVICE *p_device, NAV_UBYTE *p_str)
{
    p_device->device.port_no =
          NAV_UTIL_STRING_TO_ULONG((const char*)p_str, NULL, NAV_UTIL_BASE_DEC);
}

static void NAV_DEV_UpdateDRMDeviceIdentifier(NAV_DEVICE *p_device, NAV_UBYTE *p_str)
{
    NAV_STRCPY(p_device->device.drm_device_id, p_str);
}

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
DLNA_RESULT NAV_ParseDeviceDescription(NAV_DEVICE *p_device,SYSTEMUTIL_XML_Document_t desc_doc,NAV_UBYTE *location)
{
    DLNA_RESULT ret_status = DLNA_NOK;
    NAV_USHORT l_index = 0;
    NAV_UBYTE * p_str = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_ParseDeviceDescription");
    if(NAV_TRUE == NAV_IsDeviceInitialized())
    {
        ret_status = DLNA_OK;
        while((l_device_parse_hdlr[l_index].fp_param_hdlr != NULL))
        {
            p_str = (NAV_UBYTE*) NAV_DlnaUtil_GetFirstDocumentItem(desc_doc, (const NAV_UBYTE *)l_device_parse_hdlr[l_index].p_param_name);
            NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Adding [%d]", l_index));
            if(NULL != p_str)
            {
#ifdef ENABLE_EXTD_DBG
                NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Adding [%d: %s]: Value is [%s]",
                    l_index, l_device_parse_hdlr[l_index].p_param_name, p_str));
#endif
                l_device_parse_hdlr[l_index].fp_param_hdlr(p_device, p_str);
                free(p_str); /* TODO: Needs to be updated */
                p_str = NULL;
            }
            l_index++;
        }
        NAV_Device_SubscribeEvents(p_device, desc_doc, location);
    }
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Return Status:%d", ret_status));
    return ret_status;
}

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
NAV_API_STATUS NAV_DeviceList_UpdateDevice(NAV_DEVICE *p_device,NAV_USHORT dev_list_index)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_LONG pos = 0;

    NAV_LOG_DECLARE_FUNCTION("NAV_DeviceList_UpdateDevice");

    if (NAV_INVALID_INDEX != dev_list_index)
    {
       NAV_DeviceList_SemLock();
       pos = list_locate( &(dlna_device_list[dev_list_index]), p_device->device.udn );
       if(pos == -1)
       {
           p_device->device_number = g_device_number_generator++;
           list_append( &(dlna_device_list[dev_list_index]), p_device );
           NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Adding new entry [New Device Number:%d]",
                               p_device->device_number));
       }
       else
       {
           NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Updating Device Information at Position:%d", pos));
           /*list_delete_at(&(dlna_device_list[dev_list_index]),pos);
           list_insert_at(&(dlna_device_list[dev_list_index]), p_device ,pos);*/
       }
       status = NAV_STATUS_OK;
       NAV_DeviceList_SemUnLock();
#ifdef ENABLE_EXTD_DBG
       NAV_COMMON_PrintDeviceInfo(p_device);
#endif
    }

    return status;
}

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
 *                           2. NAV_STATUS_NOT_OK - If Un-Initialisation failed because all applications for
 *                               Navigator are not destroyed
 ******************************************************************************/
NAV_API_STATUS NAV_DeviceList_CheckIfDeviceExist(NAV_UBYTE *udn, NAV_USHORT dev_list_index)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_LONG pos = 0;

    if(NAV_INVALID_INDEX != dev_list_index)
    {
        NAV_DeviceList_SemLock();
        pos = list_locate( &(dlna_device_list[dev_list_index]), udn );
        if( pos != -1 )
            status = NAV_STATUS_OK;
        NAV_DeviceList_SemUnLock();
    }

    return status;
}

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
void NAV_DeviceList_RemoveDevice(NAV_USHORT dev_list_index, NAV_UBYTE *udn, NAV_ULONG *dev_no)
{
    NAV_INT32 device_position = -1;
    NAV_DEVICE *p_device_found = NULL;
    NAV_BOOL loop_cond = NAV_FALSE;

    NAV_LOG_DECLARE_FUNCTION("Dlna_Device_RemoveDevice");

    do
    {
        if(NAV_TRUE != NAV_IsDeviceInitialized())
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,"Device API not initialized "));
            break;
        }

        *dev_no = NAV_INVALID_HANDLE;    /*Initialising to invalid handle*/

        NAV_DeviceList_SemLock();
        if( list_size( &(dlna_device_list[dev_list_index]) ) == 0 )
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,"No devices are there in device list "));
            break;
        }

        device_position = list_locate( &(dlna_device_list[dev_list_index]), udn );
        if( device_position == -1)
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,"Device not found in the list to remove "));
            break;
        }

        if( device_position >= 0 )
        {
            p_device_found = list_get_at(&(dlna_device_list[dev_list_index]), (NAV_UINT32)device_position);
#ifdef ENABLE_EXTD_DBG
            NAV_COMMON_PrintRemoveDeviceNotification(p_device_found);/*Debug function*/
#endif
            *dev_no = p_device_found->device_number;
            NAV_Device_UnSubscribeEvents( p_device_found );
        }

        list_delete_at( &(dlna_device_list[dev_list_index]), (NAV_UINT32)device_position );
    }while(loop_cond);

    NAV_DeviceList_SemUnLock();
}

 /******************************************************************************
 *
 *  Function Name : NAV_DeviceList_ClearList
 *
 ******************************************************************************/
 /*!
 *     \brief This function is used to clear the list given the index to that
 *
 *
 *      \return  None
 *
 ******************************************************************************/
void NAV_DeviceList_ClearList(NAV_USHORT dev_list_index)
{
    if (NAV_INVALID_INDEX != dev_list_index)
    {
        NAV_DeviceList_SemLock();

        list_clear(&dlna_device_list[dev_list_index]);/*CQ01278234*/

        NAV_DeviceList_SemUnLock();
    }
    return;
}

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
 NAV_UINT32 NAV_DeviceList_Getsize(NAV_USHORT dev_list_index)
 {
     NAV_UINT32 listofsize = 0;

     NAV_DeviceList_SemLock();
     listofsize = list_size(&(dlna_device_list[dev_list_index]));
     NAV_DeviceList_SemUnLock();

     return listofsize;
 }

/******************************************************************************
*
*  Function Name :
*
******************************************************************************/
/*!
*     \brief
*
*
*      \return
*
******************************************************************************/
static NAV_API_STATUS NAV_SeekDeviceNumberSanity(NAV_USHORT dev_list_index,
                                                NAV_USHORT* dev_no, NAV_DEVICE* p_device)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;

    if(NAV_TRUE == NAV_IsDeviceInitialized())
    {
        nav_status = NAV_STATUS_OK;

        if ((NAV_INVALID_INDEX == dev_list_index) || (NULL == dev_no) || (NULL == p_device))
            nav_status = NAV_STATUS_INVALID_PARAMS;
    }
    return nav_status;
}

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
NAV_API_STATUS NAV_DeviceList_SeekDevNo(NAV_USHORT dev_list_index, NAV_USHORT* dev_no, NAV_DEVICE* p_device)
{
    NAV_DEVICE* p_dev_found = NULL;
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;

    status = NAV_SeekDeviceNumberSanity(dev_list_index, dev_no, p_device);
    if(NAV_STATUS_OK == status)
    {
        NAV_DeviceList_SemLock();
        p_dev_found = (NAV_DEVICE *)list_seek(&(dlna_device_list[dev_list_index]),dev_no);
        NAV_DeviceList_SemUnLock();
        if( NULL != p_dev_found)
        {
            memcpy(p_device, p_dev_found, sizeof(NAV_DEVICE));
        }
    }
    return status;
}

 /******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
 /*!
 *     \brief
 *
 *
 *      \return
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_DeviceSanity(NAV_DEVICE* p_device)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;

    if(NAV_TRUE == NAV_IsDeviceInitialized())
    {
        nav_status = NAV_STATUS_OK;

        if(NULL == p_device)
            nav_status = NAV_STATUS_INVALID_PARAMS;
    }
    return nav_status;
}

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
NAV_API_STATUS NAV_DeviceList_GetDeviceAt(NAV_USHORT dev_list_index, NAV_USHORT pos, NAV_DEVICE* p_device)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_DEVICE *p_device_at_pos = NULL;

    status = NAV_DeviceSanity(p_device);
    if(NAV_STATUS_OK == status)
    {
        NAV_DeviceList_SemLock();
        p_device_at_pos = list_get_at( &dlna_device_list[dev_list_index], pos );

        if( NULL != p_device_at_pos )
            memcpy( p_device, p_device_at_pos, sizeof(NAV_DEVICE) );
        else
            status = NAV_STATUS_NOT_OK;

        NAV_DeviceList_SemUnLock();
    }
    return status;
}

/******************************************************************************
 *
 *  Function Name : NAV_HandleDevTimeout
 *
 ******************************************************************************/
/*!
 *     \brief    This function updates the device discovery timeout status to
 *              applications
 *
 *      \return   None
 *
 ******************************************************************************/
static void NAV_UpdateTimeoutStatus(NAV_DISC_SESSION  *p_session)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_UpdateTimeoutStatus");
    p_session->current_state = NAV_TIMOEUT_NOTIFICATIN_RECEIVED;
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"NAV_UpdateTimeoutStatus p_session->tmr_hdl =%x", p_session->tmr_hdl));
    if(NULL != p_session->client_callbacks.discovery_callback)
    {
        p_session->tmr_hdl = NULL;
        (void)p_session->client_callbacks.discovery_callback(p_session->session_id, 0 ,
                                                       NAV_DEV_DISCOVERY_TIMEOUT,
                                                       NAV_API_TYPE_DISCOVERY,NAV_EC_SUCCESS);
    }
}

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
NAV_API_STATUS NAV_HandleDevTimeout( NAV_INT_PAYLOAD_TYPE type,void* pHandler_param,void *ret_handle)
{
    NAV_TMR_HDL tmr_hdl = (NAV_TMR_HDL)pHandler_param;
    NAV_DISC_SESSION *p_session = NULL;

    type = type; /*To avoid PC Lint Warnings*/
    ret_handle = ret_handle;/*To avoid PC Lint Warnings*/

    if(NAV_STATUS_OK == NAV_DISCOVERYMGR_GetSessionByTmrHandle(tmr_hdl,&p_session))
    {
        NAV_UpdateTimeoutStatus(p_session);
    }
    return NAV_STATUS_OK;
}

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
void NAV_DeviceTimeoutAlarmCallback(void * handle)
{
    NAV_INT_PAYLOAD msg_payload;

    NAV_LOG_DECLARE_FUNCTION("NAV_DeviceTimeoutAlarmCallback");

    memset(&msg_payload, 0, sizeof(NAV_INT_PAYLOAD));

    msg_payload.type = NAV_INT_PAYLOAD_TYPE_DEVICE_DISCOVERY_TIMEOUT;
    msg_payload.pHandler_param = handle;
    msg_payload.handler = NAV_HandleDevTimeout;

    if(OS_NO_ERR != OSQEasyPost(&msg_payload, sizeof(NAV_INT_PAYLOAD), NAV_EV_QUEUE,
                                 OSGetTaskID(), NAV_TASK_ID,NAV_EV_NEW_WORK))
    {
        NAV_LOG_FATAL((NAV_TRACE_INFO_FATAL, "OSQEasyPost failed at Discovery Timeout Update"));
    }
}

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
NAV_API_STATUS NAV_DeviceList_GetDeviceInfoFromUDN(
                                       NAV_IN     NAV_UBYTE * p_udn,
                                       NAV_IN_OUT NAV_DEVICE* pDevice)
{/*CQ1477913 : RootContainerBrowse*/
    NAV_ULONG list_indx = 0;
    NAV_LONG pos = 0;
    NAV_DEVICE *p_device_at_pos = NULL;
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;

    if((NULL != pDevice) && (NULL != p_udn))
    {
        for(list_indx = 0; list_indx < NAV_MAX_DISC_SESSIONS; list_indx++)
        {
            NAV_DeviceList_SemLock();

            pos = list_locate( &(dlna_device_list[list_indx]), p_udn);

            if(-1 != pos)
            {
                p_device_at_pos = list_get_at( &dlna_device_list[list_indx], (NAV_UINT32)pos );
                if( NULL != p_device_at_pos )
                {
                    memcpy(pDevice, p_device_at_pos, sizeof(NAV_DEVICE));

                    nav_status = NAV_STATUS_OK;
                }
            }
            NAV_DeviceList_SemUnLock();

            if(nav_status == NAV_STATUS_OK)
            {
                break;
            }
        }
    }

    return nav_status;
}
 /******************************************************************************
 *
 *  Function Name : NAV_DeviceList_GetDeviceFromUDN
 *
 ******************************************************************************/
 /*!
 *    \brief
 *
 *
 *    \return
 *
 ******************************************************************************/
NAV_API_STATUS NAV_DeviceList_GetDeviceFromUDN(NAV_USHORT dev_list_index, NAV_UBYTE * p_udn,
                                               NAV_DEVICE** p_device)
{
    NAV_API_STATUS status = NAV_STATUS_INVALID_PARAMS;
    NAV_DEVICE *p_device_at_pos = NULL;
    NAV_LONG pos = 0;

    if((NAV_INVALID_INDEX != dev_list_index) && (NULL != p_device) && (NULL != p_udn))
    {
        NAV_DeviceList_SemLock();
        pos = list_locate( &(dlna_device_list[dev_list_index]), p_udn);
        if(-1 != pos)
        {
            status = NAV_STATUS_NOT_OK;
            p_device_at_pos = list_get_at( &dlna_device_list[dev_list_index], (NAV_UINT32)pos );
            if( NULL != p_device_at_pos )
            {
                *p_device = p_device_at_pos;
                status = NAV_STATUS_OK;
            }
        }
        NAV_DeviceList_SemUnLock();
    }

    return status;
}

/******************************************************************************
*
*Function Name  :   NAV_DeviceList_GetDeviceInfoByUDN
*
******************************************************************************/
NAV_API_STATUS NAV_DeviceList_GetDeviceInfoByUDN( NAV_UBYTE *device_udn , NAV_OUT NAV_DEVICE *device_info )
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_LONG l_size=0;
    NAV_SHORT session_index = 0;
    NAV_SHORT list_position = 0;
    NAV_DEVICE *device_details = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_DeviceList_GetDeviceInfoByUDN");

    NAV_DeviceList_SemLock();
    for(session_index; session_index < NAV_MAX_DISC_SESSIONS; session_index++)
    {
        l_size = list_size(&(dlna_device_list[session_index]));
        for(list_position = 0; list_position < l_size; list_position++)
        {
            device_details = (NAV_DEVICE *)(list_get_at(&(dlna_device_list[session_index]),list_position));
            if(memcmp((char *)device_udn,(char*)device_details->device.udn,strlen(device_udn)) == 0)
            {
                memcpy((char *)device_info,(const char *)device_details,sizeof(NAV_DEVICE));
                status = NAV_STATUS_OK;
                break;
            }
        }
        if (status == NAV_STATUS_OK)
        {
            break;
        }
    }
    NAV_DeviceList_SemUnLock();

    return status;

}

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
NAV_API_STATUS NAV_DeviceList_UpdateDeviceAuthStatus(NAV_DEVICE_AUTH_STATUS auth_status, NAV_DEVICE* p_device)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_DeviceList_UpdateDeviceAuthStatus");

    NAV_DeviceList_SemLock();
    p_device->auth_status = auth_status;
    NAV_DeviceList_SemUnLock();

    status = NAV_STATUS_OK;

    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "auth_status[%d]", p_device->auth_status));

    return status;
}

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
                NAV_USHORT *p_dev_list_index, NAV_UBYTE *p_udn)
{
    NAV_SHORT session_index = 0;
    NAV_DEVICE *p_device = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_DeviceList_GetDeviceInfoAndListIndex");

    for(session_index = 0; session_index < NAV_MAX_DISC_SESSIONS; session_index++)
    {
        if (NAV_STATUS_OK == NAV_DeviceList_GetDeviceFromUDN(session_index, p_udn, &p_device))
        {
            *p_dev_list_index = session_index;
            NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "session_index[%d]\
                    p_dev_list_index[%d]", session_index, *p_dev_list_index));
            break;
        }
    }

    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "p_device[0x%x]", p_device));

    return p_device;
}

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
NAV_DEVICE* NAV_DeviceList_GetDeviceInfoByListIndex(NAV_USHORT p_dev_list_index, NAV_UBYTE *p_udn)
{
    NAV_DEVICE *p_device = NULL;
    NAV_LOG_DECLARE_FUNCTION("NAV_DeviceList_GetDeviceInfoByListIndex");
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "p_dev_list_index[%d]", p_dev_list_index));
    NAV_DeviceList_GetDeviceFromUDN(p_dev_list_index, p_udn, &p_device);
    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "p_device[0x%x]", p_device));
    return p_device;
}
/*******************************************************************************
 *
 *  Function Name : NAV_DeviceList_SemLock
 *
 *******************************************************************************/
/*!
 *  \brief    :
 *
 *  \param[in]: None
 *
 *  \return   :
 *******************************************************************************/
static void NAV_DeviceList_SemLock(void)
{
    NAV_UBYTE  error_flag;
    NAV_Lock(d_devicelist_sync_sem, OS_NO_TIMEOUT, &error_flag);
}

/*******************************************************************************
 *
 *  Function Name : NAV_DeviceList_SemUnLock
 *
 *******************************************************************************/
/*!
 *  \brief    :
 *
 *  \param[in]: None
 *
 *  \return   :
 *******************************************************************************/
static void NAV_DeviceList_SemUnLock(void)
{
    (void)NAV_UnLock(d_devicelist_sync_sem);
}

