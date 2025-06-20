#include "type.h"
#include "device.h"
#include "apitype.h"
#include "apievent.h"
#include "xtvtypes.h"
#include "apisvm.h"
#include "memcfg.h"
#include "apiofs.h"
#include "locator.h"
#include "apigui.h"
#include "apiinit.h"
#include "apiprov.h"
#include "psclite_nvram.h"
#include "x37_ctlg.h"
#include "api_ffs.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "storage.h"

#include "srsbookingserver.h"

/*For Logger*/
#include "appenglog.h"

/* Generalizing the debug macro for this file specific debug macro*/
 #if (defined _DEBUG  || defined WIN32)
 #define EPGE_DBG(params) EPGE_SRSBOOKINGSERVER_DBG(params)
 #else
 #define EPGE_DBG(params) 
 #endif

static void HandleBookingServerAddedOrUpdated(PL_SRS_BOOKING_SERVER_DETAILS *server_info);
static void HandleBookingServerRemoved();
STATUS SRSBOOKINGSERVER_StatusHandler(ULONG event,void *payload)
{
    STATUS status = OK;
    PL_SRS_BOOKING_SERVER_DETAILS *server_details = (PL_SRS_BOOKING_SERVER_DETAILS *)payload;

    EPGE_DBG(("Received event: %#X, Payload: %#X",event,payload));

    if(server_details != NULL)
    {
        switch(event)
        {
            case EV_SRS_BOOKING_SERVER_REMOVED:
                HandleBookingServerRemoved();
                /*Notify EPG about a new server or the selected server as removed from network*/
                break;
            case EV_SRS_BOOKING_SERVER_ADDED:
            case EV_SRS_BOOKING_SERVER_UPDATED:
                /*Some property of the selected server has changed or a server has been selected for booking. Update to NVRAM and notify EPG*/
                HandleBookingServerAddedOrUpdated(server_details);
                break;
        }

        /*Clean up the payload buffers*/
        if(server_details->friendly_name)
        {
            APIUpnpFreePayloadBuffer(server_details->friendly_name);
        }

        if(server_details->udn)
        {
            APIUpnpFreePayloadBuffer(server_details->udn);
        }
    }
    return status;
}

static void HandleBookingServerRemoved()
{
    /*Notify EPG about the selected server is removed from network.
	  Not Required right now EPG is setting the server.*/
}

static void HandleBookingServerAddedOrUpdated(PL_SRS_BOOKING_SERVER_DETAILS *server_info)
{
    MEDIASERVER_SETTINGS upnp_settings = {{0},{0}};

    if(server_info->friendly_name)
    {
        EPGE_DBG(("Added/Received Server friendly name: %s",server_info->friendly_name));
        memcpy(upnp_settings.friendly_name,server_info->friendly_name,EPGE_NV_MAX_FRIENDLY_NAME_SIZE);
    }

    if(server_info->udn)
    {
        EPGE_DBG(("Added/Received Server UDN: %s",server_info->udn));
        strncpy(upnp_settings.device_udn,server_info->udn,EPGE_NV_MAX_UDN_SIZE);
    }

    ENGAPIStorageSetUpnpBookingServerSettings(&upnp_settings,FALSE);
}
