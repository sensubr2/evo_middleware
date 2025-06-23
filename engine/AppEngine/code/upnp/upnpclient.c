
/*
    Copyright (c) CISCO Limited 2014

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    CISCO Limited and may not be used except in accordance with the terms
    of the license that you have entered into with CISCO Limited.
    Use of this material without an express license from CISCO Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

/* TODO: Clean the header inclusions */
#include <string.h>
#include <stdlib.h>

#include "type.h"
#include "device.h"

#include "xtv1_037.h"
#include "x37_init.h"

#include "apitype.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apigui.h"
#include "apigui32.h"
#include "apigfx.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apihdtv.h"
#include "apidld.h"
#include "apisienq.h"
#include "apievent.h"
#include "apiusrio.h"
#include "apirtc.h"
#include "apioig.h"
#include "apiprov.h"
#include "apierror.h"
#include "apimodem.h"
#include "apinvram.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "locator.h"
#include "ucos.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/*msp header*/
#include "msptypes.h"
#include "mspif.h"
#include "api_upnp.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Girgit */
#include "gimtypes.h"

/*appmgr header files*/
#include "appmgr.h"
#include "appmgrevent.h"

/* AppEngine */
#include "appbase.h"
#include "states.h"
#include "parental.h"
#include "transportstream.h"
#include "istorage.h"
#include "data2ird.h"
#include "dvbsim.h"
#include "blocked.h"
#include "videoguard.h"
#include "system.h"
#include "stream.h"
#include "usermonitoring.h"
#include "favourites.h"
#include "onsim.h"
#include "hidef.h"
#include "purchase.h"
#include "xtvsim.h"
#include "autofav.h"
#include "swdownload.h"
#include "remotercsaction.h"
#ifdef FEATURE_AUTO_FAVOURITES
#include "setypes.h"
#include "sequery.h"
#include "sedbm.h"
#endif

#ifdef FEATURE_AUTO_STANDBY
#include "autostandby.h"
#endif /*FEATURE_AUTO_STANDBY*/
#include "appip.h"
#include "appevent.h"
#include "xtvcontrol.h"
#include "xtvappinit.h"
#include "pmm.h"
#include "housekeeping.h"
#include "ip.h"
#include "api_dvci.h"
#include "davinciapi.h"
#include "streamstate.h"
#include "remotebook.h"
#include "simonitoring.h"
#include "storage.h"
#include "epgads.h"
#include "dlna.h"
#include "clientdef.h"
#ifdef FEATURE_EPGE_UPNP_DEVICE_SETTINGS
#include "systemlocator.h"
#include "systemstring.h"
#include "cmc_util.h"
#endif /* FEATURE_EPGE_UPNP_DEVICE_SETTINGS */

#include "upnpclient.h"

/*For Logger*/
#include "appenglog.h"

#if (defined _DEBUG || defined WIN32)
    #define EPGE_DBG(params) EPGE_UPNPCLIENT_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#define NUMBER_OF_SEREVR_HEADERS (1)

#define UPNP_SERVICES_NONE      (0)

#if (defined(FEATURE_MEDIA_EXTENDER) || defined(FEATURE_MEDIA_GATEWAY_CLIENT))
static UPNPMGRStatusHandler f_upnp_status_handler = NULL;
static STATUS AppEngineUpnpManagerStatusClbk(_in_ UPNP_STATUS upnp_status);
static void NotifyUPNPMGRStatus(_in_ ULONG upnp_mgr_status);
#endif

#ifdef FEATURE_EPGE_UPNP_DEVICE_SETTINGS

static ULONG GetAuthorizedUpnpServices(void);
static ULONG GetUpnpServicesInStandBy (void);
static ULONG GetUpnpServicesFromNvram (void);
static ULONG GetUpnpServicesToEnable(void);
static STATUS ControlUpnpServices(_in_ ULONG enable_services);
static STATUS ControlUpnpServicesOnCardStatus (_in_ UBYTE card_status);
static STATUS SetUPNPMultiValuedDeviceProperty(
                                        _in_ UBYTE string[][UPNP_CLIENT_DESCRIPTION_INFO_MAX_SIZE],
                                        _in_ UPNP_DEVICE_PROPERTY prop_type,
                                        _in_ UBYTE no_of_strings);
static ULONG GetUpnpDefaultServices (void);
#ifdef FEATURE_MEDIA_GATEWAY
static BOOLEAN is_enabled = FALSE;
#endif /*FEATURE_MEDIA_GATEWAY*/
#endif /* FEATURE_EPGE_UPNP_DEVICE_SETTINGS */

#ifdef ENABLE_BG_DEVICE_DISCOVERY
static BOOLEAN GetDeviceTypeBasedFeatureAuthentication(USHORT device_type);
static STATUS StopBGDiscovery(void);
static STATUS StartBGDiscovery(_in_ NAV_DEVICE_FILTER *nav_device_filter);
static void FillNavDeviceFilter(_in_ ENG_DLNA_DEVICE_DISCOVERY_CONFIG *dev_disc_config,
    _in_out_ NAV_DEVICE_FILTER *nav_device_filter);
static STATUS BGDiscoveryStartHandler(void);
static STATUS ControlUpnpCommandHandler(_in_ UPNP_CP_OPERATION_CMD opr_cmd);
static STATUS ControlUpnpCPOperations(_in_ UBYTE card_status);
#endif /* ENABLE_BG_DEVICE_DISCOVERY */



#if (defined(FEATURE_MEDIA_EXTENDER) || defined(FEATURE_MEDIA_GATEWAY_CLIENT))
void ENGAPIUPNPClientGetUPNPStatus(_out_ ULONG *upnp_status)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIUPNPClientGetUPNPStatus"));

    if (upnp_status != NULL)
    {
        status = APIGetUpnpManagerStatus((UPNP_STATUS *)upnp_status);
        EPGE_DBG(("ENGAPIUPNPClientGetUPNPStatus  status [%d] upnp_status [%d]",
            status, *upnp_status));
    }

    EPGE_EXIT_DBG(("ENGAPIUPNPClientGetUPNPStatus"));
}

void ENGAPIUPNPClientRegisterStatusHandler(_in_ UPNPMGRStatusHandler handler)
{
    EPGE_ENTRY_DBG(("ENGAPIUPNPClientRegisterStatusHandler:"));
    f_upnp_status_handler = handler;

    EPGE_EXIT_DBG(("ENGAPIUPNPClientRegisterStatusHandler"));
}
#endif
/*********************External Functions exposed*****************************/

void UPNPCLIENT_InitGlobals(void)
{
    EPGE_ENTRY_DBG(("UPNPCLIENT_InitGlobals"));
    /* Will be implemented later */

    EPGE_EXIT_DBG(("UPNPCLIENT_InitGlobals"));
}

void UPNPCLIENT_Init(void)
{
    EPGE_ENTRY_DBG(("UPNPCLIENT_Init"));

#if (defined(FEATURE_MEDIA_EXTENDER) || defined(FEATURE_MEDIA_GATEWAY_CLIENT))
    STATUS status = ERROR;

    status = APIRegisterForUpnpManagerStatus(AppEngineUpnpManagerStatusClbk);
#endif

    EPGE_EXIT_DBG(("UPNPCLIENT_Init"));
}

#if (defined(FEATURE_MEDIA_EXTENDER) || defined(FEATURE_MEDIA_GATEWAY_CLIENT))
void UPNPCLIENT_Handler(void* payload )
{
    UPNP_CLIENT_PAYLOAD *pl = (UPNP_CLIENT_PAYLOAD*)payload;

    EPGE_ENTRY_DBG(("UPNPCLIENT_Init"));

    /*Currently there is single event , So direct call has been made. Latter
    same handler can be used for multiple types of upnp event*/
    if (pl != NULL)
    {
       NotifyUPNPMGRStatus(pl->upnp_mgr_status);
    }

    EPGE_EXIT_DBG(("UPNPCLIENT_Init"));
}
#endif

#ifdef ENABLE_BG_DEVICE_DISCOVERY

STATUS UPNPCLIENT_ControlCPOperations(void)
{
    STATUS status = ERROR;
    UBYTE card_status = CA_CARD_REMOVED;

    EPGE_ENTRY_DBG(("UPNPCLIENT_ControlCPOperations"));

    ENGAPIVideoguardGetCardStatus(&card_status);
    status = ControlUpnpCPOperations(card_status);

    EPGE_EXIT_DBG(("UPNPCLIENT_ControlCPOperations"));
    return status;
}

STATUS UPNPCLIENT_StopCPOperations(void)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("UPNPCLIENT_StopCPOperations"));

    status = ControlUpnpCommandHandler(UPNP_CP_CMD_BG_DISCOVERY_STOP);
    EPGE_DBG(("UPNPCLIENT_StopCPOperations: UPNP_CP_CMD_BG_DISCOVERY_STOP status %x",status));

    EPGE_EXIT_DBG(("UPNPCLIENT_StopCPOperations"));

    return status;
}
#endif /* ENABLE_BG_DEVICE_DISCOVERY */

/* To control the Upnp Services */
#ifdef FEATURE_EPGE_UPNP_DEVICE_SETTINGS

STATUS UPNPCLIENT_ControlServices(void)
{
    STATUS status = ERROR;
    UBYTE card_status = CA_CARD_REMOVED;
    ULONG services_to_enable;

    EPGE_ENTRY_DBG(("UPNPCLIENT_ControlServices"));

    /* UPNP support required for EVO14 project which is in cardless mode */
    /* Added to support enable UPNP services in cardless mode also */
    if (SYSTEM_IsFeatureAuthorizedInCardless(FEATURE_ID_COMPANION_DEVICE) == TRUE)
    {
        /* Enable upnp service by default for project in card less mode */
        services_to_enable = GetUpnpServicesToEnable();
#ifdef FEATURE_HOUSEHOLD_FILTER_ENABLED
        /* Disable upnp services if DRMA is down */
        if (FALSE == VIDEOGUARD_IsDRMAStatusActive())
        {
            services_to_enable = UPNP_SERVICES_NONE;
        }
#endif /* FEATURE_HOUSEHOLD_FILTER_ENABLED*/
        status = ControlUpnpServices (services_to_enable);
    }
    else
    {
        ENGAPIVideoguardGetCardStatus (&card_status);
        status = ControlUpnpServicesOnCardStatus(card_status);
    }

    EPGE_EXIT_DBG(("UPNPCLIENT_ControlServices"));

    return status;
}

STATUS UPNPCLIENT_RestartServices(void)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("UPNPCLIENT_RestartServices"));

    /* Disable services if already enabled. */
    ControlUpnpServices(UPNP_SERVICES_NONE);

    /* Re-start the services. */
    status = UPNPCLIENT_ControlServices();

    EPGE_EXIT_DBG(("UPNPCLIENT_RestartServices"));

    return status;
}

#ifdef FEATURE_MEDIA_GATEWAY
void UPNPCLIENT_SetEnableServices(BOOLEAN enable)
{
      is_enabled = enable;
}

STATUS UPNPCLIENT_EnableServices(void)
{
    STATUS status = ERROR;

       EPGE_ENTRY_DBG(("UPNPCLIENT_EnableServices"));

       if(is_enabled)
       {
              /* Re-start the services. */
             status = UPNPCLIENT_ControlServices();

              /* Setting the flag as FALSE. */
              UPNPCLIENT_SetEnableServices(FALSE);
       }
        EPGE_EXIT_DBG(("UPNPCLIENT_EnableServices"));
        return status;
}
#endif /*FEATURE_MEDIA_GATEWAY*/

STATUS UPNPCLIENT_SetServerProperties(_in_ CLIENT_UPNP_MEDIASERVER_PROPERTIES *props_data)
{
    STATUS status = ERROR;
    UBYTE server_hdr[NUMBER_OF_SEREVR_HEADERS][UPNP_CLIENT_DESCRIPTION_INFO_MAX_SIZE] = {{0}};

    if (NULL != props_data)
    {
        if (NULL != props_data->server_header)
        {
            memcpy(server_hdr[0], props_data->server_header, UPNP_CLIENT_DESCRIPTION_INFO_MAX_SIZE);
            /* Setting the UPNP server header */
            status = SetUPNPMultiValuedDeviceProperty(server_hdr,
                    UPNP_DEVICE_PROPERTY_SERVER_HEADER, NUMBER_OF_SEREVR_HEADERS);
        }

        /* Setting the client filters, the server will respond only to
           those clients which are support these filters */
        status |= SetUPNPMultiValuedDeviceProperty(
                        props_data->upnp_client_info.client_info,
                        UPNP_DEVICE_PROPERTY_CLIENT_FILTERS,
                        props_data->upnp_client_info.no_client_info);
    }

    EPGE_DBG(("UPNPCLIENT_SetServerProperties return status [%d]", status));
    return status;
}

STATUS UPNPCLIENT_SetDeviceProperty(_in_ UBYTE *string, _in_ ULONG type)
{
    UPNP_SET_PROPERTY upnp_device_property = {0};
    STATUS status = ERROR;
    SYSTEM_STATUS sys_status = SYSTEMSTRING_STATUS_OK;

    EPGE_ENTRY_DBG(("UPNPCLIENT_SetDeviceProperty"));

    EPGE_DBG(("UPNPCLIENT_SetDeviceProperty: type: [%d] string: [%s]", type, string));

    if ((type <= UPNP_DEVICE_PROPERTY_SYSTEM_STRING_INVALID_LOW) ||
        (type >= UPNP_DEVICE_PROPERTY_SYSTEM_STRING_INVALID_HIGH) ||
        (string == NULL))
    {
        EPGE_ERROR_DBG(("UPNPCLIENT_SetDeviceProperty: Invalid input."));
        status = ERROR;
    }
    else
    {

        /* check if the accepted string is UTF8 compliant*/
        if(APPBASE_CheckUTF8StringPresent(string) == TRUE)
        {
            sys_status = SYSTEMSTRING_CreateLong( string,
                                        (uint16_t )strlen((char *)string),
                                        SYSTEMSTRING_ENCODING_ASCII,
                                        (uint16_t) SYSTEMLANG_ISO639_any,
                                        (BOOLEAN)TRUE,
                                        (SYSTEMSTRING_Handle *) &upnp_device_property.data.str_handle);

            if (sys_status == SYSTEMSTRING_STATUS_OK)
            {
                status = OK;
            }
        }
        else
        {
            status = ENGAPICmcUtilGetUtf8SystemStringFromDvbString(string,
            &upnp_device_property.data.str_handle);
        }

        if (OK == status)
        {
            upnp_device_property.type = (UPNP_DEVICE_PROPERTY)type;

            status = APISetUpnpDeviceProperties(upnp_device_property);
            SYSTEMSTRING_Destroy(upnp_device_property.data.str_handle);
        }
    }

    EPGE_DBG(("UPNPCLIENT_SetDeviceProperty: status: [%d]", status));

    EPGE_EXIT_DBG(("UPNPCLIENT_SetDeviceProperty"));
    return status;
}

#endif /* FEATURE_EPGE_UPNP_DEVICE_SETTINGS */

#ifdef FEATURE_EPGE_UPNP_DEVICE_SETTINGS
static ULONG GetUpnpServicesInStandBy (void)
{
    ULONG services_to_enable = 0;

#ifdef FEATURE_UPNP_MEDIASERVER
    services_to_enable |= UPNP_SERVICES_MEDIASERVER_CDS | UPNP_SERVICES_MEDIASERVER_SRS |
                UPNP_SERVICES_MEDIASERVER_AVT | UPNP_SERVICES_MEDIASERVER_CM;
#endif /* FEATURE_UPNP_MEDIASERVER */

#ifdef FEATURE_UPNP_REMOTEUI
    services_to_enable |= UPNP_SERVICES_REMOTE_UI_MANAGER_RUI;
#endif /* FEATURE_UPNP_REMOTEUI */

#ifdef ENABLE_VWS_SUPPORT
    services_to_enable |= UPNP_SERVICES_VSOAPI_DEVICE;
#endif /* ENABLE_VWS_SUPPORT */

#ifdef ENABLE_DIAL_SERVER
    services_to_enable |= UPNP_SERVICES_DIAL_DEVICE;
#endif /* ENABLE_DIAL_SERVER */

#ifdef FEATURE_MEDIA_GATEWAY
    services_to_enable |= ( UPNP_SERVICES_MEDIASERVER_AVT | UPNP_SERVICES_MEDIASERVER_CM) ;
#endif
    EPGE_DBG(("services to enable in GetUpnpServicesInStandBy is 0x%lx", services_to_enable));

    return services_to_enable;
}

static ULONG GetUpnpDefaultServices (void)
{
    ULONG services_to_enable = 0;

    EPGE_DBG(("GetUpnpDefaultServices"));

#ifdef ENABLE_DIAL_SERVER
    services_to_enable |= UPNP_SERVICES_DIAL_DEVICE;
#endif /* ENABLE_DIAL_SERVER */

    return services_to_enable;
}

static ULONG GetAuthorizedUpnpServices (void)
{
    ULONG enabled_services = 0;

#if ((defined FEATURE_UPNP_REMOTEUI) || (defined ENABLE_VWS_SUPPORT) || ((defined FEATURE_UPNP_MEDIASERVER) && (defined FEATURE_UPNP_MEDIARENDERER)) \
        || (defined FEATURE_UPNP_MEDIASERVER) || (defined FEATURE_MEDIA_GATEWAY))
    BOOLEAN is_authorized = FALSE;
#endif

#ifdef FEATURE_UPNP_REMOTEUI
    is_authorized = SYSTEM_IsFeatureAuthorized(FEATURE_ID_REMOTE_UI);

    if (is_authorized == TRUE)
    {
        enabled_services |= UPNP_SERVICES_REMOTE_UI_MANAGER_RUI;
    }
#endif /* FEATURE_UPNP_REMOTEUI */


#ifdef ENABLE_VWS_SUPPORT
    is_authorized = SYSTEM_IsFeatureAuthorized(FEATURE_ID_VSOAPI_DEVICE);

	/*Test code*/
    if (is_authorized == TRUE)
    {
        enabled_services |= UPNP_SERVICES_VSOAPI_DEVICE;
    }
#endif /* ENABLE_VWS_SUPPORT */

#ifdef ENABLE_DIAL_SERVER
        enabled_services |= UPNP_SERVICES_DIAL_DEVICE;
        EPGE_DBG(("DIAL Device authorized by default"));
#endif /* ENABLE_DIAL_SERVER */

#if defined(FEATURE_UPNP_MEDIASERVER) && defined(FEATURE_UPNP_MEDIARENDERER)
    is_authorized = SYSTEM_IsFeatureAuthorized(FEATURE_ID_COMPANION_DEVICE);

    if (is_authorized == TRUE)
    {
        enabled_services |= (UPNP_SERVICES_MEDIASERVER_CDS | UPNP_SERVICES_MEDIASERVER_SRS |
            UPNP_SERVICES_MEDIARENDERER_RCS | UPNP_SERVICES_MEDIARENDERER_AVT |
            UPNP_SERVICES_MEDIARENDERER_CM);
    }
#endif /* defined(FEATURE_UPNP_MEDIASERVER) && defined(FEATURE_UPNP_MEDIARENDERER) */

#ifdef FEATURE_UPNP_MEDIASERVER
#ifdef FEATURE_PROXIMITY_SUPPORT
    is_authorized = TRUE;
#endif

#ifdef FEATURE_MR_DVR_SERVER
    is_authorized = SYSTEM_IsFeatureAuthorized(FEATURE_ID_MRDVR);
#endif

    if (is_authorized == TRUE)
    {
        enabled_services |= (UPNP_SERVICES_MEDIASERVER_CDS | UPNP_SERVICES_MEDIASERVER_AVT |
                UPNP_SERVICES_MEDIASERVER_SRS | UPNP_SERVICES_MEDIASERVER_CM) ;
    }
#endif /* FEATURE_UPNP_MEDIARENDERER */

#ifdef FEATURE_MEDIA_GATEWAY
        is_authorized = SYSTEM_IsFeatureAuthorized(FEATURE_ID_MEDIA_GATEWAY);

        if (is_authorized == TRUE)
        {
            /*CDS and SRS services to be enmabled as a part of gateway profile for content browsing; later once VSO comes in, it will be removed*/
            enabled_services |= ( UPNP_SERVICES_MEDIASERVER_AVT | UPNP_SERVICES_MEDIASERVER_CM | UPNP_SERVICES_MEDIASERVER_CDS | UPNP_SERVICES_MEDIASERVER_SRS) ;
        }
#endif /* FEATURE_MEDIA_GATEWAY */


    EPGE_DBG(("GetAuthorizedUpnpServices services 0x%lx", enabled_services));

    return enabled_services;
}

static ULONG GetUpnpServicesFromNvram (void)
{
    STORAGE_UPNP_DEVICE_SETTINGS upnp_settings = {0};
    STATUS status = ERROR;

    status = ENGAPIStorageGetUpnpDeviceSettings(&upnp_settings);

    EPGE_DBG(("services enabled in nvram is 0x%lx status is 0x%x",
        upnp_settings.enabled_services, status));

    return upnp_settings.enabled_services;
}

static STATUS ControlUpnpServices(_in_ ULONG enable_services)
{
    STATUS status = ERROR;
    STORAGE_UPNP_DEVICE_SETTINGS upnp_settings = {0};

    ENGAPIStorageGetUpnpDeviceSettings(&upnp_settings);

    /* Make it proper mask of upnp services before processing. */
    enable_services = (enable_services & (ULONG)UPNP_SERVICES_ALL_SERVICES);

    /*ULive01752348*/
    if(upnp_settings.friendly_name[0] == '\0')
    {
        EPGE_DBG(("Friendly name not set. Not enabling any devices"));
    }

    /*Blank friendly name should not be set from EPG here*/
    /* Enable the set of upnp services.*/
    if ((enable_services != 0) && (upnp_settings.friendly_name[0] != '\0'))
    {
        EPGE_DBG(("friendly_name[%s] ",upnp_settings.friendly_name));

        status = UPNPCLIENT_SetDeviceProperty(upnp_settings.friendly_name,
            UPNP_DEVICE_PROPERTY_FRIENDLY_NAME);

        EPGE_DBG(("ControlUpnpServices: Friendly name setting status[%d]", status));


        status = APIControlUPnPServices(enable_services, TRUE);
    }

    /* Disable all other upnp services. */
    if (((~enable_services) & UPNP_SERVICES_ALL_SERVICES) != 0)
    {
        status |= APIControlUPnPServices(((~enable_services) & UPNP_SERVICES_ALL_SERVICES), FALSE);
    }

    EPGE_DBG(("ControlUpnpServices enabled services 0x%lx and status is 0x%x",
        enable_services, status));

    return status;
}

static STATUS ControlUpnpServicesOnCardStatus (_in_ UBYTE card_status)
{
    STATUS status = ERROR;
    ULONG services_to_enable = 0;

    EPGE_DBG(("Card Status is %d", card_status));

    switch (card_status)
    {
        case CA_CARD_READY:
            services_to_enable = GetUpnpServicesToEnable();
#ifdef FEATURE_HOUSEHOLD_FILTER_ENABLED
            /* When DRMA goes down on server, it shall say bye bye with exsisting
               domain ID and advertise itself without domain ID */
            if (FALSE == VIDEOGUARD_IsDomainIdAvailable())
            {
                services_to_enable = UPNP_SERVICES_NONE;
                status = ControlUpnpServices (services_to_enable);
                EPGE_DBG(("ControlUpnpServicesOnCardStatus: DRM deactivated: Disable UPNP services status[0x%X]", status));

                /* Reset the cached domainid and restart the upnp services, so that it will advertise without domainid */
                VIDEOGUARD_ResetCachedDomainID();
                services_to_enable = GetUpnpServicesToEnable();
                status = SYSTEM_DRMAStatusChangeHandler();
            }
#endif /* FEATURE_HOUSEHOLD_FILTER_ENABLED*/
            status = ControlUpnpServices (services_to_enable);
            break;

        case CA_CARD_REMOVED:
            services_to_enable = UPNP_SERVICES_NONE;
            status = ControlUpnpServices (services_to_enable);
            break;

        default:
            status = ERROR;
            break;
    }

    EPGE_DBG(("ControlUpnpServicesOnCardStatus enabled services 0x%lx and status is 0x%x",
            services_to_enable, status));

    return status;
}

static ULONG GetUpnpServicesToEnable(void)
{
    ULONG services_to_enable = 0;

    ULONG services_to_enable_in_stand_by = 0;
    ULONG services_enabled_in_nvram = 0;
    ULONG services_enabled_in_card_bits = 0;
    ULONG services_enabled_by_default = 0;
    OPERATING_MODES operating_mode = STANDBY_MODE;

    services_to_enable_in_stand_by = GetUpnpServicesInStandBy ();
    services_enabled_in_nvram = GetUpnpServicesFromNvram ();
    services_enabled_in_card_bits = GetAuthorizedUpnpServices ();
    services_enabled_by_default = GetUpnpDefaultServices();

    APIGetSTBOperatingMode(&operating_mode);

    services_to_enable = (services_enabled_in_nvram & services_enabled_in_card_bits) | \
                          services_enabled_by_default;

    if (operating_mode == STANDBY_MODE)
    {
        services_to_enable &= services_to_enable_in_stand_by;
    }
     EPGE_DBG(("GetUpnpServicesToEnable return %d", services_to_enable));

    return services_to_enable;

}

static STATUS SetUPNPMultiValuedDeviceProperty(
        _in_ UBYTE property[][UPNP_CLIENT_DESCRIPTION_INFO_MAX_SIZE],
        _in_ UPNP_DEVICE_PROPERTY prop_type,
        _in_ UBYTE no_of_strings)
{
    STATUS status = ERROR;
    UBYTE str_index = 0;
    UPNP_MULTIVALUED_PROPERTY upnp_string_info = {0};
    UPNP_SET_PROPERTY upnp_device_property = {0};
    SYSTEMSTRING_Handle upnp_string_hndl[UPNP_CLIENT_DESCRIPTION_INFO_MAX_NUMBER] = {NULL};
    UBYTE str_buffer[UPNP_CLIENT_DESCRIPTION_INFO_MAX_SIZE] = {0};
    UBYTE delimiter[] = {DOMAIN_ID_PREFIX};
    UBYTE *sub_string_ptr = NULL;

    for (str_index = 0; str_index < no_of_strings; str_index++)
    {
#ifdef FEATURE_HOUSEHOLD_FILTER_ENABLED
        status = SYSTEM_InsertDomainIdIntoBuffer(str_buffer,
                    property[str_index], UPNP_CLIENT_DESCRIPTION_INFO_MAX_SIZE);
        EPGE_DBG(("SetUPNPMultiValuedDeviceProperty des_buff[%s]", str_buffer));

        if (status != OK)
#endif /* FEATURE_HOUSEHOLD_FILTER_ENABLED */
        {
            memcpy(str_buffer, property[str_index], UPNP_CLIENT_DESCRIPTION_INFO_MAX_SIZE);
            status = OK;
        }
        EPGE_DBG(("SetUPNPMultiValuedDeviceProperty: status[%d] str_buffer[%s] "
                    "is_drm_active[%d]", status, str_buffer, VIDEOGUARD_IsDRMAStatusActive()));

        status |= ENGAPICmcUtilGetUtf8SystemStringFromDvbString(
                        str_buffer, &upnp_string_hndl[upnp_string_info.number_of_values]);

        if (OK == status)
        {
            EPGE_DBG(("SetUPNPMultiValuedDeviceProperty str_buffer[%d]:[%s]", str_index, str_buffer));
            upnp_string_info.number_of_values ++;
        }
        else
        {
            EPGE_DBG(("SetUPNPMultiValuedDeviceProperty error at index[%d]", str_index));
            break;
        }
    }

    EPGE_DBG(("SetUPNPMultiValuedDeviceProperty: actual no of sting[%d],"
        "num of valid strings handles[%d] status:[%d]",
        no_of_strings, upnp_string_info.number_of_values, status));

    if (OK == status)
    {
        upnp_device_property.type = prop_type;
        upnp_string_info.str_handles = upnp_string_hndl;
        upnp_device_property.data.aggr_data.data = &upnp_string_info;
        upnp_device_property.data.aggr_data.data_len = sizeof(UPNP_MULTIVALUED_PROPERTY);
        status = APISetUpnpDeviceProperties(upnp_device_property);
        EPGE_DBG(("SetUPNPMultiValuedDeviceProperty: APISetUpnpDeviceProperties status[%d]", status));
    }

    for (str_index = 0; str_index < no_of_strings; str_index++)
    {
        if (upnp_string_hndl[str_index] != SYSTEMSTRING_NULL_HANDLE)
        {
            SYSTEMSTRING_Destroy(upnp_string_hndl[str_index]);
            EPGE_DBG(("SetUPNPMultiValuedDeviceProperty SYSTEMSTRING_Destroy client_index [%d]",str_index));
        }
    }

    EPGE_DBG(("SetUPNPMultiValuedDeviceProperty: status:[%d]", status));

    return status;
}
#endif /* FEATURE_EPGE_UPNP_DEVICE_SETTINGS */

#ifdef ENABLE_BG_DEVICE_DISCOVERY

static BOOLEAN GetDeviceTypeBasedFeatureAuthentication(USHORT device_type)
{
    BOOLEAN is_authenticated = FALSE;

    switch (device_type)
    {
    case DLNA_DEV_DISCOVERY_FILTER_MASK_MEDIASHARE:
        /* TODO: At present, MediaShare feature authentication is based on CA Service Id,
           hence once that support is available from client macro, changes will
           be incorporated here. */
        break;

    case DLNA_DEV_DISCOVERY_FILTER_MASK_MRDVR:
#ifdef FEATURE_PROXIMITY_SUPPORT
	is_authenticated = TRUE;
#endif

#if ((defined FEATURE_MR_DVR_CLIENT_PH2) || (defined FEATURE_BG_UPNP_DEVICE_DISCOVERY))
        is_authenticated = SYSTEM_IsFeatureAuthorized(FEATURE_ID_MRDVR);
#endif
        break;

    case DLNA_DEV_DISCOVERY_FILTER_MASK_MEDIAGATEWAY:
#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
        is_authenticated = TRUE;
#endif
        break;

        case DLNA_DEV_DISCOVERY_FILTER_MASK_VIDEOSCAPE:
#ifdef FEATURE_PROXIMITY_SUPPORT
        is_authenticated = TRUE;
#endif
        break;

    default:
        EPGE_ERROR_DBG(("GetDeviceTypeBasedFeatureAuthentication: Unknown"
            " device_type: [%d]", device_type));
        break;
    }

    EPGE_DBG(("GetDeviceTypeBasedFeatureAuthentication: DeviceType: [%d] is_authenticated: [%d]",
        device_type , is_authenticated));
    return is_authenticated;
}

static STATUS StopBGDiscovery(void)
{
    UPNP_CP_OPERATION upnp_client_opr = {0,};
    STATUS status = NOT_OK;

    upnp_client_opr.operation_cmd = UPNP_CP_CMD_BG_DISCOVERY_STOP;

    /* No data, hence specify number as 0. */
    upnp_client_opr.dataparam_count = 0;
    upnp_client_opr.operation_data = NULL;

    /* Stop CP operations for stopping the BG discovery. */
    status = APIControlUpnpCPOperation(&upnp_client_opr);
    EPGE_DBG(("StopBGDiscovery: APIControlUpnpCPOperation : [%d]", status));

    return status;
}

static void FillNavDeviceFilter(_in_ ENG_DLNA_DEVICE_DISCOVERY_CONFIG *dev_disc_config,
    _in_out_ NAV_DEVICE_FILTER *nav_device_filter)
{
    USHORT length       = 0;

    APIStrLen((UBYTE *)dev_disc_config->dev_filter_name, &length);
    if (length >= NAV_MAX_DEVICE_FILTER_LEN)
    {
        length = NAV_MAX_DEVICE_FILTER_LEN - 1;
    }

    nav_device_filter->device_filters[nav_device_filter->number_of_device_filters].string_len = length;

    APIStrnCpy((UBYTE*)&nav_device_filter->device_filters[nav_device_filter->number_of_device_filters].string,
                        (const UBYTE *)dev_disc_config->dev_filter_name, length);
    nav_device_filter->device_filters[nav_device_filter->number_of_device_filters].string[length] = '\0';

    nav_device_filter->number_of_device_filters++;
}

static STATUS StartBGDiscovery(_in_ NAV_DEVICE_FILTER *nav_device_filter)
{
    STATUS status = NOT_OK;
    UPNP_CP_OPERATION_DATA operation_data[UPNP_CP_OPR_DATA_MAX] = {{0,},};
    UPNP_CP_OPERATION upnp_client_opr = {0,};
    ENG_DLNA_CLIENT_SETTINGS dlna_settings = {{{0,},},};
    ENG_DLNA_STB_SELF_CONFIGURATION dlna_self_config = {0,};
    USHORT length       = 0;

    upnp_client_opr.operation_cmd = UPNP_CP_CMD_BG_DISCOVERY_START;

    /* Fill Discovery Filters. */
    operation_data[upnp_client_opr.dataparam_count].datatype =
        UPNP_CP_OPR_DATA_DEVICE_FILTER;
    operation_data[upnp_client_opr.dataparam_count].data.aggr_data.data_len =
        sizeof(NAV_DEVICE_FILTER);
    operation_data[upnp_client_opr.dataparam_count].data.aggr_data.data =
        (void *)nav_device_filter;
    upnp_client_opr.dataparam_count++;

    /* Fill the timeout value. */
    CLIENT_GetDLNADevDiscoverySettings(&dlna_settings);
    operation_data[upnp_client_opr.dataparam_count].datatype =
        UPNP_CP_OPR_DATA_TIMEOUT;
    operation_data[upnp_client_opr.dataparam_count].data.int_value =
        dlna_settings.discovery_timeout;
    upnp_client_opr.dataparam_count++;

    /* Fill the host device type value. */
    CLIENT_GetSelfDLNAConfiguration(&dlna_self_config);
    operation_data[upnp_client_opr.dataparam_count].datatype =
        UPNP_CP_OPR_DATA_DEVICE_TYPE;
    operation_data[upnp_client_opr.dataparam_count].data.int_value =
        dlna_self_config.device_type;
    upnp_client_opr.dataparam_count++;

    /* Entry for Discovery Type. */
    operation_data[upnp_client_opr.dataparam_count].datatype =
        UPNP_CP_OPR_DATA_DISCOVERY_TYPE;
    operation_data[upnp_client_opr.dataparam_count].data.int_value =
        DLNA_DISCOVER_DMS;
    upnp_client_opr.dataparam_count++;

    upnp_client_opr.operation_data = operation_data;

    /* Start CP operations for starting the BG discovery. */
    status = APIControlUpnpCPOperation(&upnp_client_opr);
    EPGE_DBG(("StartBGDiscovery: APIControlUpnpCPOperation : [%d]", status));

    return status;
}

static STATUS BGDiscoveryStartHandler(void)
{
    STATUS status = NOT_OK;
    UBYTE  idx          = 0;
    USHORT num_filters  = 0;
    BOOLEAN is_feature_authenticated = FALSE;
    ENG_DLNA_DEVICE_DISCOVERY_CONFIG *dev_disc_config = NULL;
    NAV_DEVICE_FILTER nav_device_filter = {0};

    num_filters = CLIENT_NumDLNADeviceDiscoveryConfiguration();
    EPGE_DBG(("BGDiscoveryStartHandler: Number of device filters defined in client config = %d",
                num_filters));
    num_filters = (num_filters > NAV_MAX_NUM_OF_DEVICE_FILTERS) ?
        NAV_MAX_NUM_OF_DEVICE_FILTERS : num_filters;

    for (idx = 0; idx < num_filters; idx++)
    {
        dev_disc_config = NULL;
        status = CLIENT_GetDLNADeviceDiscoveryConfiguration(idx, &dev_disc_config);
        EPGE_DBG(("BGDiscoveryStartHandler: dev_filter[%d].filter_index = %d , filter_name = %s"
            " enable_in_bg = %d", idx, dev_disc_config->dev_filter_type,
            dev_disc_config->dev_filter_name, dev_disc_config->is_auto_discoverable));

        /* Get Feature authentication i.e. whether client is allowed to discover
           this device or not. */
        is_feature_authenticated = GetDeviceTypeBasedFeatureAuthentication(dev_disc_config->dev_filter_type);

        if ((NULL != dev_disc_config) && (TRUE == dev_disc_config->is_auto_discoverable) &&
            (is_feature_authenticated == TRUE))
        {
            FillNavDeviceFilter(dev_disc_config, &nav_device_filter);
        }
        else if ((TRUE == dev_disc_config->is_auto_discoverable) &&
            (is_feature_authenticated == FALSE))
        {
            /* TODO: Stop the particular device filtering. */
            status = StopBGDiscovery();
            EPGE_DBG(("BGDiscoveryStartHandler: coming in the else loop, need to be handled."));
        }
        else
        {
            EPGE_DBG(("BGDiscoveryStartHandler: auto discoverable false."));
        }
    }

    EPGE_DBG(("BGDiscoveryStartHandler: nav_device_filter.number_of_device_filters: [%d]\n",
        nav_device_filter.number_of_device_filters));
    if (nav_device_filter.number_of_device_filters > 0)
    {
        status = StartBGDiscovery(&nav_device_filter);
    }
    else
    {
        status = StopBGDiscovery();
        EPGE_DBG(("BGDiscoveryStartHandler: Since No Device configured, hence stop the discovery."));
    }

    EPGE_DBG(("BGDiscoveryStartHandler: return status: [%d]", status));
    return status;
}

static STATUS ControlUpnpCommandHandler(_in_ UPNP_CP_OPERATION_CMD opr_cmd)
{
    STATUS status = NOT_OK;

    switch (opr_cmd)
    {
    case UPNP_CP_CMD_BG_DISCOVERY_START:
        status = BGDiscoveryStartHandler();
        break;
    case UPNP_CP_CMD_BG_DISCOVERY_STOP:
        status = StopBGDiscovery();
        break;

    default:
        EPGE_ERROR_DBG(("ControlUpnpCommandHandler: Unknown operation command: [%d]", opr_cmd));
        break;
    }

    EPGE_DBG(("ControlUpnpCommandHandler: operation command: [%d] return status: [%d]", opr_cmd, status));
    return status;
}

static STATUS ControlUpnpCPOperations(_in_ UBYTE card_status)
{
    STATUS status = ERROR;
    ULONG ip_connection_state = COMM_LINK_ERROR;
#ifdef FEATURE_PROXIMITY_SUPPORT
    PROXIMITY_CONFIG_STATE proximity_state = PROXIMITY_STATE_DISABLED;
#endif
#if ((defined FEATURE_HOUSEHOLD_FILTER_ENABLED) || (defined FEATURE_SECURE_HOME_NETWORK_SUPPORT))
    BOOLEAN domain_id_available = FALSE;
#endif

    EPGE_DBG(("ControlUpnpCPOperations: Card Status is %d", card_status));

#ifdef FEATURE_PROXIMITY_SUPPORT
    proximity_state = ENGAPIVideoguardGetProximityControlState();
    EPGE_DBG(("ControlUpnpCPOperations: proximity_state is %d", proximity_state));

    if (PROXIMITY_STATE_ENABLED == proximity_state)
    {
#endif

    switch (card_status)
    {
        case CA_CARD_READY:
            /* Check for ethernet connectivity and card pairing. */
            status = ENGAPIGetIPConnectionState(RETURN_PATH_ETHERNET, 0, &ip_connection_state);
            EPGE_DBG(("ControlUpnpCPOperations: ip_connection_state %d status: %d",
                ip_connection_state, status));
#if ((defined FEATURE_HOUSEHOLD_FILTER_ENABLED) || (defined FEATURE_SECURE_HOME_NETWORK_SUPPORT))
                domain_id_available = VIDEOGUARD_IsDomainIdAvailable();

                status |= (domain_id_available == TRUE) ? OK : ERROR;

                EPGE_DBG(("ControlUpnpCPOperations: domain id available %d status: %d",
                    domain_id_available, status));
#endif /* FEATURE_SECURE_HOME_NETWORK_SUPPORT*/

            if ((status == OK) && (ip_connection_state == COMM_LINK_CONNECTED))
            {
                EPGE_DBG(("ControlUpnpCPOperations: opr_cmd UPNP_CP_CMD_BG_DISCOVERY_START"));
                status = ControlUpnpCommandHandler(UPNP_CP_CMD_BG_DISCOVERY_START);
            }
            else
            {
                EPGE_DBG(("ControlUpnpCPOperations: opr_cmd UPNP_CP_CMD_BG_DISCOVERY_STOP"));
                status = ControlUpnpCommandHandler(UPNP_CP_CMD_BG_DISCOVERY_STOP);
            }
            break;

        case CA_CARD_REMOVED:
            /* Stop the existing BG discovery as the personal bit is not set. */
            status = ControlUpnpCommandHandler(UPNP_CP_CMD_BG_DISCOVERY_STOP);
            break;

        default:
            status = ERROR;
            break;
    }

#ifdef FEATURE_PROXIMITY_SUPPORT
    }
    else if (PROXIMITY_STATE_DISABLED == proximity_state)
    {
        status = ControlUpnpCommandHandler(UPNP_CP_CMD_BG_DISCOVERY_STOP);
    }
#endif

    EPGE_DBG(("ControlUpnpCPOperations status is [%x]", status));

    return status;
}
#endif /* ENABLE_BG_DEVICE_DISCOVERY */

#if (defined(FEATURE_MEDIA_EXTENDER) || defined(FEATURE_MEDIA_GATEWAY_CLIENT))

static void NotifyUPNPMGRStatus(_in_ ULONG upnp_mgr_status)
{
    EPGE_DBG(("NotifyUPNPMGRStatus: upnp_mgr_status [%d]", upnp_mgr_status));

    if (f_upnp_status_handler != NULL)
    {
        f_upnp_status_handler(upnp_mgr_status);
    }
}

static STATUS AppEngineUpnpManagerStatusClbk(_in_ UPNP_STATUS upnp_status)
{
    STATUS status = ERROR;
    UPNP_CLIENT_PAYLOAD pl = {0};

    pl.upnp_mgr_status = upnp_status;
    EPGE_DBG(("AppEngineUpnpManagerStatusClbk upnp_status is [%x]", upnp_status));

    status = APISendSelfEvent(AP_EV_MISC_UPNP_MGR_STATUS_EVENT,
                        (void *)&pl, sizeof(UPNP_CLIENT_PAYLOAD));

    EPGE_DBG(("AppEngineUpnpManagerStatusClbk return status [%d]", status));
    return status;
}
#endif

