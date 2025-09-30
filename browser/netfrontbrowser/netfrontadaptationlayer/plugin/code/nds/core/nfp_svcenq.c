/*****************************************************************************
*  Copyright (c) 2001  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NetFront Browser
*  Task/Module Name    :  ServiceEnquiry plugin
*  File Name           :  Nfp_svcenq.c
*  Author              :  Praveen KP
*  Originated          :
*
*  Description         :  provides an interface for HTML application to query
*                      :  service related information from CORE.
*
*
******************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "hditype.h"
#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"
#include "apievent.h"
#include "apitype.h"
#include "apigfx.h"
#include "apirtc.h"
#include "apigui.h"
#include "api_dvci.h"
#include "davinciapi.h"
#include "apiofs.h"
#include "nfengine_intf.h"
#include "nfengine_inc.h"

#include "nfplugin.h"

#include "netappdef.h"
#include "netfunctdec.h"
#include "nfwavepeer.h"
#include "netfrontdebug.h"
#include "netfrontpanel.h"
#include "nfutil.h"

#ifdef NF_DEBUG
   #define NF_DBG(x) NF_PLUGIN_DBG(x)
#else
   #define NF_DBG(x)
#endif /* NF_DEBUG */

#define SERVICE_ENQUIRY_PLUGIN_VERSION (1)
#define SERVICE_ENQUIRY_MAX_NAME_BUFFER (255)
#define BOOLEAN_CHECK(string) (slim_strcmp((slim_char*)string, (slim_char*)"true")? 0 : 1)

typedef enum _SVC_ENQ_PLUGIN_METH
{
    /* 00 */ SVC_ENQ_PLUGIN_METH_GET_CURRENT_SVC_INFO,
    /* 01 */ SVC_ENQ_PLUGIN_METH_GET_SVC_STATUS,
    /* 02 */ SVC_ENQ_PLUGIN_METH_MAX

}SVC_ENQ_PLUGIN_METH;

typedef enum _SVC_ENQ_PLUGIN_EVENT_METH
{
    /* 00 */ SVC_ENQ_PLUGIN_METH_GET_EVENT_INFO,
    /* 01 */ SVC_ENQ_PLUGIN_EVENT_METH_MAX

}SVC_ENQ_PLUGIN_EVENT_METH;

typedef enum _NF_SPROP
{
    /* 00 */ NF_SPROP_SRVC_TYPE_NDS_ALL_TYPES,
    /* 01 */ NF_SPROP_SRVC_TYPE_DIGITAL_TV,
    /* 02 */ NF_SPROP_SRVC_TYPE_DIGITAL_RADIO,
    /* 03 */ NF_SPROP_SRVC_TYPE_TELETEXT,
    /* 04 */ NF_SPROP_SRVC_TYPE_NVOD_REFERENCE,
    /* 05 */ NF_SPROP_SRVC_TYPE_NVOD_TIME_SHIFT,
    /* 06 */ NF_SPROP_SRVC_TYPE_MOSAIC,
    /* 07 */ NF_SPROP_SRVC_TYPE_PAL_CODED,
    /* 08 */ NF_SPROP_SRVC_TYPE_SECAM_CODED,
    /* 09 */ NF_SPROP_SRVC_TYPE_D_D2_MAC_CODED,
    /* 10 */ NF_SPROP_SRVC_TYPE_FM_RADIO,
    /* 11 */ NF_SPROP_SRVC_TYPE_NTSC_CODED,
    /* 12 */ NF_SPROP_SRVC_TYPE_DATA_BROADCAST,
    /* 13 */ NF_SPROP_SRVC_TYPE_PURE_INTERACTIVE,
    /* 14 */ NF_SPROP_CT_VIDEO,
    /* 15 */ NF_SPROP_CT_AUDIO,
    /* 16 */ NF_SPROP_CT_DATA,
    /* 17 */ NF_SPROP_CT_SUBTITLES,
    /* 18 */ NF_SPROP_CT_TELETEXT,
    /* 19 */ NF_SPROP_CT_DSMCC,
    /* 20 */ NF_SPROP_MAX
}NF_SPROP;

typedef enum _NF_IPROP
{
    /* 00 */ NF_IPROP_NAME,
    /* 01 */ NF_IPROP_PROVIDER,
    /* 02 */ NF_IPROP_SERVICETYPE,
    /* 03 */ NF_IPROP_EITPFFLAG,
    /* 04 */ NF_IPROP_EITSCFLAG,
    /* 05 */ NF_IPROP_FREECAMODE,
    /* 06 */ NF_IPROP_URL,
    /* 07 */ NF_IPROP_PSEUDOCHANNEL,
    /* 08 */ NF_IPROP_MAX
}NF_IPROP;

typedef enum _NF_EVENT_PROP
{
    /* 00 */ NF_EVENT_START_TIME,
    /* 01 */ NF_EVENT_DURATION,
    /* 02 */ NF_EVENT_ID,
    /* 03 */ NF_EVENT_GENRE,
    /* 04 */ NF_EVENT_CONTENT,
    /* 05 */ NF_EVENT_RATING,
    /* 06 */ NF_EVENT_NAME,
    /* 07 */ NF_EVENT_PROP_MAX
}NF_EVENT_PROP;

/* Plugin class functions */
static slim_bool ServiceEnquiry_InitializeClass(TNSPlugin *self, slim_pix in_class_pix,
    TNSPlugin_Class *in_class);

static void ServiceEnquiry_FinalizeClass(TNSPlugin *self, slim_pix in_class_pix,
    TNSPlugin_Class *in_class);

static NPError ServiceEnquiry_New(NPMIMEType pluginType, NPP instance, uint16 mode,
    int16 argc, char* argn[],char* argv[], NPSavedData* saved);

static NPError ServiceEnquiry_Destroy(NPP instance, NPSavedData** save);

static NPError ServiceEnquiry_SetWindow(NPP instance, NPWindow* window);

static int16 ServiceEnquiry_HandleEvent(NPP instance, void* event);

/* Service Enquiry functions */
static slim_int ServiceInformation_getEventInformation(NPP instance,
    TNDCObjectInfo *in_obj,TNDCMethodInfo *in_info, slim_int in_argc,
    slim_char **in_argv, TNDCValue *out_value);

static slim_int ServiceEnquiry_getCurrentServiceInformation(NPP instance,
    TNDCObjectInfo *in_obj,TNDCMethodInfo *in_info, slim_int in_argc,
    slim_char **in_argv, TNDCValue *out_value);

static slim_int ServiceEnquiry_getServiceStatus(NPP instance,TNDCObjectInfo *in_obj,
    TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_value);

static slim_int ServiceEnquiry_GetStaticProperty(NPP instance, TNDCObjectInfo *in_obj,
    TNDCPropInfo *in_info, TNDCValue *out_value);

static slim_int SetupFromCurrentService(SERVICE_REF *srv_ref);

static slim_int CreateEventObject(NPP instance, TNDCValue *out_value);

static NPError ServiceEnquiry_GetValue(NPP instance, NPPVariable variable,
    void *ret_value);

static slim_int Service_GetProperty(NPP instance, TNDCObjectInfo *in_obj,
    TNDCPropInfo *in_info, TNDCValue *out_value);

static slim_int ServiceEvent_GetProperty(NPP instance, TNDCObjectInfo *in_obj,
    TNDCPropInfo *in_info, TNDCValue *out_value);

static GENRE_SCH_GRID_EVENT    f_grid_event = {0};
static SERVICE_REF f_service_reference = {0};
static UBYTE f_utf8_string_buffer[ SERVICE_ENQUIRY_MAX_NAME_BUFFER + 1 ];

static NF_PLUGIN_METH_FORMAT f_svc_enq_plugin_methods[] =
{
    {(const BYTE *)"getCurrentServiceInformation",  SVC_ENQ_PLUGIN_METH_GET_CURRENT_SVC_INFO,   ServiceEnquiry_getCurrentServiceInformation,    0},
    {(const BYTE *)"getServiceStatus",              SVC_ENQ_PLUGIN_METH_GET_SVC_STATUS,         ServiceEnquiry_getServiceStatus,                0}
};

static NF_PLUGIN_METH_FORMAT f_svc_enq_plugin_event_methods[] =
{
    {(const BYTE *)"getEventInformation", SVC_ENQ_PLUGIN_METH_GET_EVENT_INFO, ServiceInformation_getEventInformation, 1}
};

static NF_PLUGIN_PROP_FORMAT f_service_prop[] =
{
    {(const BYTE*)"SRVC_TYPE_NDS_ALL_TYPES",        NF_SPROP_SRVC_TYPE_NDS_ALL_TYPES,       ServiceEnquiry_GetStaticProperty, NFPLUGIN_DummySetterProperty},
    {(const BYTE*)"SRVC_TYPE_DIGITAL_TV",           NF_SPROP_SRVC_TYPE_DIGITAL_TV,          ServiceEnquiry_GetStaticProperty, NFPLUGIN_DummySetterProperty},
    {(const BYTE*)"SRVC_TYPE_DIGITAL_RADIO",        NF_SPROP_SRVC_TYPE_DIGITAL_RADIO,       ServiceEnquiry_GetStaticProperty, NFPLUGIN_DummySetterProperty},
    {(const BYTE*)"SRVC_TYPE_TELETEXT",             NF_SPROP_SRVC_TYPE_TELETEXT,            ServiceEnquiry_GetStaticProperty, NFPLUGIN_DummySetterProperty},
    {(const BYTE*)"SRVC_TYPE_NVOD_REFERENCE",       NF_SPROP_SRVC_TYPE_NVOD_REFERENCE,      ServiceEnquiry_GetStaticProperty, NFPLUGIN_DummySetterProperty},
    {(const BYTE*)"SRVC_TYPE_NVOD_TIME_SHIFT",      NF_SPROP_SRVC_TYPE_NVOD_TIME_SHIFT,     ServiceEnquiry_GetStaticProperty, NFPLUGIN_DummySetterProperty},
    {(const BYTE*)"SRVC_TYPE_MOSAIC",               NF_SPROP_SRVC_TYPE_MOSAIC,              ServiceEnquiry_GetStaticProperty, NFPLUGIN_DummySetterProperty},
    {(const BYTE*)"SRVC_TYPE_PAL_CODED",            NF_SPROP_SRVC_TYPE_PAL_CODED,           ServiceEnquiry_GetStaticProperty, NFPLUGIN_DummySetterProperty},
    {(const BYTE*)"SRVC_TYPE_SECAM_CODED",          NF_SPROP_SRVC_TYPE_SECAM_CODED,         ServiceEnquiry_GetStaticProperty, NFPLUGIN_DummySetterProperty},
    {(const BYTE*)"SRVC_TYPE_D_D2_MAC_CODED",       NF_SPROP_SRVC_TYPE_D_D2_MAC_CODED,      ServiceEnquiry_GetStaticProperty, NFPLUGIN_DummySetterProperty},
    {(const BYTE*)"SRVC_TYPE_FM_RADIO",             NF_SPROP_SRVC_TYPE_FM_RADIO,            ServiceEnquiry_GetStaticProperty, NFPLUGIN_DummySetterProperty},
    {(const BYTE*)"SRVC_TYPE_NTSC_CODED",           NF_SPROP_SRVC_TYPE_NTSC_CODED,          ServiceEnquiry_GetStaticProperty, NFPLUGIN_DummySetterProperty},
    {(const BYTE*)"SRVC_TYPE_DATA_BROADCAST",       NF_SPROP_SRVC_TYPE_DATA_BROADCAST,      ServiceEnquiry_GetStaticProperty, NFPLUGIN_DummySetterProperty},
    {(const BYTE*)"SRVC_TYPE_PURE_INTERACTIVE",     NF_SPROP_SRVC_TYPE_PURE_INTERACTIVE,    ServiceEnquiry_GetStaticProperty, NFPLUGIN_DummySetterProperty},
    {(const BYTE*)"CT_VIDEO",                       NF_SPROP_CT_VIDEO,                      ServiceEnquiry_GetStaticProperty, NFPLUGIN_DummySetterProperty},
    {(const BYTE*)"CT_AUDIO",                       NF_SPROP_CT_AUDIO,                      ServiceEnquiry_GetStaticProperty, NFPLUGIN_DummySetterProperty},
    {(const BYTE*)"CT_DATA",                        NF_SPROP_CT_DATA,                       ServiceEnquiry_GetStaticProperty, NFPLUGIN_DummySetterProperty},
    {(const BYTE*)"CT_SUBTITLES",                   NF_SPROP_CT_SUBTITLES,                  ServiceEnquiry_GetStaticProperty, NFPLUGIN_DummySetterProperty},
    {(const BYTE*)"CT_TELETEXT",                    NF_SPROP_CT_TELETEXT,                   ServiceEnquiry_GetStaticProperty, NFPLUGIN_DummySetterProperty},
    {(const BYTE*)"CT_DSMCC",                       NF_SPROP_CT_DSMCC,                      ServiceEnquiry_GetStaticProperty, NFPLUGIN_DummySetterProperty}
};

static NF_PLUGIN_PROP_FORMAT f_service_info_prop[] =
    {
    {(const BYTE*)"serviceName",        NF_IPROP_NAME,              Service_GetProperty, NFPLUGIN_DummySetterProperty},
    {(const BYTE*)"provider",           NF_IPROP_PROVIDER,          Service_GetProperty, NFPLUGIN_DummySetterProperty},
    {(const BYTE*)"type",               NF_IPROP_SERVICETYPE,       Service_GetProperty, NFPLUGIN_DummySetterProperty},
    {(const BYTE*)"eitPfFlag",          NF_IPROP_EITPFFLAG,         Service_GetProperty, NFPLUGIN_DummySetterProperty},
    {(const BYTE*)"eitSchFlag",         NF_IPROP_EITSCFLAG,         Service_GetProperty, NFPLUGIN_DummySetterProperty},
    {(const BYTE*)"freeCAMode",         NF_IPROP_FREECAMODE,        Service_GetProperty, NFPLUGIN_DummySetterProperty},
    {(const BYTE*)"url",                NF_IPROP_URL,               Service_GetProperty, NFPLUGIN_DummySetterProperty},
    {(const BYTE*)"pseudoChannel",      NF_IPROP_PSEUDOCHANNEL,     Service_GetProperty, NFPLUGIN_DummySetterProperty}
};

static NF_PLUGIN_PROP_FORMAT f_event_info_prop[] =
                {
    {(const BYTE*)"startTime",  NF_EVENT_START_TIME,    ServiceEvent_GetProperty, NFPLUGIN_DummySetterProperty},
    {(const BYTE*)"duration",   NF_EVENT_DURATION,      ServiceEvent_GetProperty, NFPLUGIN_DummySetterProperty},
    {(const BYTE*)"id",         NF_EVENT_ID,            ServiceEvent_GetProperty, NFPLUGIN_DummySetterProperty},
    {(const BYTE*)"genre",      NF_EVENT_GENRE,         ServiceEvent_GetProperty, NFPLUGIN_DummySetterProperty},
    {(const BYTE*)"content",    NF_EVENT_CONTENT,       ServiceEvent_GetProperty, NFPLUGIN_DummySetterProperty},
    {(const BYTE*)"rating",     NF_EVENT_RATING,        ServiceEvent_GetProperty, NFPLUGIN_DummySetterProperty},
    {(const BYTE*)"name",       NF_EVENT_NAME,          ServiceEvent_GetProperty, NFPLUGIN_DummySetterProperty}
};

slim_bool NDS_NF_RegisterServiceEnquiry(TNSPlugin *self)
{
    slim_bool ret = slim_false;
    TNSPlugin_Class plugin_class;

    NF_ENTRY_DBG(("NDS_NF_RegisterServiceEnquiry"));

    slim_memset(&plugin_class, 0, sizeof(TNSPlugin_Class));

    if(self != slim_nil)
    {
        plugin_class.fSize = sizeof(TNSPlugin_Class);
        plugin_class.fFlag = 0;
        plugin_class.fName = String_NewCS(SLIM_T(PLUGIN_NAME_SVCENQUIRY));

        plugin_class.fDescription  = String_NewCS(SLIM_T("ServiceEnquiry"));
        plugin_class.fMIMEType     = String_NewCS(SLIM_T(PLUGIN_MIMETYPE_SVCENQUIRY));
        plugin_class.fSuffixes     = String_NewCS(SLIM_T(PLUGIN_SUFFIX_SVCENQUIRY));
        plugin_class.fFileOpenName = String_NewCS(SLIM_T(PLUGIN_FILEOPENNAME_SVCENQUIRY));

        plugin_class.fClassInitProc    = ServiceEnquiry_InitializeClass;
        plugin_class.fClassFinProc     = ServiceEnquiry_FinalizeClass;
        plugin_class.fNPPFuncs.size    = sizeof(NPPluginFuncs);
        plugin_class.fNPPFuncs.version = SERVICE_ENQUIRY_PLUGIN_VERSION;

        plugin_class.fNPPFuncs.newp      = ServiceEnquiry_New;
        plugin_class.fNPPFuncs.destroy   = ServiceEnquiry_Destroy;
        plugin_class.fNPPFuncs.setwindow = ServiceEnquiry_SetWindow;
        plugin_class.fNPPFuncs.newstream = slim_nil;

        plugin_class.fNPPFuncs.destroystream = slim_nil;
        plugin_class.fNPPFuncs.asfile        = slim_nil;
        plugin_class.fNPPFuncs.writeready    = slim_nil;

        plugin_class.fNPPFuncs.write    = slim_nil;
        plugin_class.fNPPFuncs.event    = ServiceEnquiry_HandleEvent;
        plugin_class.fNPPFuncs.getvalue = ServiceEnquiry_GetValue;

        if (plugin_class.fName && plugin_class.fDescription && plugin_class.fMIMEType
            && plugin_class.fSuffixes && plugin_class.fFileOpenName)
        {
            if (TNSPlugin_RegisterClass(self, &plugin_class))
            {
                ret = slim_true;
            }
        }
        else
        {
            NF_ERROR_DBG(("NDS_NF_RegisterServiceEnquiry: Invalid plugin_class"));
        }
    }
    else
    {
        NF_ERROR_DBG(("NDS_NF_RegisterServiceEnquiry: self is NULL"));
    }

    NF_DBG(("NDS_NF_RegisterServiceEnquiry: ret[%d]", ret));

    NF_EXIT_DBG(("NDS_NF_RegisterServiceEnquiry "));

    return ret;
}

/*******************************************************************************
                            Plugin class functions
*******************************************************************************/
static slim_bool ServiceEnquiry_InitializeClass(TNSPlugin *self, slim_pix in_class_pix,
    TNSPlugin_Class *in_class)
{
    NF_ENTRY_DBG(("ServiceEnquiry_InitializeClass"));
    NF_EXIT_DBG(("ServiceEnquiry_InitializeClass"));
    return slim_true;
}

static void ServiceEnquiry_FinalizeClass(TNSPlugin *self, slim_pix in_class_pix,
    TNSPlugin_Class *in_class)
{
    NF_ENTRY_DBG(("ServiceEnquiry_FinalizeClass"));
    NF_EXIT_DBG(("ServiceEnquiry_FinalizeClass"));
}

static NPError ServiceEnquiry_New(NPMIMEType pluginType, NPP instance, uint16 mode,
    int16 argc, char* argn[],char* argv[], NPSavedData* saved)
{
    NF_ENTRY_DBG(("ServiceEnquiry_New"));
    NF_EXIT_DBG(("ServiceEnquiry_New"));
    return NPERR_NO_ERROR;
}

static NPError ServiceEnquiry_Destroy(NPP instance, NPSavedData** save)
{
    NF_ENTRY_DBG(("ServiceEnquiry_Destroy"));
    NF_EXIT_DBG(("ServiceEnquiry_Destroy"));
    return NPERR_NO_ERROR;
}

static NPError ServiceEnquiry_SetWindow(NPP instance, NPWindow* window)
{
    NF_ENTRY_DBG(("ServiceEnquiry_SetWindow"));
    NF_EXIT_DBG(("ServiceEnquiry_SetWindow"));
    return slim_true;
}

static int16 ServiceEnquiry_HandleEvent(NPP instance, void* event)
{
    NF_ENTRY_DBG(("ServiceEnquiry_HandleEvent"));
    NF_EXIT_DBG(("ServiceEnquiry_HandleEvent"));
    return slim_true;
}

/*******************************************************************************
                            Service Enquiry functions
*******************************************************************************/
static slim_int ServiceInformation_getEventInformation(NPP instance,
    TNDCObjectInfo *in_obj,TNDCMethodInfo *in_info, slim_int in_argc,
    slim_char **in_argv, TNDCValue *out_value)
{
    slim_int ret = SLIM_E_GENERIC;
    STATUS   status = ERROR;
    slim_bool next = 0;
    NDS_TIME nds_date_time = {0};
    static UBYTE  event_name[SERVICE_ENQUIRY_MAX_NAME_BUFFER + 1];
    ULONG ansi_time =   0;
    SERVICE_REF *serv_ref = NULL;

    NF_ENTRY_DBG(("ServiceInformation_getEventInformation"));

    if ((in_obj != NULL) && (*in_argv != NULL) && (out_value != NULL))
    {
        serv_ref = (SERVICE_REF *)(in_obj->fUserData);
        if (in_argc == 1)
        {
            next = BOOLEAN_CHECK(in_argv[0]);
            status = APIGetUtcNdsCurrentTime(&nds_date_time);

            NF_DBG(("ServiceInformation_getEventInformation:APIGetUtcNdsCurrentTime:status[%d] mutc[%d] mjd[%d]",
            status, nds_date_time.mutc, nds_date_time.mjd));
            if (status == OK)
            {
                slim_memset(&f_grid_event, 0, sizeof(GENRE_SCH_GRID_EVENT));
                f_grid_event.event_start_day  = nds_date_time.mjd;
                f_grid_event.event_start_time = nds_date_time.mutc;
                f_grid_event.event_name       = event_name;
                f_grid_event.event_id         = 0;

                status = APPMGRGenreSchEventEnq(serv_ref, next, APPMGR_MAX_EVENT_NAME_LEN, &f_grid_event);

                if (status == OK)
                {
                    NF_DBG(("ServiceInformation_getEventInformation:APPMGRGenreSchEventEnq \
                    start_time[%d] duration[%d] id[%d] genre[%d] content[%d] rating[%d] name[%s]",
                    f_grid_event.event_start_time, f_grid_event.event_duration, f_grid_event.event_id,
                    f_grid_event.event_genre, f_grid_event.event_content,f_grid_event.event_rating,
                    f_grid_event.event_name));

                    nds_date_time.mutc = f_grid_event.event_start_time;

                    /* APPMGRGenreSchEventEnq() returns the time with adding local offset. No need to add explicitly here*/

                    status |= APINdsTimeToAnsiTimeType( &nds_date_time, &ansi_time);

                    if(status == OK)
                    {
                        f_grid_event.event_start_time = ansi_time;
                        ret = CreateEventObject(instance, out_value);
                    }
                    else
                    {
                        NF_ERROR_DBG(("ServiceInformation_getEventInformation: status[%d]", status));
                    }
                }
                else
                {
                    NF_ERROR_DBG(("ServiceInformation_getEventInformation: APPMGRGenreSchEventEnq status[%d]", status));
                }
            }
            else
            {
                NF_ERROR_DBG(("ServiceInformation_getEventInformation: APIGetUtcNdsCurrentTime Failed"));
            }
        }
        else
        {
            NF_ERROR_DBG(("ServiceInformation_getEventInformation: called with invalid argument"));
        }

        if (ret != SLIM_E_OK)
        {
            out_value->uUndefined.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
        }
    }
    else
    {
        NF_ERROR_DBG(("ServiceInformation_getEventInformation: Invalid arguments"));
    }

    NF_DBG(("ServiceInformation_getEventInformation: ret value[%d]", ret));
    NF_EXIT_DBG(("ServiceInformation_getEventInformation"));
    return SLIM_E_OK;
}

static slim_int ServiceEnquiry_getCurrentServiceInformation(NPP instance,
    TNDCObjectInfo *in_obj,TNDCMethodInfo *in_info, slim_int in_argc,
    slim_char **in_argv, TNDCValue *out_value)
{
    slim_int    ret         = SLIM_E_INVAL;
    NPError     nfp_error   = NPERR_GENERIC_ERROR;

    if(NULL != out_value)
    {
        ret = SetupFromCurrentService(&f_service_reference);

        NF_DBG(("ServiceEnquiry_getCurrentServiceInformation: SetupFromCurrentService - ret[%d]", ret));

        if(SLIM_E_OK == ret)
        {
            NF_DBG(("ServiceEnquiry_getCurrentServiceInformation: service_id[%d] transport_stream_id[%d] network_id[%d]",
                f_service_reference.service_id, f_service_reference.transport_stream_id,
                f_service_reference.original_network_id ));

            nfp_error = NFPLUGIN_NewNdcObject(instance, f_service_info_prop, NF_IPROP_MAX,
                f_svc_enq_plugin_event_methods, SVC_ENQ_PLUGIN_EVENT_METH_MAX,
                (slim_opaque)&f_service_reference, NFPLUGIN_NDCDeleteCallback, out_value);
        }

        if( NPERR_NO_ERROR != nfp_error)
        {
            out_value->uUndefined.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
        }
    }
    else
    {
        NF_ERROR_DBG(("ServiceEnquiry_getCurrentServiceInformation: Invalid arguments"));
    }

    return SLIM_E_OK;
}

static slim_int ServiceEnquiry_getServiceStatus(NPP instance,TNDCObjectInfo *in_obj,
    TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_value)
{
    STATUS status = ERROR;
    TAG     xconnection;
    SERVICE_STATUS service_status = SS_SERVICE_UNAVAILABLE;
    SERVICE_REF serv_ref = {0};

    if(NULL != out_value)
    {
        out_value->uInt.fType= SLIM_NDC_VALUE_TYPE_INT;/* default to ERROR */
        out_value->uInt.fInt = -1;

        APPMGRGetCurrentXConnection (&xconnection);
        status = APPMGRServiceCurrentServiceStatus(&serv_ref, &service_status, xconnection);

        NF_DBG(("ServiceEnquiry_getServiceStatus: APPMGRServiceCurrentServiceStatus - status[%d]", status));

        if (status == OK)
        {
            switch(service_status)
            {
                case SS_SERVICE_RUNNING:
                    out_value->uInt.fInt = 0;  /* OK */
                    break;
                case SS_STARTUP:
                case SS_AWAITING_SIGNAL_LOCK:
                case SS_AWAITING_SERVICE_INFORMATION:
                    out_value->uInt.fInt = 1;  /* WAITING */
                    break;
                case SS_NO_SIGNAL_LOCK:
                case SS_NO_SERVICE_SELECTED:
                case SS_SERVICE_UNAVAILABLE:
                    /* Use default value of ERROR */
                    break;
                default:
                        NF_ERROR_DBG(("ServiceEnquiry_getServiceStatus::Unknown service status property"));
                    /* Use default value of ERROR */
                    break;
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("ServiceEnquiry_getServiceStatus: invalid arguments"));
    }

    return SLIM_E_OK;
}

static slim_int ServiceEnquiry_GetStaticProperty(NPP instance, TNDCObjectInfo *in_obj,
    TNDCPropInfo *in_info, TNDCValue *out_value)
{
    slim_int ret = SLIM_E_OK;
    slim_int nf_sprop;

    NF_ENTRY_DBG(("ServiceEnquiry_GetStaticProperty"));

    if((slim_nil != in_info) && (slim_nil != out_value))
    {
        nf_sprop   = (slim_int)in_info->fUserData;

        out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;

        switch(nf_sprop)
        {
            case NF_SPROP_SRVC_TYPE_NDS_ALL_TYPES:
                out_value->uInt.fInt = SRVC_TYPE_NDS_ALL_TYPES;
                break;

            case NF_SPROP_SRVC_TYPE_DIGITAL_TV:
                out_value->uInt.fInt = SRVC_TYPE_DIGITAL_TV;
                break;

            case NF_SPROP_SRVC_TYPE_DIGITAL_RADIO:
                out_value->uInt.fInt = SRVC_TYPE_DIGITAL_RADIO;
                break;

            case NF_SPROP_SRVC_TYPE_TELETEXT:
                out_value->uInt.fInt = SRVC_TYPE_TELETEXT;
                break;

            case NF_SPROP_SRVC_TYPE_NVOD_REFERENCE:
                out_value->uInt.fInt = SRVC_TYPE_NVOD_REFERENCE;
                break;


            case NF_SPROP_SRVC_TYPE_NVOD_TIME_SHIFT:
                out_value->uInt.fInt = SRVC_TYPE_NVOD_TIME_SHIFT;
                break;

            case NF_SPROP_SRVC_TYPE_MOSAIC:
                out_value->uInt.fInt = SRVC_TYPE_MOSAIC;
                break;

            case NF_SPROP_SRVC_TYPE_PAL_CODED:
                out_value->uInt.fInt = SRVC_TYPE_PAL_CODED;
                break;

            case NF_SPROP_SRVC_TYPE_SECAM_CODED:
                out_value->uInt.fInt = SRVC_TYPE_SECAM_CODED;
                break;

            case NF_SPROP_SRVC_TYPE_D_D2_MAC_CODED:
                out_value->uInt.fInt = SRVC_TYPE_D_D2_MAC_CODED;
                break;

            case NF_SPROP_SRVC_TYPE_FM_RADIO:
                out_value->uInt.fInt = SRVC_TYPE_FM_RADIO;
                break;

            case NF_SPROP_SRVC_TYPE_NTSC_CODED:
                out_value->uInt.fInt = SRVC_TYPE_NTSC_CODED;
                break;

            case NF_SPROP_SRVC_TYPE_DATA_BROADCAST:
                out_value->uInt.fInt = SRVC_TYPE_DATA_BROADCAST;
                break;

            case NF_SPROP_SRVC_TYPE_PURE_INTERACTIVE:
                out_value->uInt.fInt = SRVC_TYPE_PURE_INTERACTIVE;
                break;

            case NF_SPROP_CT_VIDEO:
                out_value->uInt.fInt = CT_VIDEO;
                break;

            case NF_SPROP_CT_AUDIO:
                out_value->uInt.fInt = CT_AUDIO;
                break;

            case NF_SPROP_CT_DATA:
                out_value->uInt.fInt = CT_DATA;
                break;

            case NF_SPROP_CT_SUBTITLES:
                out_value->uInt.fInt = CT_SUBTITLES;
                break;

            case NF_SPROP_CT_TELETEXT:
                out_value->uInt.fInt = CT_TELETEXT;
                break;

            case NF_SPROP_CT_DSMCC:
                out_value->uInt.fInt = CT_DSMCC;
                break;

            default:
                NF_ERROR_DBG(("ServiceEnquiry_GetStaticProperty::Unknown service property"));
                out_value->uInt.fInt = -1;
                break;
        }
    }
    else
    {
        NF_ERROR_DBG(("ServiceEnquiry_GetStaticProperty: invalid arguments"));
    }

    NF_EXIT_DBG(("ServiceEnquiry_GetStaticProperty"));
    return ret;
}

static slim_int SetupFromCurrentService(SERVICE_REF *srv_ref)
{
    SERVICE_STATUS  srv_status;
    TAG             xconn;
    SERVICE_REF     serv_ref    = {0};
    STATUS          status      = ERROR;
    slim_int        ret         = SLIM_E_INVAL;

    APPMGRGetCurrentXConnection (&xconn);
    status = APPMGRServiceCurrentServiceStatus(&serv_ref, &srv_status, xconn);

    NF_DBG(("SetupFromCurrentService: service_id[%d] transport_stream_id[%d] network_id[%d]",
        serv_ref.service_id, serv_ref.transport_stream_id, serv_ref.original_network_id));

    if(status == OK)
    {
        slim_memcpy((void *)srv_ref, (void *)&serv_ref, sizeof(SERVICE_REF));
        ret = SLIM_E_OK;
    }

    return ret;
}

static slim_int CreateEventObject(NPP instance, TNDCValue *out_value)
{
    NPError nfp_error = NPERR_GENERIC_ERROR;

    nfp_error = NFPLUGIN_NewNdcObject(instance, f_event_info_prop,
        NF_EVENT_PROP_MAX, NULL, 0,(slim_opaque)&f_grid_event,
        NFPLUGIN_NDCDeleteCallback, out_value);

    NF_DBG(("CreateEventObject: NFPLUGIN_NewNdcObject - nfp_error[%d]", nfp_error));

    return nfp_error;
}

static NPError ServiceEnquiry_GetValue(NPP instance, NPPVariable variable,
    void *ret_value)
{
    NPError nfp_error = NPERR_GENERIC_ERROR;

    NF_ENTRY_DBG(("ServiceEnquiry_GetValue"));

    if (NPPVpluginNF3DirectConnect == variable)
    {
        nfp_error = NFPLUGIN_RegisterNdcObject(instance, f_service_prop, NF_SPROP_MAX,
            f_svc_enq_plugin_methods, SVC_ENQ_PLUGIN_METH_MAX,
            (slim_opaque)SLIM_T("service enq userdata"), NFPLUGIN_NDCDeleteCallback);
    }
    else
    {
        NF_ERROR_DBG(("ServiceEnquiry_GetValue: variable is invalid"));
    }

    NF_DBG(("ServiceEnquiry_GetValue: nfp_error[%d]", nfp_error));
    NF_EXIT_DBG(("ServiceEnquiry_GetValue "));

    return nfp_error;
}

static slim_int Service_GetProperty(NPP instance, TNDCObjectInfo *in_obj,
    TNDCPropInfo *in_info, TNDCValue *out_value)
{
    slim_int ret = SLIM_E_OK;
    STATUS status = ERROR;
    UBYTE name[SERVICE_ENQUIRY_MAX_NAME_BUFFER + 1];
    UBYTE service_type = 0;
    SERV_INFO   service_info = {0};
    USHORT pseudo_ch_no = 0;
    SERVICE_REF *serv_ref = NULL;
    slim_int nf_iprop = 0;

    NF_ENTRY_DBG(("Service_GetProperty"));

    if ((in_info != NULL) && (in_obj != NULL) && (out_value != NULL))
    {
        nf_iprop = (slim_int)in_info->fUserData;
        serv_ref = (SERVICE_REF *)(in_obj->fUserData);

        switch (nf_iprop)
        {
            case NF_IPROP_NAME:
                out_value->uString.fType = SLIM_NDC_VALUE_TYPE_STRING;
                status = APICommenceServiceEnquiry();
                if ( status == OK )
                {
                    status = APPMGREnquiryGetServiceName(serv_ref, name, SERVICE_ENQUIRY_MAX_NAME_BUFFER );
                    APIFinishServiceEnquiry();
                }
                if (status != OK)
                {
                    slim_strcpy( (slim_char*)name,(slim_char*)"undefined");
                }
                NFUTIL_ConvertDvbToUTF8(name, f_utf8_string_buffer, (SERVICE_ENQUIRY_MAX_NAME_BUFFER + 1));
                out_value->uString.fString = String_NewCS(SLIM_T(f_utf8_string_buffer));
                NF_DBG(("Service_GetProperty : service name[%s]", (char*)name));
                break;

            case NF_IPROP_PROVIDER:
                out_value->uString.fType = SLIM_NDC_VALUE_TYPE_STRING;
                status = APICommenceServiceEnquiry();
                if ( status == OK )
                {
                    status = APPMGREnquiryGetServiceProvider(serv_ref, name, SERVICE_ENQUIRY_MAX_NAME_BUFFER );
                    APIFinishServiceEnquiry();
                }
                if (status != OK)
                {
                    slim_strcpy( (slim_char*)name,(slim_char*)"undefined");
                }
                NFUTIL_ConvertDvbToUTF8(name, f_utf8_string_buffer, (SERVICE_ENQUIRY_MAX_NAME_BUFFER + 1));
                out_value->uString.fString = String_NewCS(SLIM_T(f_utf8_string_buffer));
                NF_DBG(("Service_GetProperty : service provider name[%s]", (char*)name));
                break;

            case NF_IPROP_SERVICETYPE:
                out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
                out_value->uInt.fInt = service_type;
                status = APICommenceServiceEnquiry();
                if ( status == OK )
                {
                    status = APPMGREnquiryGetServiceType(serv_ref, &service_type );
                    if ( status == OK )
                    {
                        out_value->uInt.fInt = service_type;
                    }
                    APIFinishServiceEnquiry();
                }
                NF_DBG(("Service_GetProperty : service type[%d]", service_type));
                break;

            case NF_IPROP_EITPFFLAG:
            case NF_IPROP_EITSCFLAG:
            case NF_IPROP_FREECAMODE:
                out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
                status = APPMGREnquiryGetServiceInfo(serv_ref, &service_info );
                if ( status == OK)
                {
                    switch(nf_iprop)
                    {
                        case NF_IPROP_EITPFFLAG:
                            out_value->uInt.fInt = service_info.eitpf_flag;
                            NF_DBG(("Service_GetProperty : EITPF flag[%d]", service_info.eitpf_flag));
                            break;
                        case NF_IPROP_EITSCFLAG:
                            out_value->uInt.fInt = service_info.eitsc_flag;
                            NF_DBG(("Service_GetProperty : EITSCH flag[%d]", service_info.eitsc_flag));
                            break;
                        case NF_IPROP_FREECAMODE:
                            out_value->uInt.fInt = service_info.free_ca_mode;
                            NF_DBG(("Service_GetProperty : free CA mode[%d]", service_info.free_ca_mode));
                            break;
                        default:
                            NF_ERROR_DBG(("Service_GetProperty::Unknown service info property"));
                            out_value->uInt.fInt = -1;
                            break;
                    }
                }
                else
                {
                    out_value->uInt.fInt = -1;
                }
                break;
            case NF_IPROP_URL:
                out_value->uString.fType = SLIM_NDC_VALUE_TYPE_STRING;

                sprintf( (char *)name, "dvb://%X.%X.%X",
                                serv_ref->original_network_id,
                                serv_ref->transport_stream_id,
                                serv_ref->service_id );

                /*
                slim_sprintf( (char *)name, "dvb://%d.%d.%d",
                                serv_ref->original_network_id,
                                serv_ref->transport_stream_id,
                                serv_ref->service_id );
                */
                out_value->uString.fString = String_NewCS(SLIM_T(name));
                NF_DBG(("Service_GetProperty : service URL[%s]", (char*)name));
                break;

            case NF_IPROP_PSEUDOCHANNEL:
                out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
                status = APICommenceServiceEnquiry();

                if ( status == OK )
                {
                    status = APPMGREnquiryServiceRefToPseudoCh(serv_ref, &pseudo_ch_no, BAT );

                    if ( status != OK )
                    {
                        status = APPMGREnquiryServiceRefToPseudoCh(serv_ref, &pseudo_ch_no, NIT );
                    }
                    APIFinishServiceEnquiry();
                }

                if ( status == OK )
                {
                    out_value->uInt.fInt = pseudo_ch_no;
                }
                else
                {
                    out_value->uInt.fInt = -1;
                }

                NF_DBG(("Service_GetProperty : Pseudo channel number[%d]", pseudo_ch_no));
                break;

            default:
                NF_ERROR_DBG(("Service_GetProperty::Unknown service property"));
                out_value->uUndefined.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
                break;
        }
    }
    else
    {
        NF_ERROR_DBG(("Service_GetProperty: Invalid arguments"));
    }

    NF_EXIT_DBG(("Service_GetProperty"));
    return ret;
}

static slim_int ServiceEvent_GetProperty(NPP instance, TNDCObjectInfo *in_obj,
    TNDCPropInfo *in_info, TNDCValue *out_value)
{
    GENRE_SCH_GRID_EVENT *grid_event = NULL;
    slim_int evnt_prop = 0;

    NF_ENTRY_DBG(("ServiceEvent_GetProperty"));

    if((in_info != NULL) && (in_obj != NULL) && (out_value != NULL))
    {
        evnt_prop = (slim_int)in_info->fUserData;
        grid_event = (GENRE_SCH_GRID_EVENT *)(in_obj->fUserData);

        switch(evnt_prop)
        {
            case NF_EVENT_START_TIME:
                out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
                out_value->uInt.fInt = grid_event->event_start_time;
                break;
            case NF_EVENT_DURATION:
                out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
                out_value->uInt.fInt = grid_event->event_duration;
                break;
            case NF_EVENT_ID:
                out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
                out_value->uInt.fInt = grid_event->event_id;
                break;
            case NF_EVENT_GENRE:
                out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
                out_value->uInt.fInt = grid_event->event_genre;
                break;
            case NF_EVENT_CONTENT:
                out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
                out_value->uInt.fInt = grid_event->event_content;
                break;
            case NF_EVENT_RATING:
                out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
                out_value->uInt.fInt= grid_event->event_rating;
                break;
            case NF_EVENT_NAME:
                out_value->uString.fType = SLIM_NDC_VALUE_TYPE_STRING;
                NFUTIL_ConvertDvbToUTF8(grid_event->event_name, f_utf8_string_buffer, (SERVICE_ENQUIRY_MAX_NAME_BUFFER + 1));
                out_value->uString.fString = String_NewCS(SLIM_T(f_utf8_string_buffer));
                break;
            default:
                NF_ERROR_DBG(("ServiceEvent_GetProperty::Unknown event property"));
                out_value->uUndefined.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
                break;
        }
    }
    else
    {
        NF_ERROR_DBG(("ServiceEvent_GetProperty: Invalid arguments"));
    }

    NF_EXIT_DBG(("ServiceEvent_GetProperty"));
    return SLIM_E_OK;
}

