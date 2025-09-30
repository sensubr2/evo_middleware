#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/mman.h>
#include <stdint.h>

#include "type.h"
#include "xtvtypes.h"
#include "hditype.h"
#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"
#include "appmgrintent.h"



#include "systemutil_thread.h"
#include "systemutil_dlist.h"
#include "systemitc_api.h"
#include "systemtime.h"
#include "systemlang.h"
#include "systemconfig_private.h"
#include "systemutil_json.h"

#include "vwss_api_types.h"




#define APPMGR_QUERY_THREAD_EVENT         (1)

#define APPMGR_QUERY_THREAD_PRIORITY      (226)
#define APPMGR_QUERY_THREAD_STACK_SIZE    (4096)
#define APPMGR_QUERY_THREAD_NAME          ("APPMRNotifierThread")

#define VWSS_LOG_INFO(x) printf("\n"); printf x
#define VWSS_LOG_ERROR(x) printf("\n"); printf x


typedef struct _APPMGR_THREAD_PAYLOAD
{
   APPMGR_CMAF_Request_Type cmaf_req_type;
   APPMGR_Request_Reply_Data replyData;
}APPMGR_THREAD_PAYLOAD;



static APPMGR_CMAF_REQUEST_HANDLER f_cmaf_request_handler = NULL;

static SYSTEMUTIL_THR_Thread_t  f_appmgr_query_task_handle = SYSTEMUTIL_THR_INITIALIZER;
static SYSTEMITC_API_QUEUE f_appmgr_query_event_queue; /* TODO: Check if it is really needed, can we pass null */
static uint32_t f_appmgr_query_stack_array[1];

static void* APPMRNotifierThread(void *arg);
static SYSTEM_STATUS CreateAPPMRNotifierThread(void);



APPMGR_ApplicationHandle apphandles[2] = {0,1};

ApplicationInfo appInfo1 = {0};
ApplicationInfo appInfo2 = {0};



STATUS APPMGR_Client_AppList(APPMGR_ApplicationHandle *application_array, ULONG *nb_applications)
{
   int i = 0;
   int n = 0;
   n = sizeof(apphandles)/sizeof(APPMGR_ApplicationHandle);
   for(;i < n;i++)
   {
      application_array[i] = apphandles[i];
   }
   *nb_applications = n;
   return OK;
}
STATUS APPMGR_ListGetApplication( ULONG appHandle, ApplicationInfo **aInfo )
{

    if(appHandle == 1)
    {

        if(appInfo1.manifest == NULL)
        {
            appInfo1.appID = 100;
            appInfo1.manifest = (Manifest_2_0*) malloc(sizeof(Manifest_2_0));
            if(appInfo1.manifest)
            {
               appInfo1.manifest->package_id = "com.cisco.vss.packagelauncher";
               appInfo1.manifest->n_user_interfaces = 1;
               appInfo1.manifest->package_version = "2.0";
               appInfo1.manifest->package_version = "2.0";
               appInfo1.manifest->user_interfaces = (UserInterface_2_0**) malloc(sizeof(UserInterface_2_0**));
               if(appInfo1.manifest->user_interfaces)
               {

                   appInfo1.manifest->user_interfaces[0] = (UserInterface_2_0*) malloc(sizeof(UserInterface_2_0));
                   if(appInfo1.manifest->user_interfaces[0])
                   {
                       appInfo1.manifest->user_interfaces[0]->id = "Browser";
                       appInfo1.manifest->user_interfaces[0]->launch_uri = "http://127.0.0.1:4730/app3.html";
                   }
               }
            }
        }
        *aInfo = &appInfo1;
    }
    else
    {
        if(appInfo2.manifest == NULL)
        {
            appInfo2.appID = 101;
            appInfo2.manifest = (Manifest_2_0*) malloc(sizeof(Manifest_2_0));
            if(appInfo2.manifest)
            {
               appInfo2.manifest->package_id = "com.cisco.vss.epgpackagelauncher";
               appInfo2.manifest->n_user_interfaces = 1;
               appInfo2.manifest->package_version = "2.0";
               appInfo2.manifest->package_version = "2.0";
               appInfo2.manifest->user_interfaces = (UserInterface_2_0**) malloc(sizeof(UserInterface_2_0**));
               if(appInfo2.manifest->user_interfaces)
               {
                   appInfo2.manifest->user_interfaces[0] = (UserInterface_2_0*) malloc(sizeof(UserInterface_2_0));
                   if(appInfo2.manifest->user_interfaces[0])
                   {
                       appInfo2.manifest->user_interfaces[0]->id = "epg";
                       appInfo2.manifest->user_interfaces[0]->launch_uri = "http://127.0.0.1:4730/app3.html";

                   }
               }
            }
        }
        *aInfo = &appInfo2;

    }

   return OK;
}


void APPMGR_Client_RegisterCMAFRequestHandler(_in_ APP_TAG appTag, _in_ APPMGR_CMAF_REQUEST_HANDLER handler)
{
   VWSS_LOG_INFO(("Entering APPMGR_Client_RegisterCMAFRequestHandler "));
   f_cmaf_request_handler = handler;
   CreateAPPMRNotifierThread();
   VWSS_LOG_INFO(("Exiting APPMGR_Client_RegisterCMAFRequestHandler "));
}

STATUS APPMGR_Internal_AppInstall(uint8_t *url, ULONG requestId )
{
   STATUS status = OK;
   APPMGR_Request_Reply_Data replyData={0};
   APPMGR_THREAD_PAYLOAD payload = {0};

   VWSS_LOG_INFO(("Entering APPMGR_Internal_AppInstall"));
   replyData.requestId = requestId;
   replyData.appHandle = 2;
   replyData.status = status;

   VWSS_LOG_INFO(("APPMGR_Internal_AppInstall Posting Event[%d] to APPMGR Query Thread", APPMGR_QUERY_THREAD_EVENT));
   payload.cmaf_req_type = APPMGR_CMAF_Install_Request;
   payload.replyData = replyData;
   status = SYSTEMITC_API_PostEvent(&f_appmgr_query_event_queue,
      APPMGR_QUERY_THREAD_EVENT, &payload, sizeof(payload));

   status= OK;

   VWSS_LOG_INFO(("Exiting APPMGR_Internal_AppInstall"));
   return status;
}
STATUS APPMGR_Client_AppLaunch (ULONG requestId, ULONG appHandle)
{
   STATUS status = OK;
   APPMGR_Request_Reply_Data replyData={0};
    APPMGR_THREAD_PAYLOAD payload = {0};

   VWSS_LOG_INFO(("Entering APPMGR_Client_AppLaunch"));
   replyData.requestId = requestId;
   replyData.appHandle = appHandle;
   replyData.status = status;

   VWSS_LOG_INFO(("APPMGR_Client_AppLaunch Posting Event[%d] to APPMGR Query Thread", APPMGR_QUERY_THREAD_EVENT));
   payload.cmaf_req_type = APPMGR_CMAF_Launch_Request;
   payload.replyData = replyData;
   status = SYSTEMITC_API_PostEvent(&f_appmgr_query_event_queue,
      APPMGR_QUERY_THREAD_EVENT, &payload, sizeof(payload));

   status= OK;

   VWSS_LOG_INFO(("Exiting APPMGR_Client_AppLaunch"));
   return status;
}
APPMGR_WI_STATUS APPMGRSendWebIntent(Intent *webIntent, void *extradata, APPMGRWebIntentResponseListener callback)
{
    STATUS status                                  = ERROR;
    VWSS_LOG_INFO(("APPMGRSendWebIntent ...."));

    do
    {
       if(webIntent == NULL)
       {
          VWSS_LOG_ERROR(("APPMGRSendWebIntent failed due to null param"));
          break;
       }

       VWSS_LOG_INFO(("WebIntent action[%s] type[%p] data[%p] extradata[%p] ",webIntent->intentAction, webIntent->intentType, webIntent->intentData, extradata));
       status =  ERROR;

    }while(0);

    return status;


}
APPMGR_WI_STATUS APPMGRSendWebIntentResponse(UBYTE *result, ULONG intent_handle, INTENT_STATUS istatus)
{
    STATUS status = OK;
    VWSS_LOG_INFO(("APPMGRSendWebIntentResponse "));
    return status;
}
static SYSTEM_STATUS CreateAPPMRNotifierThread(void)
{
    SYSTEM_STATUS api_status = VWSS_API_STATUS_ERROR;
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    SYSTEMUTIL_CTX_Context sysutil_ctx;


    /* Client context will be created only once. */
    if (!SYSTEM_STATUS_IS_OK(status = VWS_ctxGet(&sysutil_ctx)))
    {
        VWSS_LOG_ERROR(("VWS_ctxGet: Failed - status=%u", status));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = SYSTEMITC_API_CreateEventQueue(&f_appmgr_query_event_queue)))
    {
        VWSS_LOG_ERROR(("SYSTEMITC_API_CreateEventQueue: Failed - status=%u", status));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_THR_SetPriority(&f_appmgr_query_task_handle,
            APPMGR_QUERY_THREAD_PRIORITY)))
    {
        VWSS_LOG_ERROR(("SYSTEMUTIL_THR_SetPriority: Failed - status=%u", status));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_THR_SetStack(&f_appmgr_query_task_handle,
            APPMGR_QUERY_THREAD_STACK_SIZE, &f_appmgr_query_stack_array)))
    {
        VWSS_LOG_ERROR(("SYSTEMUTIL_THR_SetStack: Failed - status=%u", status));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_THR_SetDetachState(&f_appmgr_query_task_handle,
            SYSTEMUTIL_THR_STATE_JOINABLE)))
    {
        VWSS_LOG_ERROR(("SYSTEMUTIL_THR_SetDetachState: Failed - status=%u", status));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_THR_Create(&f_appmgr_query_task_handle,
                APPMGR_QUERY_THREAD_NAME, APPMRNotifierThread, NULL, sysutil_ctx)))
    {
        VWSS_LOG_ERROR(("CreateJSPAQueryThread: SYSTEMUTIL_THR_Create: Failed - status=%u", status));
    }
    else
    {
        api_status = VWSS_API_STATUS_OK;
        VWSS_LOG_INFO(("Task:%s Created", APPMGR_QUERY_THREAD_NAME));
    }
    return api_status;
}
static void* APPMRNotifierThread(void *arg)
{
    SYSTEM_STATUS status = SYSTEMITC_OK;
    uint8_t pl[SYSTEMITC_API_MAX_PAYLOAD_SIZE] = {0};
    uint32_t event;
    uint32_t pl_sz;
    uint32_t ret_val = 0;
    APPMGR_THREAD_PAYLOAD* payload = NULL;

   VWSS_LOG_INFO(("Inside APPMRNotifierThread"));


    while (status == SYSTEMITC_OK)
    {
        /* wait for event */
        VWSS_LOG_INFO(("APPMRNotifierThread Pending on ITC Queue"));
        status = SYSTEMITC_API_PendEvent(&f_appmgr_query_event_queue, SYSTEMITC_API_PEND_FOREVER);

        if (status == SYSTEMITC_OK)
        {
            /* Read event*/
            pl_sz = (uint32_t)SYSTEMITC_API_MAX_PAYLOAD_SIZE;
            status = SYSTEMITC_API_ReadEvent(&f_appmgr_query_event_queue, &event, &pl[0], &pl_sz);
            VWSS_LOG_INFO(("APPMRNotifierThread Recevied Event[%d]", event));

            if (status == SYSTEMITC_OK)
            {
                payload = (APPMGR_THREAD_PAYLOAD*)pl;
                switch (event)
                {
                    case APPMGR_QUERY_THREAD_EVENT:

                  if(f_cmaf_request_handler!= NULL)
                  {
                     VWSS_LOG_INFO(("APPMRNotifierThread notifying vws through registered callback "));
                     f_cmaf_request_handler(payload->cmaf_req_type, &payload->replyData);
                  }

                        break;
                    default:
                        VWSS_LOG_ERROR(("Unknown Event[%d]", event));
                        break;
                }
            }
            else
            {
                VWSS_LOG_ERROR(("Failed to read the event queue"));
            }
        }
        else
        {
            VWSS_LOG_ERROR(("Failed to pend on event queue"));
        }
    }

    SYSTEMUTIL_THR_Exit((void *)&ret_val);

    VWSS_LOG_ERROR(("Thread Q Failed, Exiting from Thread"));
    return 0;
}
STATUS APPMGR_HandleConfigureKeysRequest(APPMGR_CONFIGURE_KEYS_PARAMS *configure_keys)
{
    return OK;
}

APPMGR_WI_STATUS APPMGREnableIntentNotification(BOOLEAN check)
{
    return APPMGR_WI_STATUS_OK;
}

APPMGR_WI_STATUS APPMGRGetIntentDataUsingHandle(ULONG intent_handle, UBYTE *json_string, ULONG buffer_length)
{
    return APPMGR_WI_STATUS_OK;
}

