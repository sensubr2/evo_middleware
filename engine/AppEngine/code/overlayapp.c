/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :                                                      *
*  File Name           :  overlayapp.c                                        *
*  Author              :                                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*                                                                             *
*                                                                             *
******************************************************************************/

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "type.h"
#include "device.h"

#include "xtv1_037.h"

/* Middleware specific includes */
#include "apitype.h"
#include "apigui.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiprov.h"
#include "api_cmm.h"
#include "apisienq.h"
#include "apicagen.h"
#include "apidld.h"
#include "apiofs.h"
#include "apihdtv.h"
#include "apimodem.h"
#include "api_ffs.h"
#include "apicontext.h"
#include "locator.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* AppManger specific headers */
#include "appmgr.h"
#include "api_dvci.h"
#include "api_ieng.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Girgit */
#include "gimtypes.h"

/* AppEngine specific includes */
#include "appbase.h"
#include "dvbsim.h"
#include "states.h"
#include "overlayapp.h"
#include "appmgrevent.h"
#include "transportstream.h"
#include "networksearch.h"
#include "system.h"
#include "streamstate.h"
#include "onsim.h"
#include "remotebook.h"
#include "parental.h"
#include "videoguard.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#include "clientdef.h"

/* For Logger */
#include "applog.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)    EPGE_OVERLAYAPP_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#define OVERLAY_START_FILE_NAME         "overlayapp.xml"
#define OVERLAY_XML_TOKENS              " <>/=\"\n\r\t"

#define OVERLAY_TAG_SD_LAYOUT           "SD_LAYOUT"
#define OVERLAY_TAG_HD_LAYOUT           "HD_LAYOUT"
#define OVERLAY_TAG_X                   "X"
#define OVERLAY_TAG_Y                   "Y"
#define OVERLAY_TAG_H                   "H"
#define OVERLAY_TAG_W                   "W"
#define OVERLAY_TAG_URL                 "URL"
#define OVERLAY_TAG_OVERLAYAPP          "OVERLAYAPP"
#define OVERLAY_TAG_HEADER_START        "!DOCTYPE"
#define OVERLAY_TAG_SERVICE_BOUND       "SERVICEBOUND"
#define OVERLAY_TAG_PROVIDER_ID			"PROVIDER_ID"
#define OVERLAY_TAG_APPLICATION_ID 		"APPLICATION_ID"
#define OVERLAY_TAG_IS_FULL_SCREEN 		"IS_FULL_SCREEN"

#define OVERLAY_TAG_VALUE_TRUE          "TRUE"
#define OVERLAY_TAG_VALUE_FALSE         "FALSE"

#define VALID_OVERLAYAPP_TAG_COUNT      (2)

static UBYTE*   f_overlay_app_url = NULL;
static OBJ_TAG  f_object_tag = 0;

/*********** Local functions Prototype ***********/
static void GetOverlayProperty(UBYTE* token, USHORT* prop);

static STATUS ParseOverlayAppProperties(UBYTE* data, ULONG size,
            APPMGR_OVERLAY_PROPERTIES* overlay_prop, UBYTE** start_object);

#ifdef FEATURE_APPLICATION_SIGNING
static STATUS VerifyFileData(UBYTE* url, UBYTE* data, ULONG size);
#endif /* FEATURE_APPLICATION_SIGNING */

static void NotifyOverlayAppTrigger(UBYTE* url, UBYTE* start_object,
            APPMGR_OVERLAY_PROPERTIES* overlay_prop);


/*********** AppEngine functions ***********/
/*****************************************************************************
*
* Function Name :   OVERLAYAPP_IsOverlayAppURL
* Description   :   Checks whether the given URL corresponds to a Overlay
*               :   Application or not
*
* Parameters    :   IN: url
*
* Returns       :   TRUE if the url belongs to an Overlay Application
*
*****************************************************************************/
BOOLEAN
    OVERLAYAPP_IsOverlayAppURL (_in_ UBYTE* url)
    {
        BOOLEAN is_overlay_app = FALSE;

        EPGE_DBG(("OVERLAYAPP_IsOverlayAppURL: Parameter: url = [%s]", url));

        if ((url != NULL) && (strstr((char*)url, OVERLAY_START_FILE_NAME) != NULL))
        {
            EPGE_DBG(("OVERLAYAPP_IsOverlayAppURL: Given URL [%s] is a valid Overlay Application URL "));
            is_overlay_app = TRUE;
        }

        return is_overlay_app;
    }

/*****************************************************************************
*
* Function Name :   OVERLAYAPP_OFSHandler
* Description   :   Handles the OFS Open Request
*
* Parameters    :   IN: event
*               :   IN: payload
*
* Returns       :   Status
*
*****************************************************************************/
STATUS
    OVERLAYAPP_OFSHandler(_in_ ULONG event, _in_ void *payload)
    {
        STATUS                      status          =   ERROR;
        UBYTE*                      start_object    =   NULL;
        APPMGR_OVERLAY_PROPERTIES   overlay_prop    =   {0};
        APPMGR_APP_STATE_CHANGE_INFO state_info = {0};
        STATUS                      ret_status      = STATUS_CONTINUE;

        EPGE_DBG(("OVERLAYAPP_OFSHandler: Parameter: event = [0x%x]  payload = [%p]", event, payload));

        switch (event)
        {
            case APPMGR_CB_RES_ACQUISITION_STATUS:
            {
                APPMGR_CB_RES_ACQUISITION_STATUS_DATA  *pl = (APPMGR_CB_RES_ACQUISITION_STATUS_DATA *)payload;
                if ((OBJ_TAG)pl->obj_tag == f_object_tag)
                {
                    EPGE_DBG(("OVERLAYAPP_OFSHandler: OFS Object Notification received for URL = [%s] ", f_overlay_app_url));
                    if ((pl->status == 0 /* Acquired */) && (OVERLAYAPP_IsOverlayAppURL(f_overlay_app_url) == TRUE))
                    {
                        EPGE_DBG(("OVERLAYAPP_OFSHandler: OFS Object Acquired "));
#ifdef FEATURE_APPLICATION_SIGNING
                        /* Application Verification */
                        status = VerifyFileData(f_overlay_app_url, pl->data, pl->size);

                        if (status == OK)
#endif /* FEATURE_APPLICATION_SIGNING */
                        {
#ifdef FEATURE_APPLICATION_SIGNING
                            EPGE_DBG(("OVERLAYAPP_OFSHandler: Application Signing Verification Completed "));
#endif /* FEATURE_APPLICATION_SIGNING */
                            status = ParseOverlayAppProperties(pl->data, pl->size, &overlay_prop, &start_object);

                            if ((status == OK) && (start_object != NULL))
                            {
                                EPGE_DBG(("OVERLAYAPP_OFSHandler: Overlay Application Properties and URL are paresed "));

                                /* copy input rect values itself to output rect */
				                overlay_prop.overlay_output_rect = overlay_prop.overlay_input_rect;

                                /* Notify EPG */
                                NotifyOverlayAppTrigger(f_overlay_app_url, start_object, &overlay_prop);

                                APIFree(start_object);
                                start_object = NULL;

                                if (f_overlay_app_url != NULL)
                                {
                                    APIFree(f_overlay_app_url);
                                    f_overlay_app_url = NULL;
                                }
                            }
                        }
                    }
                    else
                    {
                        /* Notify the application if it fails to acquire overlay application resource
                        or if the application url is not follwed by OVERLAY_START_FILE_NAME  */
                        state_info.application_handle = APPMGR_ILLEGAL_APPLICATION_HANDLE;
                        state_info.current_state = APPMGR_APP_STATE_FAILED;
                        state_info.previous_state = APPMGR_APP_STATE_UNDEF;
                        APPMGRNotifyApplicationStateChange(APPMGR_EV_APPLICATION_STATE_TRANSITION, (void *)&state_info);
                        EPGE_DBG(("OVERLAYAPP_OFSHandler: OFS Object Not Acquired "));
                    }

                    /* Close the OFS Object */
                    APIOfsObjectClose(f_object_tag);
                    f_object_tag = 0;

                    /* This status OK specifies that the message is for Overlay properties file open */
                    status = OK;
                    ret_status = OK;
                }
                break;
            }

            default:
                break;

        }
        return ret_status;
    }


/*****************************************************************************
*
* Function Name :   OVERLAYAPP_LaunchOverlayApplication
* Description   :   Launches the Overlay Application by opening the given url
*
* Parameters    :   IN: url
*
* Returns       :   Status
*
*****************************************************************************/
STATUS
    OVERLAYAPP_LaunchOverlayApplication(_in_ APPMGR_CB_OVERLAY_PROPERTIES* default_overlay_properties)
    {
        STATUS status = ERROR;
        APPMGR_OVERLAY_PROPERTIES overlay_properties ={ 0} ;
        USHORT              current_disp_res        	= 0;

        EPGE_DBG(("OVERLAYAPP_LaunchOverlayApplication: Open Application XML/HTML - URL = [%s] ", default_overlay_properties->url));

        /* If overlay application URL is not follwed by OVERLAY_START_FILE_NAME then get default values from client.h
        if not get the overlay parameters by parsing the xml*/
        if (OVERLAYAPP_IsOverlayAppURL(default_overlay_properties->url) != TRUE)
        {
            APIDavinci_GetInputResolution(&current_disp_res);
            if ((current_disp_res != DR_720X576P) && (current_disp_res != DR_720X480P))
            {
                status = CLIENT_GetOverlayApplicationData(&overlay_properties, FALSE);
            }
            else
            {
                status = CLIENT_GetOverlayApplicationData(&overlay_properties, TRUE);
            }
            if(status == OK)
            {
                if(default_overlay_properties->valid_overlay_properties == TRUE)
                {
                    overlay_properties.application_id = default_overlay_properties->overlay_properties.application_id;
                    overlay_properties.is_full_screen = default_overlay_properties->overlay_properties.is_full_screen;
                    overlay_properties.is_service_bound = default_overlay_properties->overlay_properties.is_service_bound;
                    overlay_properties.provider_id = default_overlay_properties->overlay_properties.provider_id;
                }
                overlay_properties.engine_type = default_overlay_properties->overlay_properties.engine_type;
                overlay_properties.appData = default_overlay_properties->overlay_properties.appData;

		  if((default_overlay_properties->overlay_properties.overlay_input_rect.height != 0) &&
                    (default_overlay_properties->overlay_properties.overlay_input_rect.width!= 0))
                {
			overlay_properties.overlay_input_rect.x = default_overlay_properties->overlay_properties.overlay_input_rect.x;
			overlay_properties.overlay_input_rect.y = default_overlay_properties->overlay_properties.overlay_input_rect.y;
			overlay_properties.overlay_input_rect.width = default_overlay_properties->overlay_properties.overlay_input_rect.width;
			overlay_properties.overlay_input_rect.height = default_overlay_properties->overlay_properties.overlay_input_rect.height;
                }

                if((default_overlay_properties->overlay_properties.overlay_output_rect.height != 0) &&
                    (default_overlay_properties->overlay_properties.overlay_output_rect.width != 0))
                {
                	overlay_properties.overlay_output_rect.x = default_overlay_properties->overlay_properties.overlay_output_rect.x;
			overlay_properties.overlay_output_rect.y = default_overlay_properties->overlay_properties.overlay_output_rect.y;
			overlay_properties.overlay_output_rect.width = default_overlay_properties->overlay_properties.overlay_output_rect.width;
			overlay_properties.overlay_output_rect.height = default_overlay_properties->overlay_properties.overlay_output_rect.height;
                }
                else
                {
                     /* when not available frm epg, the default values in client.h is taken as input and output */
                	overlay_properties.overlay_output_rect = overlay_properties.overlay_input_rect;
			/* the x and y co-ordinates are made 0 to show the full app */
			overlay_properties.overlay_input_rect.x = 0;
			overlay_properties.overlay_input_rect.y = 0;
                }

                EPGE_DBG(("OVERLAYAPP_LaunchOverlayApplication: Given HTML [%s] is a valid Application URL ", default_overlay_properties->url));
                APPMGRCreateOverlayApplication(default_overlay_properties->url, &overlay_properties);
            }
        }
        else
        {
            status = APIOfsObjectOpen(default_overlay_properties->url, (UBYTE *)"r", 0, &f_object_tag);


            EPGE_DBG(("OVERLAYAPP_LaunchOverlayApplication: APIOfsObjectOpen: Output: Object Tag = [%d] status = [%d]", f_object_tag, status));

            /* Store the URL in f_overlay_app_url which will be used to launch
               the application after acquiring the xml file */
            if ((f_overlay_app_url != NULL) && (strcmp((char*)f_overlay_app_url, (char*)default_overlay_properties->url) != 0))
            {
                EPGE_DBG(("OVERLAYAPP_LaunchOverlayApplication: Already an Overlay Application is notified for url =[%s] - Free the URL to store the new URL", f_overlay_app_url));
                APIFree(f_overlay_app_url);
                f_overlay_app_url = NULL;
            }

            if (f_overlay_app_url == NULL)
            {
                EPGE_DBG(("OVERLAYAPP_LaunchOverlayApplication: Store the new URL "));
                f_overlay_app_url = APIMalloc(strlen((char*)default_overlay_properties->url) + 1);
                if (f_overlay_app_url != NULL)
                {
                    EPGE_DBG(("OVERLAYAPP_LaunchOverlayApplication: URL memory allocated - Copy the new URL "));
                    memset(f_overlay_app_url, 0, strlen((char*)default_overlay_properties->url) + 1);
                    strcpy((char*)f_overlay_app_url, (char*)default_overlay_properties->url);
                }
            }
        }
        return status;
    }

/*********** Local functions ***********/

static void
    GetOverlayProperty(UBYTE* token, USHORT* prop)
    {
        ULONG number = 0;

        APPBASE_Atoi(token, &number);

        *prop = (USHORT)number & 0xffff;
    }

static STATUS
    ParseOverlayAppProperties(UBYTE* data, ULONG size,
            APPMGR_OVERLAY_PROPERTIES* overlay_prop, UBYTE** start_object)
    {
        APPMGR_RECTANGLE    sd_rect                 = {0};
        APPMGR_RECTANGLE    hd_rect                 = {0};
        STATUS              status                  = ERROR;
        UBYTE*              token                   = NULL;
        UBYTE*              str                     = APIMalloc((size_t)(size + 1));
        USHORT              current_disp_res        = 0;
        BOOLEAN             is_header_present       = FALSE;
        BOOLEAN             is_error                = FALSE;
        BOOLEAN             start_tag_count         = 0;
        ULONG 				number 					= 0;
        if (str != NULL)
        {
            /* Data obtaied as OFS object will not be null termitated string - so copy to new string */
            EPGE_DBG(("ParseOverlayAppProperties: Memory Allocated for storing Overlay Application data"));
            strncpy((char*)str, (char*)data, (size_t)size);
            str[size] = '\0';

            token = (UBYTE*)strtok((char*)str, OVERLAY_XML_TOKENS);

            while ((token != NULL) && (is_error == FALSE))
            {
                /* Extract SD Layout */
                if (strcmp((char*)token, OVERLAY_TAG_SD_LAYOUT) == 0)
                {
                    while (1)
                    {
                        token = (UBYTE*)strtok(NULL, OVERLAY_XML_TOKENS);
                        if (strcmp((char*)token, OVERLAY_TAG_X) == 0)
                        {
                            token = (UBYTE*)strtok(NULL, OVERLAY_XML_TOKENS);
                            GetOverlayProperty(token, &sd_rect.x);
                        }
                        else if (strcmp((char*)token, OVERLAY_TAG_Y) == 0)
                        {
                            token = (UBYTE*)strtok(NULL, OVERLAY_XML_TOKENS);
                            GetOverlayProperty(token, &sd_rect.y);
                        }
                        else if (strcmp((char*)token, OVERLAY_TAG_H) == 0)
                        {
                            token = (UBYTE*)strtok(NULL, OVERLAY_XML_TOKENS);
                            GetOverlayProperty(token, &sd_rect.height);
                        }
                        else if (strcmp((char*)token, OVERLAY_TAG_W) == 0)
                        {
                            token = (UBYTE*)strtok(NULL, OVERLAY_XML_TOKENS);
                            GetOverlayProperty(token, &sd_rect.width);
                        }
                        else
                        {
                            break;
                        }
                    }
                }

                /* Extract HD Layout */
                if (strcmp((char*)token, OVERLAY_TAG_HD_LAYOUT) == 0)
                {
                    while (1)
                    {
                        token = (UBYTE*)strtok(NULL, OVERLAY_XML_TOKENS);
                        if (strcmp((char*)token, OVERLAY_TAG_X) == 0)
                        {
                            token = (UBYTE*)strtok(NULL, OVERLAY_XML_TOKENS);
                            GetOverlayProperty(token, &hd_rect.x);
                        }
                        else if (strcmp((char*)token, OVERLAY_TAG_Y) == 0)
                        {
                            token = (UBYTE*)strtok(NULL, OVERLAY_XML_TOKENS);
                            GetOverlayProperty(token, &hd_rect.y);
                        }
                        else if (strcmp((char*)token, OVERLAY_TAG_H) == 0)
                        {
                            token = (UBYTE*)strtok(NULL, OVERLAY_XML_TOKENS);
                            GetOverlayProperty(token, &hd_rect.height);
                        }
                        else if (strcmp((char*)token, OVERLAY_TAG_W) == 0)
                        {
                            token = (UBYTE*)strtok(NULL, OVERLAY_XML_TOKENS);
                            GetOverlayProperty(token, &hd_rect.width);
                        }
                        else
                        {
                            break;
                        }
                    }
                }

                if (strcmp((char*)token, OVERLAY_TAG_URL) == 0)
                {
                    token = (UBYTE*)strtok(NULL, OVERLAY_XML_TOKENS);
                    *start_object = APIMalloc(strlen((char*)token) + 1);
                    if (*start_object != NULL)
                    {
                        strcpy((char*)*start_object, (char*)token);
                    }
                    else
                    {
                        is_error = TRUE;
                        break;
                    }

                    token = (UBYTE*)strtok(NULL, OVERLAY_XML_TOKENS);
                    if (strcmp((char*)token, OVERLAY_TAG_URL) != 0)
                    {
                        /* Error case - break */
                        is_error = TRUE;
                        break;
                    }
                }

                if (strcmp((char*)token, OVERLAY_TAG_APPLICATION_ID) == 0)
                {
                    token = (UBYTE*)strtok(NULL, OVERLAY_XML_TOKENS);
                    APPBASE_Atoi(token, &number);
                    overlay_prop->application_id = (ULONG)number & 0xffffffff;
                }

                if (strcmp((char*)token, OVERLAY_TAG_IS_FULL_SCREEN) == 0)
                {
                    token = (UBYTE*)strtok(NULL, OVERLAY_XML_TOKENS);
                    if (strcmp((char*)token, OVERLAY_TAG_VALUE_TRUE) == 0)
                    {
                        overlay_prop->is_full_screen  = TRUE;
                    }
                    else if (strcmp((char*)token, OVERLAY_TAG_VALUE_FALSE) == 0)
                    {
                        overlay_prop->is_full_screen = FALSE;
                    }
                    else
                    {
                        is_error = TRUE;
                        break;
                    }
                }

                if (strcmp((char*)token, OVERLAY_TAG_PROVIDER_ID) == 0)
                {
                    token = (UBYTE*)strtok(NULL, OVERLAY_XML_TOKENS);
                    APPBASE_Atoi(token, &number);
                    overlay_prop->provider_id = (ULONG)number & 0xffffffff;
                }
                if (strcmp((char*)token, OVERLAY_TAG_SERVICE_BOUND) == 0)
                {
                    token = (UBYTE*)strtok(NULL, OVERLAY_XML_TOKENS);
                    if (strcmp((char*)token, OVERLAY_TAG_VALUE_TRUE) == 0)
                    {
                        overlay_prop->is_service_bound = TRUE;
                    }
                    else if (strcmp((char*)token, OVERLAY_TAG_VALUE_FALSE) == 0)
                    {
                        overlay_prop->is_service_bound = FALSE;
                    }
                    else
                    {
                        is_error = TRUE;
                        break;
                    }
                }

                if (strcmp((char*)token, OVERLAY_TAG_OVERLAYAPP) == 0)
                {
                    start_tag_count++;
                }

                if (strcmp((char*)token, OVERLAY_TAG_HEADER_START) == 0)
                {
                    is_header_present = TRUE;
                }

                token = (UBYTE*)strtok(NULL, OVERLAY_XML_TOKENS);
            }

            EPGE_DBG(("ParseOverlayAppProperties: Overlay Application Data parsed - is_error = [%d] ", is_error));

            APIFree(str);
            str = NULL;

            if (((is_header_present == TRUE)  && (start_tag_count != (VALID_OVERLAYAPP_TAG_COUNT + 1))) ||
                ((is_header_present == FALSE) && (start_tag_count != VALID_OVERLAYAPP_TAG_COUNT)))
            {
                /* Not a valid Overlay Application XML Format */
                EPGE_ERROR_DBG(("ParseOverlayAppProperties: Error in the XML format "));
                is_error = TRUE;
            }

            if (is_error == FALSE)
            {
                /* No Error - Check the currect resolution */
                EPGE_DBG(("ParseOverlayAppProperties: Overlay Application data parsed without error"));
                APIDavinci_GetInputResolution(&current_disp_res);
                if ((current_disp_res != DR_720X576P) && (current_disp_res != DR_720X480P) &&
                    (hd_rect.height != 0) && (hd_rect.width != 0))
                {
                    /* Current Mode = HD Mode - Select the HD Layout co-ordinates from the XML */
                    EPGE_DBG(("ParseOverlayAppProperties: HD Co-ordinates are selected "));
                    overlay_prop->overlay_input_rect = hd_rect;
                }
                else
                {
                    /* Current Mode = SD Mode - Select the SD Layout co-ordinates from the XML */
                    EPGE_DBG(("ParseOverlayAppProperties: SD Co-ordinates are selected "));
                    overlay_prop->overlay_input_rect = sd_rect;
                }

                if ((overlay_prop->overlay_input_rect.height != 0) && (overlay_prop->overlay_input_rect.width != 0))
                {
                    EPGE_DBG(("ParseOverlayAppProperties: Overlay Application Properties - X = %d Y = %d W = %d H = %d ", overlay_prop->overlay_input_rect.x,
                               overlay_prop->overlay_input_rect.y, overlay_prop->overlay_input_rect.width, overlay_prop->overlay_input_rect.height));
                    status = OK;
                }
            }
        }
        return status;
    }

#ifdef FEATURE_APPLICATION_SIGNING
static STATUS
    VerifyFileData(UBYTE* url, UBYTE* data, ULONG size)
    {
        STATUS              status              = ERROR;
        BOOLEAN             hashfile_required   = FALSE;
        HASHFILE_STATUS     hashfile_status     = HASHFILE_INVALID;

        status = APPMGRGetHashfileConfiguration(&hashfile_required);
        EPGE_DBG(("VerifyFileData: APPMGRGetHashfileConfiguration: Output: hashfile_required = [%d] status = [%d] ", hashfile_required, status));
        if ((status == OK) && (hashfile_required == TRUE))
        {
            EPGE_DBG(("VerifyFileData: Hash file configuration is enabled"));
            status = APIGetHashfileStatus(&hashfile_status);
            EPGE_DBG(("VerifyFileData: APIGetHashfileStatus: Output: hashfile_status = [%d] status = [%d] ", hashfile_status, status));

            if (status == OK )
            {
                EPGE_DBG(("VerifyFileData: Check Hash file status "));
                if (hashfile_status == HASHFILE_VALID)
                {
                    EPGE_DBG(("VerifyFileData: APIValidateFile: Input: url = [%s] data = [%p] size = [%d]", url, data, size));
                    status = APIValidateFile(url, data, size);
                    EPGE_DBG(("VerifyFileData: APIValidateFile: Output: status = [%d] ", status));
                }
                else if (hashfile_status == HASHFILE_ACQUISITION_IN_PROGRESS)
                {
                    /* Unreachable Code -
                       Waiting for Hash File acquisition - This will not happen
                       in case of overlay.xml since XML is requested only after
                       acquiring the hashfile and also multiple security context is
                       not needed for XML */
                    status = HASHFILE_ACQUISITION_IN_PROGRESS;
                    EPGE_DBG(("VerifyFileData: Unreachable code!!!"));
                }
                else
                {
                    EPGE_DBG(("VerifyFileData: Error in validation of data"));
                    status = ERROR;
                }
            }
        }

        return status;
    }
#endif /* FEATURE_APPLICATION_SIGNING*/

static void
    NotifyOverlayAppTrigger(UBYTE* url, UBYTE* start_object, APPMGR_OVERLAY_PROPERTIES* overlay_prop)
    {
        UBYTE* temp = (UBYTE*)strstr((char*)url, OVERLAY_START_FILE_NAME);
        UBYTE* final_url = NULL;
        USHORT size = 0, temp_size = 0;

        /* Derive the actual start URL from the overly app url */
        if (temp != NULL)
        {
            EPGE_DBG(("NotifyOverlayAppTrigger: Overlay Application file name is present in the given URL [%s]", url));
            size = strlen((char*)url) - strlen((char*)temp) + strlen((char*)start_object) + 1;
            final_url = APIMalloc((size_t)size);
            if (final_url != NULL)
            {
                EPGE_DBG(("NotifyOverlayAppTrigger: Memory Allocated for URL to notifiy EPG"));
                memset(final_url, 0, size);
                temp_size = strlen((char*)url) - strlen((char*)temp);
                strncpy((char*)final_url, (char*)url, temp_size);
                strncpy((char*)final_url + temp_size, (char*)start_object, strlen((char*)start_object));

                overlay_prop->engine_type = APPMGR_ENGINE_TYPE_LEGACY;
                APPMGRCreateOverlayApplication(final_url,overlay_prop);

                APIFree(url);
                url = NULL;
            }
        }
    }

