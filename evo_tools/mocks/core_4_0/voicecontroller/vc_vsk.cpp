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
    for vc_vsk.c file. it uses Unique class object to handle C to CPP call transition.
    Also this file contains ciscosafec string functions definations.
 */


#include "vc_vskMock.h"
#include <cstdarg>  // Required for va_list, va_start, va_end

extern "C"
{
    SYSTEMUTIL_JSON_Item SYSTEMUTIL_JSON_Object_GetItem(const SYSTEMUTIL_JSON_Item object,
                                                        const char * name)
    {
        return GetInstance<Core_4_0_VoiceController_VcVskMock>().SYSTEMUTIL_JSON_Object_GetItem(object,name);
    }

#ifdef ENABLE_MQTT_CLIENT_SUPPORT
    RNC_MQTT_STATUS RNC_MQTT_Evo_RegisterTopicSubscription(RNC_MQTT_EVO_SUBSCRIPTION_INFO *subs_info)
    {
        return GetInstance<Core_4_0_VoiceController_VcVskMock>().RNC_MQTT_Evo_RegisterTopicSubscription(subs_info);
    }
#endif
    void *VC_AllocStaticP(uint32_t size)
    {
        return GetInstance<Core_4_0_VoiceController_VcVskMock>().VC_AllocStaticP(size);
    }

    SYSTEM_STATUS VC_FreeStaticP(void *ptr)
    {
        return GetInstance<Core_4_0_VoiceController_VcVskMock>().VC_FreeStaticP(ptr);
    }

    VC_STATUS VC_PostMsgToVCTask(uintptr_t vc_event, VCTASK_MESSAGE *vctask_msg)
    {
        return GetInstance<Core_4_0_VoiceController_VcVskMock>().VC_PostMsgToVCTask(vc_event,vctask_msg);
    }
    SYSTEM_STATUS VWS_ctxGet(SYSTEMUTIL_CTX_Context *ctx)
    {
        return GetInstance<Core_4_0_VoiceController_VcVskMock>().VWS_ctxGet(ctx);
    }
    SYSTEMUTIL_JSON_Item SYSTEMUTIL_JSON_Parse(const char * value,
                                               SYSTEMUTIL_CTX_Context ctx)
    {
        return GetInstance<Core_4_0_VoiceController_VcVskMock>().SYSTEMUTIL_JSON_Parse(value,ctx);
    }

    char * SYSTEMUTIL_JSON_PrintUnformatted(const SYSTEMUTIL_JSON_Item item,
                                            SYSTEMUTIL_CTX_Context ctx)
    {
        return GetInstance<Core_4_0_VoiceController_VcVskMock>().SYSTEMUTIL_JSON_PrintUnformatted(item,ctx);
    }

    const char * SYSTEMUTIL_JSON_Item_GetString(const SYSTEMUTIL_JSON_Item item)
    {
        return GetInstance<Core_4_0_VoiceController_VcVskMock>().SYSTEMUTIL_JSON_Item_GetString(item);
    }
    SYSTEM_STATUS SYSTEMUTIL_JSON_Item_Delete(SYSTEMUTIL_JSON_Item item)
    {
        return GetInstance<Core_4_0_VoiceController_VcVskMock>().SYSTEMUTIL_JSON_Item_Delete(item);
    }
    void VC_SetState(char *state)
    {
        GetInstance<Core_4_0_VoiceController_VcVskMock>().VC_SetState(state);
    }
    void VWS_ctxRelease(void)
    {
        GetInstance<Core_4_0_VoiceController_VcVskMock>().VWS_ctxRelease();
    }
    STATUS APIClearTimerCallback(ULONG timer_id)
    {
        return GetInstance<Core_4_0_VoiceController_VcVskMock>().APIClearTimerCallback(timer_id);
    }
    SYSTEM_STATUS SYSTEMUTIL_JSON_Object_AddItem(SYSTEMUTIL_JSON_Item object,
                                                 const char * name,
                                                 SYSTEMUTIL_JSON_Item item)
    {
        return GetInstance<Core_4_0_VoiceController_VcVskMock>().SYSTEMUTIL_JSON_Object_AddItem(object,name,item);
    }

    VC_STATUS VC_HandleAVSNotification(char *str)
    {
        return GetInstance<Core_4_0_VoiceController_VcVskMock>().VC_HandleAVSNotification(str);
    }
    SYSTEM_STATUS SYSTEMUTIL_JSON_Object_RemoveItem(SYSTEMUTIL_JSON_Item object,
                                           const char *name)
    {
        return GetInstance<Core_4_0_VoiceController_VcVskMock>().SYSTEMUTIL_JSON_Object_RemoveItem(object,name);
    }
    uint32_t SYSTEMUTIL_JSON_Array_GetSize(const SYSTEMUTIL_JSON_Item array)
    {
        return GetInstance<Core_4_0_VoiceController_VcVskMock>().SYSTEMUTIL_JSON_Array_GetSize(array);
    }
    SYSTEMUTIL_JSON_Item SYSTEMUTIL_JSON_Array_GetItem(const SYSTEMUTIL_JSON_Item array,
                                                       uint32_t index)
    {
        return GetInstance<Core_4_0_VoiceController_VcVskMock>().SYSTEMUTIL_JSON_Array_GetItem(array,index);
    }
    SYSTEMUTIL_JSON_Item_Type SYSTEMUTIL_JSON_Item_GetType(const SYSTEMUTIL_JSON_Item item)
    {
        return GetInstance<Core_4_0_VoiceController_VcVskMock>().SYSTEMUTIL_JSON_Item_GetType(item);
    }
    OS_STATUS OSQPostToCore(ULONG event, void *payload, USHORT payload_size)
    {
        return GetInstance<Core_4_0_VoiceController_VcVskMock>().OSQPostToCore(event,payload,payload_size);
    }
    void VC_NotifytoIUXclients(char *payload)
    {
        GetInstance<Core_4_0_VoiceController_VcVskMock>().VC_NotifytoIUXclients(payload);
    }
    STATUS APISetTimerCallback(ULONG delay,
                               TAG user_data,
                               API_TIMER_CALLBACK timer_callback,
                               ULONG *timer_id)
    {
        return GetInstance<Core_4_0_VoiceController_VcVskMock>().APISetTimerCallback(delay,user_data,timer_callback,timer_id);
    }
    HTTP_API_Slist_t *HTTP_API_SlistAppend(struct HTTP_API_Slist *list, const char *string)
    {
        return GetInstance<Core_4_0_VoiceController_VcVskMock>().HTTP_API_SlistAppend(list,string);
    }
    void HTTP_API_SlistFreeAll(struct HTTP_API_Slist *list)
    {
        GetInstance<Core_4_0_VoiceController_VcVskMock>().HTTP_API_SlistFreeAll(list);
    }
    STATUS HTTPCLIENT_API_Initialise()
    {
        return GetInstance<Core_4_0_VoiceController_VcVskMock>().HTTPCLIENT_API_Initialise();
    }
    STATUS HTTPCLIENT_API_SendAsyncRequest(
                        UBYTE *url,
                        HTTP_API_ASYNC_NotificationCB_t httpAsyncCB,
                        void *write_cb,
                        void *header_cb,
                        HTTP_REQUEST_METHOD requestMethod,
                        ULONG user_data,
                        HTTP_OPTION_VALUES *req_header_options,
                        const USHORT req_header_options_len,
                        HTTP_API_Handle_t **session_handle)
    {
        return GetInstance<Core_4_0_VoiceController_VcVskMock>().HTTPCLIENT_API_SendAsyncRequest(url,httpAsyncCB,write_cb,header_cb,requestMethod,user_data,req_header_options,req_header_options_len,session_handle);
    }

    void HTTP_API_SessionDestroy(HTTP_API_Handle_t * handle)
    {
        GetInstance<Core_4_0_VoiceController_VcVskMock>().HTTP_API_SessionDestroy(handle);
    }

    SYSTEM_STATUS HTTP_API_GetInfo(HTTP_API_Handle_t * handle, HTTP_API_Info_t info, ...)
    {
        va_list args;
        va_start(args, info);
        // Extracting just one argument for simplicity; handle as needed
        ULONG *extracted_arg = va_arg(args, ULONG*);
        va_end(args);
        return (GetInstance<Core_4_0_VoiceController_VcVskMock>().HTTP_API_GetInfoWrapper(handle,info,extracted_arg));
    }

    size_t strnlen_s (const char *s, size_t maxsize)
    {
        return GetInstance<Core_4_0_VoiceController_VcVskMock>().strnlen_s(s,maxsize);
    }
    errno_t memset_s (void *s, rsize_t smax, int c, rsize_t n)
    {
        return GetInstance<Core_4_0_VoiceController_VcVskMock>().memset_s(s,smax,c,n);
    }
    errno_t strncpy_s (char * dest, rsize_t dmax,
               const char *src, rsize_t n)
    {
        return GetInstance<Core_4_0_VoiceController_VcVskMock>().strncpy_s(dest,dmax,src,n);
    }
    errno_t memcpy_s (void *dest, rsize_t dmax,
              const void *src, rsize_t n)
    {
        return GetInstance<Core_4_0_VoiceController_VcVskMock>().memcpy_s(dest,dmax,src,n);
    }
    errno_t strcmp_s (const char *s1, rsize_t s1max,
              const char *s2, int *indicator)
    {
        return GetInstance<Core_4_0_VoiceController_VcVskMock>().strcmp_s(s1,s1max,s2,indicator);
    }
    void VC_DismissAlertIfActive()
    {
        GetInstance<Core_4_0_VoiceController_VcVskMock>().VC_DismissAlertIfActive();
    }
#ifdef ENABLE_VSK_EVENT_TO_KEY_MAP
    STATUS ENGAPISystemGetSTBOpertingMode (OPERATING_MODES *stbMode)
    {
        return (GetInstance<Core_4_0_VoiceController_VcVskMock>().ENGAPISystemGetSTBOpertingMode(stbMode));
    }
    bool SYSTEMUTIL_JSON_Item_GetBool (SYSTEMUTIL_JSON_Item object)
    {
        return (GetInstance<Core_4_0_VoiceController_VcVskMock>().SYSTEMUTIL_JSON_Item_GetBool(object));
    }
    STATUS ENGAPISystemGetMuteState (BOOLEAN *is_mute)
    {
        return (GetInstance<Core_4_0_VoiceController_VcVskMock>().ENGAPISystemGetMuteState(is_mute));
    }
 #endif
}
