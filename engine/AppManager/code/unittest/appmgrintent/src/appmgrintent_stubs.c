#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdio.h>
#include <stdarg.h>
#include "type.h"
#include "xtvtypes.h"
#include "hditype.h"
#include "apitype.h"
#include "apigui.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"
#include "appmgrevent.h"
#include "applog.h"
#include "apiofs.h"
#include "system_common.h"
#include "systemutil_common.h"
#include "systemutil_dlist.h"

#include "applist.h"
#include "appmgr_client_internal.h"

#include "appmgrintent.h"

#include "vws_common.h"
#include "vws_json.h"
#include "vws_context.h"


//#include "system_common.h"
//#include "vws_json.h"
#include "vws_mem.h"

#include "systemutil_dlist.h"
#include "systemutil_thread.h"
#include "systemutil_ctx_private.h"
#include "systemutil_err_private.h"
#include "systemutil_cmn_private.h"
#include "cmcf_utility.h"

#include "system_common.h"
#include "systemutil_common.h"
#include "cmcf_utility.h"
#include "systemutil_ctx.h"
#include "appinfo.h"




extern uint8_t is_first;
//SYSTEMUTIL_CTX_Context f_appmgr_ctx;

STATUS ENGAPICmcUtilGetUtf8StringFromDvbString(_in_ UBYTE *encoded_string,
                        _out_ UBYTE **utf8_string, _out_ ULONG *utf8_str_length);

STATUS LocalDatasource_GetAppInfos(ApplicationInfo ***aInfolist, ULONG *napps);


struct SYSTEMUTIL_CTX_ContextTag ContextTable[SYSTEMUTIL_CTX_NCONTEXTS_MAX];

SYSTEM_STATUS CMCF_UTILITY_CheckForNULLPointers(uint8_t parameter_count, ...)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    void         *ptr = NULL;
    uint8_t       parameter_index;

    va_list arguments;
    va_start (arguments, parameter_count);

    for(parameter_index = 0U; parameter_index < parameter_count; parameter_index++)
    {
        ptr = va_arg(arguments, void *);
        if(ptr == NULL)
        {
            status = SYSTEMUTIL_STATUS_NULL_POINTER;
            break;
        }
    }

    va_end(arguments);

    return status;
}


#if 0
SYSTEM_STATUS SYSTEMUTIL_THR_MutexLock ( void* pmutex )
{
    return SYSTEMUTIL_STATUS_OK;
}


SYSTEM_STATUS SYSTEMUTIL_THR_MutexLock (
                        SYSTEMUTIL_THR_Mutex_t * pmutex )
{
	return SYSTEMUTIL_STATUS_OK;
}

#if 0
SYSTEM_STATUS SYSTEMUTIL_THR_MutexUnlock ( void* pmutex )
{
    return SYSTEMUTIL_STATUS_OK;
}
#endif
SYSTEM_STATUS SYSTEMUTIL_THR_MutexInit (
                        void* pmutex,
                        void* attr,
                        SYSTEMUTIL_CTX_Context ctx )
{
    return SYSTEMUTIL_STATUS_OK;
}

#endif




SYSTEM_STATUS SYSTEMUTIL_THR_MutexInit (
                        SYSTEMUTIL_THR_Mutex_t * pmutex,
                        SYSTEMUTIL_THR_MutexAttr_t * attr,
                        SYSTEMUTIL_CTX_Context ctx )
{
	return SYSTEMUTIL_STATUS_OK;
}


SYSTEM_STATUS SYSTEMUTIL_THR_MutexLock (
                        SYSTEMUTIL_THR_Mutex_t * pmutex )
{
	return SYSTEMUTIL_STATUS_OK;
}


SYSTEM_STATUS SYSTEMUTIL_THR_MutexUnlock (
                        SYSTEMUTIL_THR_Mutex_t * pmutex )
{

	return SYSTEMUTIL_STATUS_OK;
}




/*essential*/
void* APIMalloc(unsigned int size)
{
	return malloc(size);
}

void APIFree(void *ptr)
{
	free(ptr);
}


UBYTE *APPMGRStrDup (UBYTE *src)
{
    UBYTE *ret = NULL;

    if (src != NULL)
    {
        ret = malloc(strlen((char *)src)+1);
        if (ret != NULL)
        {
            strcpy ((char *)ret,(char *)src);
        }
    }
    
    return ret;
}



void *VWS_alloc(size_t size)
{
	return malloc(size);
}


SYSTEM_STATUS VWS_free(void *ptr)
{
	free(ptr);
	return SYSTEMUTIL_STATUS_OK;
}
#if 0
SYSTEM_STATUS VWS_Format_DvbString_Property_To_JSON(VWS_JSON_Context_t *json, const char *prop_name, const char *str)
{
	return VWS_STATUS_FAILED;
}
#endif
STATUS ENGAPICmcUtilGetUtf8StringFromDvbString(_in_ UBYTE *encoded_string,
                        _out_ UBYTE **utf8_string, _out_ ULONG *utf8_str_length)
{
	return ERROR;
}


STATUS APPMGRPostSelfEvent(ULONG event, void *payload, USHORT payload_length)
{
	return OK;
}

void CloneString(char** dst,char* src)
{
	if(!src)
	{
		*dst = NULL;
		return;
	}
	*dst = src;
}
STATUS APPMGRLaunchOverlayApplication(_in_ APPMGR_CB_OVERLAY_PROPERTIES* overlay_properties, _in_ BOOLEAN force_create)
{
	return OK;
}

STATUS APPMGRGetOverlayApplicationInfo(_out_ APPMGR_APPLICATION_INFO *app_info)
{
	return OK;
}

STATUS APPMGR_Set_AppLaunchedOnIntent(BOOLEAN arg)
{
	return OK;
}


STATUS APPMGRRegisterForEventNotify(ULONG event, APPMGR_EVENT_HANDLER event_handler)
{
	return OK;
}
STATUS APIGetOSTime (ULONG *ticks)
{
	*ticks = 1;
	return OK;
}

STATUS APPMGRGetNumberOfFreeSlotsInEventQueue(ULONG *n_slots)
{
	*n_slots = 10;
	return OK;
}

static Manifest_2_0 *temp_man[3] ={ NULL};
static UserInterface_2_0 *temp_ui[3] = {NULL};
static WebIntent_2_0 *temp_in[3] = {NULL};
static Manifest_2_0 man[] = {
{"1", "", "", "2.0", 1 , NULL},
{"2", "", "", "2.0", 1 , NULL},
{"3", "", "", "2.0", 1 , NULL}
};
static UserInterface_2_0 ui[] = {
{"1", "", "", "", 1, NULL},
{"2", "", "", "", 1, NULL},
{"3", "", "", "", 1, NULL}
};
static WebIntent_2_0 intent[] = {
{(UBYTE *)"http://webintents.org/view", 0, NULL, NULL, NULL},
{(UBYTE *)"http://webintents.org/share", 0, NULL, NULL, NULL},
{(UBYTE *)"http://www.nds.com/checkpin", 0, NULL, NULL, NULL}
};


ApplicationInfo appinfos[4];

STATUS LocalDatasource_GetAppInfos(ApplicationInfo ***aInfolist, ULONG *napps)
{
	STATUS ret = ERROR;
	int nappinfos = 0;
	ApplicationInfo **ainfoarray = NULL;
	int i = 0;

	memset(appinfos, 0 , sizeof(appinfos));
	for(;i < sizeof(intent)/sizeof(WebIntent_2_0); i ++)
	{
		printf("Reading appinfos ..[%d]\n", i);
		appinfos[i].appID = i;
		appinfos[i].providerID= 100-i;
		appinfos[i].manifest = &man[i];
		appinfos[i].manifest->user_interfaces = &(temp_ui[i]);
		appinfos[i].manifest->user_interfaces[0] = &(ui[i]);
		appinfos[i].manifest->user_interfaces[0]->intents = &(temp_in);
		appinfos[i].manifest->user_interfaces[0]->intents[0] = &intent[i];
	}
	appinfos[i].appID = i;
	appinfos[i].providerID= 100-i;
	appinfos[i].manifest = NULL;

	nappinfos = sizeof(appinfos)/sizeof(ApplicationInfo);
	ainfoarray=  (ApplicationInfo **)malloc(sizeof (ApplicationInfo *) * nappinfos);
	if(ainfoarray)
	{
		*napps = 0;
		for(i = 0;i < nappinfos; i ++)
		{
			ainfoarray[i] = &appinfos[i];
			(*napps)++;
		}
		ret = OK;
		*aInfolist = ainfoarray;
	}
	return ret;
}

#define storage_ull_low(a)       ((uint32_t)(a))

uint32_t xuint64_t_low(const xuint64_t * origin)
{
    return (storage_ull_low(*origin));
}
