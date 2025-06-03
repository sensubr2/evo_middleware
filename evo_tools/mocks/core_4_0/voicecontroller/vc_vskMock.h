

/*
 * Copyright (c) Synamedia Limited 2024
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

/**
 * ============================
 * vc_vsk.cpp
 * ============================
 *
 * @Author - Rohan Alli
 * @Created date - 13-12-2024
 *
 * @brief This file contains the Mock Class header file GTest L1 Test cases
    for vs_vsk.c file. it uses Unique class object to handle C to CPP call transition.
 */
#ifndef VCVSK_MOCK_HEADER
#define VCVSK_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>

#ifdef __cplusplus
extern "C" {
#endif

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include "stdbool.h"

#include "type.h"
#include "memman.h"
#include "memman_api.h"
#include "system_common.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"

#ifdef ENABLE_SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif

#include "apitype.h"
#include "http_api.h"
#include "http_api_async.h"
#include "httpclient.h"

#include "vwsc_common.h"
#include "vws_context.h"

#ifdef ENABLE_MQTT_CLIENT_SUPPORT
/* TODO: will be removed once we have a new definition in rnc_mqtt_interface.h. As of now its defined in
   rnc_mqtt_internal.h, which shouldn't be included here */
#ifndef RNC_MQTT_MAX_TOPIC_SUBSCRIPTION_NUM
#define RNC_MQTT_MAX_TOPIC_SUBSCRIPTION_NUM             (10)
#endif

#include "rnc_msg.h"
#include "rnc_mqtt_interface.h"
#include "rnc_mqtt_evo.h"

/* General includes */
#include "ucos.h"
#include "device.h"
#include "xtv1_037.h"
#include "xtvtypes.h"

/*HDI includes*/
#include "hditype.h"
#include "hdievent.h"
/* API includes */
#include "apitype.h"
#include "api_ffs.h"
#include "apisvm.h"
#include "apigui.h"
#include "apiofs.h"
#include "apiinit.h"
#include "apiprov.h"
#include "apicagen.h"
#include "apihdtv.h"
#include "apidlddg.h"
#include "locator.h"
#include "memcfg.h"
#include "apicaprv.h"
#include "apidld.h"
#include "apicontext.h"
#include "apievent.h"
#include "apirtc.h"

/*NVRAM Includes*/
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

    /* AppEngine includes */
#include "appbase.h"
#include "transportstream.h"
#include "diagnostics.h"
#include "networksearch.h"
#include "system.h"
#endif /*ENABLE_MQTT_CLIENT_SUPPORT */
#include "vcapi.h"
#include "vclog.h"
#include "vctask.h"
#include "vcvsk.h"

/*
Since VC_VSK_HTTP_RequestInfo struct is declared in .c file, so copying  the same here too.
*/
typedef struct
{
    char *url;
    VC_VSK_HTTP_REQUEST_TYPE type;
    HTTP_API_Slist_t *header_list;
    char *payload;
    char *http_response_buffer;
}VC_VSK_HTTP_RequestInfo;

#define HTTP_STATUS_CODE_200    (200)
#define HTTP_STATUS_CODE_404    (404)
#define HTTP_STATUS_CODE_400    (400)
#define HTTP_STATUS_CODE_500    (500)
size_t Mock_http_write_CB(char *buffer, size_t size, size_t nmemb, void *user_data);

#ifdef __cplusplus
}
#endif


#include "EvoMockBase.h"


using namespace ::testing;

class Core_4_0_VoiceController_VcVskMock : public EvoModuleMock
{
    public:
    ~Core_4_0_VoiceController_VcVskMock(){}
    MOCK_METHOD(SYSTEMUTIL_JSON_Item,SYSTEMUTIL_JSON_Object_GetItem,(const SYSTEMUTIL_JSON_Item object,const char * name),());
#ifdef ENABLE_MQTT_CLIENT_SUPPORT
    MOCK_METHOD(RNC_MQTT_STATUS,RNC_MQTT_Evo_RegisterTopicSubscription,(RNC_MQTT_EVO_SUBSCRIPTION_INFO *subs_info),());
#endif
    MOCK_METHOD(void *,VC_AllocStaticP,(uint32_t size),());
    MOCK_METHOD(SYSTEM_STATUS, VC_FreeStaticP,(void *ptr),());
    MOCK_METHOD(VC_STATUS ,VC_PostMsgToVCTask,(uintptr_t vc_event, VCTASK_MESSAGE *vctask_msg),());
    MOCK_METHOD(SYSTEM_STATUS, VWS_ctxGet,(SYSTEMUTIL_CTX_Context *ctx),());
    MOCK_METHOD(SYSTEMUTIL_JSON_Item ,SYSTEMUTIL_JSON_Parse,(const char * value,SYSTEMUTIL_CTX_Context ctx),());
    MOCK_METHOD(char * ,SYSTEMUTIL_JSON_PrintUnformatted,(const SYSTEMUTIL_JSON_Item item,SYSTEMUTIL_CTX_Context ctx),());
    MOCK_METHOD(const char * ,SYSTEMUTIL_JSON_Item_GetString,(const SYSTEMUTIL_JSON_Item item),());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMUTIL_JSON_Item_Delete,(SYSTEMUTIL_JSON_Item item),());
    MOCK_METHOD(void ,VC_SetState,(char *state),());
    MOCK_METHOD(void ,VWS_ctxRelease,(),());
    MOCK_METHOD(void, VC_NotifytoIUXclients,(char *payload),());
    MOCK_METHOD(STATUS ,APIClearTimerCallback,(ULONG timer_id),());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMUTIL_JSON_Object_AddItem,(SYSTEMUTIL_JSON_Item object,const char * name,SYSTEMUTIL_JSON_Item item),());
    MOCK_METHOD(VC_STATUS ,VC_HandleAVSNotification,(char *str),());
    MOCK_METHOD(SYSTEM_STATUS ,SYSTEMUTIL_JSON_Object_RemoveItem,(SYSTEMUTIL_JSON_Item object,const char *name),());
    MOCK_METHOD(uint32_t ,SYSTEMUTIL_JSON_Array_GetSize,(const SYSTEMUTIL_JSON_Item array),());
    MOCK_METHOD(SYSTEMUTIL_JSON_Item ,SYSTEMUTIL_JSON_Array_GetItem,(const SYSTEMUTIL_JSON_Item array,uint32_t index),());
    MOCK_METHOD(SYSTEMUTIL_JSON_Item_Type ,SYSTEMUTIL_JSON_Item_GetType,(const SYSTEMUTIL_JSON_Item item),());
    MOCK_METHOD(OS_STATUS ,OSQPostToCore,(ULONG event, void *payload, USHORT payload_size),());
    MOCK_METHOD(STATUS ,APISetTimerCallback,(ULONG delay,TAG user_data,API_TIMER_CALLBACK timer_callback,ULONG *timer_id),());
    MOCK_METHOD(HTTP_API_Slist_t *,HTTP_API_SlistAppend,(struct HTTP_API_Slist *list, const char *string),());
    MOCK_METHOD(SYSTEM_STATUS ,HTTP_API_GetInfoWrapper,(HTTP_API_Handle_t * handle, HTTP_API_Info_t info, ULONG * va_list_arg),());
    MOCK_METHOD(void ,HTTP_API_SlistFreeAll,(struct HTTP_API_Slist *list),());
    MOCK_METHOD(void ,HTTP_API_SessionDestroy,(HTTP_API_Handle_t * handle),());
    MOCK_METHOD(STATUS ,HTTPCLIENT_API_Initialise,(),());
    MOCK_METHOD(STATUS ,HTTPCLIENT_API_SendAsyncRequest,(UBYTE *url,HTTP_API_ASYNC_NotificationCB_t httpAsyncCB,void *write_cb,void *header_cb,
                    HTTP_REQUEST_METHOD requestMethod,ULONG user_data,HTTP_OPTION_VALUES *req_header_options,const USHORT req_header_options_len,HTTP_API_Handle_t **session_handle),());
    MOCK_METHOD(errno_t,memset_s, (void *s, rsize_t smax, int c, rsize_t n),());
    MOCK_METHOD(size_t,strnlen_s, (const char *s, size_t maxsize),());
    MOCK_METHOD(errno_t,strncpy_s, (char *  __restrict__ dest, rsize_t dmax,const char *  __restrict__ src, rsize_t n),());
    MOCK_METHOD(errno_t ,strcmp_s ,(const char *s1, rsize_t s1max,const char *s2, int *indicator),());
    MOCK_METHOD(errno_t, memcpy_s ,(void *dest, rsize_t dmax, const void *src, rsize_t n),());
    MOCK_METHOD(void ,VC_DismissAlertIfActive,(),());
#ifdef ENABLE_VSK_EVENT_TO_KEY_MAP
    MOCK_METHOD(STATUS,ENGAPISystemGetSTBOpertingMode,(OPERATING_MODES *stbMode),());
    MOCK_METHOD(bool,SYSTEMUTIL_JSON_Item_GetBool,(SYSTEMUTIL_JSON_Item object),());
    MOCK_METHOD(STATUS, ENGAPISystemGetMuteState,(BOOLEAN *is_mute),());
#endif
};

#endif /* VCVSK_MOCK_HEADER */
