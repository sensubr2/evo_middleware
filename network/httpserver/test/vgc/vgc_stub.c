/*
    Copyright (c) NDS Limited 2008

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
 */

/* Description : VGC stubs for Return Path tests */

#include <string.h>
#include <stdlib.h>
#include <unistd.h>

#include <http_api.h>
#include <vgc_stub.h>
#include <systemutil_thread.h>
#include <systemutil_ctx.h>
#include <test_httpserver.h>


#define TEST_OBJ_HANDLE 0x11223344

#define SIGN_HDR_1      "SIGN-HDR-1: First private HTTP header in a GET request. Server's URL mai be here."
#define SIGN_HDR_2      "SIGN-HDR-2: Next header contains the HTTP default header's signatur."
#define SIGN_HDR_3      "SIGN-HDR-3: ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789abcdefghijklmnopqrstuvwxyz9876543210"
#define SIGN_HDR_4      "SIGN-HDR-4: This is the last private HTTP header in a GET request."

#define CRYPT_HDR_1     "CRYPT-HDR-1: First private HTTP header in a POST request. Server's URL mai be here."
#define CRYPT_HDR_2     "CRYPT-HDR-2: Next header contains some info for the AUTH server."
#define CRYPT_HDR_3     "CRYPT-HDR-3: abcdefghijklmnopqrstuvwxyz9876543210ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"
#define CRYPT_HDR_4     "CRYPT-HDR-4: This is the last private HTTP header in a POST request."

#define CHECK_HDR_1     "CHECK-HDR-1: First private HTTP header from server response."
#define CHECK_HDR_2     "CHECK-HDR-2: Second private HTTP header from server."

#define DECRYPT_HDR_1   "DECRYPT-HDR-1: Private HTTP header from server to decrypt."
#define DECRYPT_HDR_2   "DECRYPT-HDR-2: Private HTTP header from server to decrypt."

#define TOKEN                   '|'

#define SIGN_SECURITY_FIELD     "SIGN_SECURITY_FIELD"
#define ENCRYPT_SECURITY_FIELD  "ENCRYPT_SECURITY_FIELD"

#define CHECK_DECRYPT_SECURITY_FIELD  "CHECK_DECRYPT_SECURITY_FIELD"

#define MAX_OBJECT_HANDLE    25U

typedef struct _thr_args
{
        VGC_RP_HANDLE handle;
        VGC_RP_ClientNotify *cb;
}thr_args;

typedef struct _notif_params_t
{
        VGC_RP_HANDLE handle;
        bool shouldnotifnow;
        bool threadshouldexit;
        SYSTEMUTIL_CTX_Context http_Ctx;
        SYSTEMUTIL_THR_Thread_t vgc_thread;
        SYSTEMUTIL_THR_Mutex_t mutex;
}notif_params;

void *vgc_stub_thread(void *args);

extern void *HTTP_Test_Ctx_Malloc(uint32_t size);
extern SYSTEM_STATUS HTTP_Test_Ctx_Free(void *ptr);
extern int HTTP_Test_Ctx_PrintMsg(char *msg);
extern int HTTP_Test_Ctx_PrintErr(char *msg);

static uint8_t *g_sign_sec_fields[4]    = { (uint8_t *)SIGN_HDR_1,
        (uint8_t *)SIGN_HDR_2,
        (uint8_t *)SIGN_HDR_3,
        (uint8_t *)SIGN_HDR_4 };
static uint8_t *g_encrypt_sec_fields[8] = { (uint8_t *)SIGN_HDR_1,
        (uint8_t *)SIGN_HDR_2,
        (uint8_t *)SIGN_HDR_3,
        (uint8_t *)SIGN_HDR_4,
        (uint8_t *)CRYPT_HDR_1,
        (uint8_t *)CRYPT_HDR_2,
        (uint8_t *)CRYPT_HDR_3,
        (uint8_t *)CRYPT_HDR_4 };

static uint32_t gvgchandle = (uint32_t)TEST_OBJ_HANDLE;
static notif_params gnotpar_array[MAX_OBJECT_HANDLE];
static uint32_t application = (uint32_t)0;

VGC_RP_STATUS VGC_RP_Init(void)
{
    (void)memset(gnotpar_array,0,sizeof(gnotpar_array));
    if (application == (uint32_t)VGC_RP_INIT_FAILS)
    {
        application = (uint32_t)0;
        return VGC_RP_STATUS_FAIL;
    }
    else
    {
        return VGC_RP_STATUS_OK;
    }
}


VGC_RP_STATUS VGC_RP_Term(void)
{
    (void)memset(gnotpar_array,0,sizeof(gnotpar_array));
    return VGC_RP_STATUS_OK;
}


VGC_RP_STATUS VGC_RP_BackChannel_CreateObject (VGC_RP_HANDLE *obj_handle)
{
    int i = 0;

    if (application == (uint32_t)VGC_RP_CREATE_OBJECT_FAILS)
    {
        application = (uint32_t)0;
        return VGC_RP_STATUS_FAIL;
    }
    else
    {
        for(i=0;i < (int)MAX_OBJECT_HANDLE; i++)
        {
            if(0U == gnotpar_array[i].handle)
            {
                break;
            }
        }

        if(i < (int)MAX_OBJECT_HANDLE)
        {
            (void)SYSTEMUTIL_CTX_ContextCreate(&gnotpar_array[i].http_Ctx,
                                               HTTPSERVER_TEST_UTIL_malloc,
                                               HTTPSERVER_TEST_UTIL_free,
                                               HTTPSERVER_TEST_UTIL_PrintMsg,
                                               HTTPSERVER_TEST_UTIL_PrintErrFunc);

            (void)SYSTEMUTIL_THR_InitThreadParam(&gnotpar_array[i].vgc_thread);
            (void)SYSTEMUTIL_THR_SetDetachState(&gnotpar_array[i].vgc_thread, SYSTEMUTIL_THR_STATE_JOINABLE);
            (void)SYSTEMUTIL_THR_MutexInit(&gnotpar_array[i].mutex, NULL, gnotpar_array[i].http_Ctx);

            *obj_handle = (VGC_RP_HANDLE)(gvgchandle + 1U);
            gnotpar_array[i].handle = *obj_handle;
        }

        gvgchandle++;
        return VGC_RP_STATUS_OK;
    }
}


VGC_RP_STATUS VGC_RP_BackChannel_DestroyObject (VGC_RP_HANDLE obj_handle)
{
    int i = 0;

    for(i=0;i < (int)MAX_OBJECT_HANDLE; i++)
    {
        if(obj_handle == gnotpar_array[i].handle)
        {
            (void)SYSTEMUTIL_THR_MutexLock(&gnotpar_array[i].mutex);
            if (gnotpar_array[i].threadshouldexit == false)
            {
            gnotpar_array[i].threadshouldexit = true;
                (void)SYSTEMUTIL_THR_MutexUnlock(&gnotpar_array[i].mutex);
                (void)SYSTEMUTIL_THR_Join(&gnotpar_array[i].vgc_thread, NULL);
            }
            else
            {
                (void)SYSTEMUTIL_THR_MutexUnlock(&gnotpar_array[i].mutex);
            }
            break;
        }
    }

    if ( (application & (uint32_t) VGC_RP_DESTROY_OBJECT_FAILS) == (uint32_t) VGC_RP_DESTROY_OBJECT_FAILS )
    {
        if ( (application & (uint32_t) VGC_RP_APPLICATION_ID_FAILS) ==  (uint32_t) VGC_RP_APPLICATION_ID_FAILS )
        {
            /* VGC_RP_BackChannel_DestroyObject fails for the fist time, in HTTP_API_RP_BilateralAuthenticationDo */
            application = (uint32_t) VGC_RP_DESTROY_OBJECT_FAILS;
        }
        else
        {
            /* VGC_RP_BackChannel_DestroyObject fails for the second time, in HTTP_API_RP_BilateralAuthenticationCleanup */
            application = (uint32_t)0;
        }
        return VGC_RP_STATUS_FAIL;
    }
    else
    {
        if(i < (int)MAX_OBJECT_HANDLE)
        {
            (void)SYSTEMUTIL_THR_MutexDestroy(&gnotpar_array[i].mutex);
            (void)SYSTEMUTIL_CTX_ContextDestroy(gnotpar_array[i].http_Ctx);
        }
        return VGC_RP_STATUS_OK;
    }
}

VGC_RP_STATUS VGC_RP_BackChannel_SetClientNotify (VGC_RP_HANDLE obj_handle, VGC_RP_ClientNotify *pNotify)
{
    int i = 0;

    for(i=0;i < (int)MAX_OBJECT_HANDLE; i++)
    {
        if(obj_handle == gnotpar_array[i].handle)
        {
            (void)SYSTEMUTIL_THR_MutexLock(&gnotpar_array[i].mutex);   
            gnotpar_array[i].threadshouldexit = false;
            (void)SYSTEMUTIL_THR_MutexUnlock(&gnotpar_array[i].mutex);
            break;
        }
    }

    if ((application & (uint32_t) VGC_RP_SET_CLIENT_NOTIFY_FAILS) == (uint32_t) VGC_RP_SET_CLIENT_NOTIFY_FAILS)
    {
        application = (uint32_t)0;
        return VGC_RP_STATUS_FAIL;
    }
    else
    {
        SYSTEM_STATUS status;
        thr_args *p_thr_args = NULL;

        if(i < (int)MAX_OBJECT_HANDLE)
        {
            if (pNotify != NULL)
            {
                p_thr_args = (thr_args *)HTTPSERVER_TEST_UTIL_malloc(sizeof(thr_args));

                (void)memset(p_thr_args,0,sizeof(thr_args));

                p_thr_args->handle = obj_handle;
                p_thr_args->cb = pNotify;

                status = SYSTEMUTIL_THR_Create(&gnotpar_array[i].vgc_thread,
                                               "vgc_stub_thread",
                                               vgc_stub_thread,
                                               (void *)p_thr_args,
                                               gnotpar_array[i].http_Ctx);
                if(!SYSTEM_STATUS_IS_OK(status))
                {
                    return VGC_RP_STATUS_FAIL;
                }
            }
        }

        return VGC_RP_STATUS_OK;
    }
}

void *vgc_stub_thread(void *args)
{
    thr_args *p_thr_args = (thr_args *)args;

    int i = 0;

    for(i=0;i < (int)MAX_OBJECT_HANDLE; i++)
    {
        if(p_thr_args->handle == gnotpar_array[i].handle)
        {
            (void)SYSTEMUTIL_THR_MutexLock(&gnotpar_array[i].mutex);
            gnotpar_array[i].threadshouldexit = false;
            (void)SYSTEMUTIL_THR_MutexUnlock(&gnotpar_array[i].mutex);
            break;
        }
    }

    if(i < (int)MAX_OBJECT_HANDLE)
    {
        while(!gnotpar_array[i].threadshouldexit)
        {
            if ((application & (uint32_t) VGC_RP_NOTIFY_FAILS) == (uint32_t) VGC_RP_NOTIFY_FAILS)
            {
                application = (uint32_t)0;
                (void)(p_thr_args->cb(p_thr_args->handle));
            }
            else if(true == gnotpar_array[i].shouldnotifnow)
            {
                (void)(p_thr_args->cb(p_thr_args->handle));
            }
            else
            {
                /* misra */
            }
            (void)sleep(1U);
        }
    }
    (void)HTTPSERVER_TEST_UTIL_free(p_thr_args);
    SYSTEMUTIL_THR_Exit(NULL);
    return NULL;
}

VGC_RP_STATUS VGC_RP_BackChannel_SetApplicationId (VGC_RP_HANDLE obj_handle,
                                                   VGC_RP_APP_ID *application_id)
{
    (void)application_id;

    if ((application_id != NULL) && (application_id->application != 0xFFFFFFFF))
    {
        application = application_id->application;
    }

    if ((application & (uint32_t) VGC_RP_APPLICATION_ID_FAILS) ==  (uint32_t) VGC_RP_APPLICATION_ID_FAILS)
    {
        if ( (application & (uint32_t) VGC_RP_DESTROY_OBJECT_FAILS) != (uint32_t) VGC_RP_DESTROY_OBJECT_FAILS )
        {
            /* Nominal case */
            application = (uint32_t)0;
        }
        else
        {
            /* To make VGC_RP_BackChannel_DestroyObject fail twice, once in HTTP_API_RP_BilateralAuthenticationDo
      and once in HTTP_API_RP_BilateralAuthenticationCleanup */
        }
        return VGC_RP_STATUS_FAIL;
    }
    else
    {return VGC_RP_STATUS_OK;}
}



VGC_RP_STATUS VGC_RP_BackChannel_IsAuthenticationTypeSupported (VGC_RP_HANDLE obj_handle, VGC_RP_AUTHENTICATION_TYPE authentication, uint8_t *is_supported)
{
    *is_supported = VGC_YES;
    return VGC_RP_STATUS_OK;
}



VGC_RP_STATUS VGC_RP_BackChannel_SetAuthenticationType (VGC_RP_HANDLE obj_handle, VGC_RP_AUTHENTICATION_TYPE authentication)
{
    return VGC_RP_STATUS_OK;
}

VGC_RP_STATUS VGC_RP_BackChannel_IsAuthenticationSchemeSupported (VGC_RP_HANDLE obj_handle, VGC_RP_AUTHENTICATION_SCHEME scheme, uint8_t *is_supported)
{
    if ((application & (uint32_t) VGC_RP_IS_AUTHENTICATION_SCHEME_SUPPORTED_FAILS) == (uint32_t) VGC_RP_IS_AUTHENTICATION_SCHEME_SUPPORTED_FAILS)
    {
        application = (uint32_t)0;
        return VGC_RP_STATUS_FAIL;
    }
    else
    {
        *is_supported = VGC_YES;
        return VGC_RP_STATUS_OK;
    }
}

VGC_RP_STATUS VGC_RP_BackChannel_SetAuthenticationScheme (VGC_RP_HANDLE obj_handle, VGC_RP_AUTHENTICATION_SCHEME scheme)
{
    if ((application & (uint32_t) VGC_RP_SET_AUTHENTICATION_SCHEME_FAILS) == (uint32_t) VGC_RP_SET_AUTHENTICATION_SCHEME_FAILS)
    {
        application = (uint32_t)0;
        return VGC_RP_STATUS_FAIL;
    }
    else
    {return VGC_RP_STATUS_OK;}
}

VGC_RP_STATUS VGC_RP_BackChannel_IsSignatureTypeSupported (VGC_RP_HANDLE obj_handle, VGC_RP_SIGNATURE_TYPE signature, uint8_t *is_supported)
{
    *is_supported = VGC_YES;
    return VGC_RP_STATUS_OK;
}


VGC_RP_STATUS VGC_RP_BackChannel_SetSignatureType (VGC_RP_HANDLE obj_handle,
                                                   VGC_RP_SIGNATURE_TYPE signature)
{
    return VGC_RP_STATUS_OK;
}


VGC_RP_STATUS VGC_RP_BackChannel_IsEncryptionTypeSupported (VGC_RP_HANDLE obj_handle,
                                                            VGC_RP_ENCRYPTION_TYPE encryption,
                                                            uint8_t *is_supported)
{
    *is_supported = VGC_YES;
    return VGC_RP_STATUS_OK;
}


VGC_RP_STATUS VGC_RP_BackChannel_SetEncryptionType (VGC_RP_HANDLE obj_handle,
                                                    VGC_RP_ENCRYPTION_TYPE encryption)
{
    return VGC_RP_STATUS_OK;
}

VGC_RP_STATUS VGC_RP_BackChannel_EstablishCommunicationSession (VGC_RP_HANDLE obj_handle,
                                                                uint8_t *desc_list,
                                                                uint32_t desc_list_size)
{
    int i = 0;

    (void)desc_list;

    for(i=0;i < (int)MAX_OBJECT_HANDLE; i++)
    {
        if(obj_handle == gnotpar_array[i].handle)
        {
            gnotpar_array[i].shouldnotifnow = true;
            break;
        }
    }

    if ((application & (uint32_t) VGC_RP_ESTABLISH_COMMUNICATION_SESSION_FAILS) == (uint32_t) VGC_RP_ESTABLISH_COMMUNICATION_SESSION_FAILS)
    {
        application = (uint32_t)0;
        return VGC_RP_STATUS_FAIL;
    }
    else
    {
        if (desc_list_size > 0U)
        {
            if(desc_list[0] == VGC_RP_SESSION_TYPE_DESC_TAG)
            {
                return VGC_RP_STATUS_OK;
            }

            if(desc_list[0] == VGC_RP_SESSION_URL_DESC_TAG)
            {
                return VGC_RP_STATUS_OK;
            }
        }
        return VGC_RP_STATUS_FAIL;
    }
}

#if 0
VGC_RP_STATUS VGC_RP_BackChannel_GetCommunicationSessionStatus (VGC_RP_HANDLE obj_handle,
                                                                uint32_t *status)
{
    if ((application & (uint32_t) VGC_RP_GET_COMMUNICATION_SESSION_STATUS_FAILS) == (uint32_t) VGC_RP_GET_COMMUNICATION_SESSION_STATUS_FAILS)
    {
        application = (uint32_t)0;
        return VGC_RP_STATUS_FAIL;
    }
    else
    {
        *status = VGC_RP_SESSION_STATUS_OK;
        return VGC_RP_STATUS_OK;
    }
}
#endif

VGC_RP_STATUS VGC_RP_BackChannel_GetPropertyValue (VGC_RP_HANDLE obj_handle, uint32_t property_id, uint32_t *property_value)
{
    if(VGC_RP_COM_SESSION_STATUS_PROPERTY == property_id)
    {
        if ((application & (uint32_t) VGC_RP_GET_COMMUNICATION_SESSION_STATUS_FAILS) == (uint32_t) VGC_RP_GET_COMMUNICATION_SESSION_STATUS_FAILS)
        {
            application = (uint32_t)0;
            return VGC_RP_STATUS_FAIL;
        }
        else
        {
            *property_value = VGC_RP_SESSION_STATUS_OK;
            return VGC_RP_STATUS_OK;
        }
    }
    else
    {
        return VGC_RP_STATUS_OK;
    }
}


VGC_RP_STATUS VGC_RP_BackChannel_GetCommunicationSessionURL (VGC_RP_HANDLE obj_handle, uint8_t *url_buffer, uint32_t *url_buffer_size)
{
    uint32_t size = 0U;

    if ((application & (uint32_t) VGC_RP_GET_COMMUNICATION_SESSION_URL_FAILS) == (uint32_t) VGC_RP_GET_COMMUNICATION_SESSION_URL_FAILS)
    {
        application = (uint32_t)0;
        return VGC_RP_STATUS_FAIL;
    }
    else
    {
        size = (uint32_t)strlen(AUTH_URL) + 1U;
        if (size <= *url_buffer_size)
        {
            memset(url_buffer, 0, (size_t)size);
            memcpy(url_buffer, AUTH_URL, (size_t)size);
            *url_buffer_size = size;
            return VGC_RP_STATUS_OK;
        }
        else
        {
            *url_buffer_size = size;
            return VGC_RP_STATUS_INSUFFICIENT_BUFFER_SIZE;
        }
    }
}

VGC_RP_STATUS VGC_RP_BackChannel_NetworkResponseToChallenge (VGC_RP_HANDLE obj_handle,
                                                             uint8_t *challenge,
                                                             uint32_t challenge_size,
                                                             uint8_t *response,
                                                             uint32_t *response_size,
                                                             uint8_t *peer_name)
{
    (void)challenge;

    /* This is for PDL authentication using NDS digest */
    memcpy(peer_name, "STB_name", strlen("STB_name"));
    memcpy(response , "Correct response", strlen("Correct response")); /* Response is limited to 16 characters */
    *response_size = (uint32_t) (strlen("Correct response"));
    return VGC_RP_STATUS_OK;
}


VGC_RP_STATUS VGC_RP_BackChannel_EnterBilateralAuthentication(VGC_RP_HANDLE obj_handle)
{
    if (application == (uint32_t) VGC_RP_ENTER_BILATERAL_AUTHENTICATION_FAILS)
    {
        application = (uint32_t)0;
        return VGC_RP_STATUS_FAIL;
    }
    else
    {return VGC_RP_STATUS_OK;}
}


VGC_RP_STATUS VGC_RP_BackChannel_ExitBilateralAuthentication (VGC_RP_HANDLE obj_handle)
{
    if (application == (uint32_t) VGC_RP_EXIT_BILATERAL_AUTHENTICATION_FAILS)
    {
        application = (uint32_t)0;
        return VGC_RP_STATUS_FAIL;
    }
    else
    {return VGC_RP_STATUS_OK;}
}


VGC_RP_STATUS VGC_RP_BackChannel_BiRequestChallenge (VGC_RP_HANDLE obj_handle, uint8_t *challenge1)
{
    char *string;

    if (application == (uint32_t) VGC_RP_BIREQUEST_CHALLENGE_FAILS)
    {
        application = (uint32_t)0;
        return VGC_RP_STATUS_FAIL;
    }
    else
    {
        string = "Answer the challenge";
        memcpy(challenge1, string, strlen(string));
        return VGC_RP_STATUS_OK;
    }
}


VGC_RP_STATUS VGC_RP_BackChannel_BiProcessResponseToChallenge(VGC_RP_HANDLE obj_handle,
                                                              uint8_t *response1,
                                                              uint8_t *challenge2,
                                                              uint8_t *response2)
{
    char *string = NULL;

    (void)response1;
    (void)challenge2;

    if (application == (uint32_t) VGC_RP_BIPROCESS_RESPONSE_TO_CHALLENGE_FAILS)
    {
        application = (uint32_t)0;
        return VGC_RP_STATUS_FAIL;
    }
    else
    {
        string = "Challenge answered";
        memcpy(response2, string, strlen(string));
        return VGC_RP_STATUS_OK;
    }
}

VGC_RP_STATUS VGC_RP_BackChannel_SignPackets (VGC_RP_HANDLE   obj_handle,
                                              uint32_t        num_packets,
                                              uint8_t         **packets,
                                              uint32_t        *packet_lengths,
                                              uint8_t         *security_field,
                                              uint32_t        *security_field_size)
{
    uint32_t size = 0U;

    (void)packets;
    (void)packet_lengths;

    if ((application & (uint32_t) VGC_RP_SIGN_PACKETS_FAILS) == (uint32_t) VGC_RP_SIGN_PACKETS_FAILS)
    {
        application = (uint32_t)0;
        return VGC_RP_STATUS_FAIL;
    }
    else
    {
        size = (uint32_t)strlen(SIGN_SECURITY_FIELD);
        size++; /*TOKEN*/
        size += (uint8_t)strlen((char *)packets[0]);/* URL */
        size++;/*'\0'*/;
        if (size <= *security_field_size)
        {
            memset(security_field, 0, (size_t)size);
            memcpy(security_field, SIGN_SECURITY_FIELD, strlen(SIGN_SECURITY_FIELD));
            *(security_field + strlen(SIGN_SECURITY_FIELD)) = (uint8_t)TOKEN;
            memcpy(security_field + strlen(SIGN_SECURITY_FIELD) + 1U/*TOKEN*/, packets[0], strlen((char *)packets[0]));

            *security_field_size = size;
            return VGC_RP_STATUS_OK;

        }
        else
        {
            *security_field_size = size;
            return VGC_RP_STATUS_INSUFFICIENT_BUFFER_SIZE;
        }
    }
}

VGC_RP_STATUS VGC_RP_BackChannel_SignPacket (VGC_RP_HANDLE obj_handle,
                                             uint32_t num_packets,
                                             uint8_t **packets,
                                             uint32_t *packet_lengths,
                                             uint8_t *security_field)
{
    (void)packets;
    (void)packet_lengths;

    strcpy((char *)security_field, "security field, signature");
    return VGC_RP_STATUS_OK;
}

VGC_RP_STATUS VGC_RP_BackChannel_CheckPacketsSignature (VGC_RP_HANDLE   obj_handle,
                                                        uint32_t         num_packets,
                                                        uint8_t          **packets,
                                                        uint32_t         *packet_lengths,
                                                        uint8_t          *security_field,
                                                        uint32_t         security_field_size)
{
    (void)packets;
    (void)packet_lengths;
    (void)security_field;

    if ((application & (uint32_t) VGC_RP_CHECK_PACKET_SIGNATURE_FAILS) == (uint32_t) VGC_RP_CHECK_PACKET_SIGNATURE_FAILS)
    {
        application = (uint32_t)0;
        return VGC_RP_STATUS_FAIL;
    }
    else
    {
        return VGC_RP_STATUS_OK;
    }
}

VGC_RP_STATUS VGC_RP_BackChannel_CheckPacketSignature (VGC_RP_HANDLE obj_handle,
                                                       uint32_t num_packets,
                                                       uint8_t **packets,
                                                       uint32_t *packet_lengths,
                                                       uint8_t *security_field)
{
    (void)packets;
    (void)packet_lengths;
    (void)security_field;

    if (application == (uint32_t) VGC_RP_CHECK_PACKET_SIGNATURE_FAILS)
    {
        application = (uint32_t)0;
        return VGC_RP_STATUS_FAIL;
    }
    else
    {
        return VGC_RP_STATUS_OK;
    }
}

VGC_RP_STATUS VGC_RP_BackChannel_EncryptPackets(VGC_RP_HANDLE   obj_handle,
                                                uint32_t        num_packets,
                                                uint8_t         **packets,
                                                uint32_t        *packet_lengths,
                                                uint8_t         *security_field,
                                                uint32_t        *security_field_size)
{
    uint32_t size = 0U;

    (void)packets;
    (void)packet_lengths;

    if ((application & (uint32_t) VGC_RP_ENCRYPT_PACKETS_FAILS) == (uint32_t) VGC_RP_ENCRYPT_PACKETS_FAILS)
    {
        application = (uint32_t)0;
        return VGC_RP_STATUS_FAIL;
    }
    else
    {
        if (num_packets == 1U)
        {
            size = (uint32_t)strlen(SIGN_SECURITY_FIELD);
            size++;/*TOKEN*/
            size += (uint32_t)strlen((char *)packets[0]);/* URL */
            size++;/*'\0'*/;
            if (size <= *security_field_size)
            {
                memset(security_field, 0, (size_t)size);
                memcpy(security_field, SIGN_SECURITY_FIELD, strlen(SIGN_SECURITY_FIELD));
                *(security_field + strlen(SIGN_SECURITY_FIELD)) = (uint8_t)TOKEN;
                memcpy(security_field + strlen(SIGN_SECURITY_FIELD) + 1U/*TOKEN*/, packets[0], strlen((char *)packets[0]));

                *security_field_size = size;
                return VGC_RP_STATUS_OK;
            }
            else
            {
                *security_field_size = size;
                return VGC_RP_STATUS_INSUFFICIENT_BUFFER_SIZE;
            }
        }
        else /*if (num_packets == 2U)*/
        {
            size = (uint32_t)strlen(ENCRYPT_SECURITY_FIELD); /*TOKEN*/
            size++;
            size += (uint32_t)strlen((char *)packets[0]);/* URL */
            size++;/*'\0'*/;
            if (size <= *security_field_size)
            {
                memset(security_field, 0, (size_t)size);
                memcpy(security_field, ENCRYPT_SECURITY_FIELD, strlen(ENCRYPT_SECURITY_FIELD));
                *(security_field + strlen(ENCRYPT_SECURITY_FIELD)) = (uint8_t)TOKEN;
                memcpy(security_field + strlen(ENCRYPT_SECURITY_FIELD) + 1U/*TOKEN*/, packets[0], strlen((char *)packets[0]));

                *security_field_size = size;
                return VGC_RP_STATUS_OK;
            }
            else
            {
                *security_field_size = size;
                return VGC_RP_STATUS_INSUFFICIENT_BUFFER_SIZE;
            }
        }
    }
}

VGC_RP_STATUS VGC_RP_BackChannel_EncryptPacket (VGC_RP_HANDLE obj_handle,
                                                uint32_t num_packets,
                                                uint8_t **packets,
                                                uint32_t *packet_lengths,
                                                uint8_t *security_field)
{
    (void)packets;
    (void)packet_lengths;

    strcpy((char *)security_field, "security field, encryption");
    return VGC_RP_STATUS_OK;
}

VGC_RP_STATUS VGC_RP_BackChannel_DecryptPackets(VGC_RP_HANDLE   obj_handle,
                                                uint32_t        num_packets,
                                                uint8_t         **packets,
                                                uint32_t        *packet_lengths,
                                                uint8_t         *security_field,
                                                uint32_t        security_field_size)
{
    (void)packets;
    (void)packet_lengths;
    (void)security_field;

    if ((application & (uint32_t) VGC_RP_DECRYPT_PACKET_FAILS) == (uint32_t) VGC_RP_DECRYPT_PACKET_FAILS)
    {
        application = (uint32_t)0;
        return VGC_RP_STATUS_FAIL;
    }
    else
    {
        if (memcmp(CHECK_DECRYPT_SECURITY_FIELD, (void *)security_field, (size_t)security_field_size))
        {
            return VGC_RP_STATUS_FAIL;
        }
        return VGC_RP_STATUS_OK;
    }
}

VGC_RP_STATUS VGC_RP_BackChannel_DecryptPacket (VGC_RP_HANDLE obj_handle,
                                                uint32_t num_packets,
                                                uint8_t **packets,
                                                uint32_t *packet_lengths,
                                                uint8_t *security_field)
{
    (void)packets;
    (void)packet_lengths;
    (void)security_field;

    if (application == (uint32_t) VGC_RP_DECRYPT_PACKET_FAILS)
    {
        application = (uint32_t)0;
        return VGC_RP_STATUS_FAIL;
    }
    else
    {
        return VGC_RP_STATUS_OK;
    }
}

VGC_RP_STATUS VGC_RP_BackChannel_GetItemsFromSecurityField( VGC_RP_HANDLE   obj_handle,
                                                            uint8_t         *security_field,
                                                            uint32_t        security_field_size,
                                                            uint32_t        *num_items,
                                                            uint8_t         **items,
                                                            uint32_t        *item_lengths)
{
    VGC_RP_STATUS l_status = VGC_RP_STATUS_OK;
    uint8_t **p_sec_fields = NULL;
    uint32_t l_element_nb = 0U;
    uint32_t i = 0U;
    size_t size = 0U;
    char *p_url = NULL;

    (void)items;
    (void)security_field;

    if ((application & (uint32_t) VGC_RP_GET_ITEMS_FROM_SECURITY_FIELD_FAILS) == (uint32_t) VGC_RP_GET_ITEMS_FROM_SECURITY_FIELD_FAILS)
    {
        application = (uint32_t)0;
        return VGC_RP_STATUS_FAIL;
    }
    else
    {
        if (memcmp(security_field, SIGN_SECURITY_FIELD, strlen(SIGN_SECURITY_FIELD)) == 0)
        {
            l_element_nb = sizeof(g_sign_sec_fields) / sizeof(uint8_t *);
            p_sec_fields = g_sign_sec_fields;
        }
        else if (memcmp(security_field, ENCRYPT_SECURITY_FIELD, strlen(ENCRYPT_SECURITY_FIELD)) == 0)
        {
            l_element_nb = sizeof(g_encrypt_sec_fields) / sizeof(uint8_t *);
            p_sec_fields = g_encrypt_sec_fields;
        }
        else
        {
            return VGC_RP_STATUS_FAIL;
        }

        if (*num_items < (l_element_nb + 1U))
        {
            *num_items = l_element_nb;
            return VGC_RP_STATUS_INSUFFICIENT_BUFFER_SIZE;
        }
        else
        {
            /* I can't check for the momment VGC_RP_MAX_NUM_ITEMS. Waiting for new VGV header... */
            for (i = 0U; i < l_element_nb; i++)
            {
                size = strlen((char *)p_sec_fields[i]) +1U;
                if (size <= item_lengths[i])
                {
                    memset(items[i], 0, size);
                    memcpy(items[i], p_sec_fields[i], size);
                    item_lengths[i] = size;
                }
                else
                {
                    item_lengths[i] = size;
                    l_status = VGC_RP_STATUS_INSUFFICIENT_BUFFER_SIZE;
                }
            }
            p_url = strchr((char *)security_field, TOKEN);
            if (NULL == p_url)
            {return VGC_RP_STATUS_FAIL;}

            ++p_url;
            size = strlen(URL_HDR) + strlen(p_url) +1U;
            if (size <= item_lengths[l_element_nb])
            {
                memset(items[l_element_nb], 0, size);
                memcpy(items[l_element_nb], URL_HDR, strlen(URL_HDR));
                memcpy(items[l_element_nb] + strlen(URL_HDR), p_url, strlen(p_url));
                item_lengths[i] = size;
            }
            else
            {
                item_lengths[l_element_nb] = size;
                l_status = VGC_RP_STATUS_INSUFFICIENT_BUFFER_SIZE;
            }
            *num_items = l_element_nb +1U;
        }
    }

    return l_status;
}

VGC_RP_STATUS VGC_RP_BackChannel_GetSecurityFieldFromItems (VGC_RP_HANDLE   obj_handle,
                                                            uint32_t        num_items,
                                                            uint8_t         **items,
                                                            uint32_t        *item_lengths,
                                                            uint8_t         *security_field,
                                                            uint32_t        *security_field_size)
{
    size_t size = 0U;

    (void)items;
    (void)item_lengths;

    if ((application & (uint32_t) VGC_RP_GET_SECURITY_FIELD_FROM_ITEMS_FAILS) == (uint32_t) VGC_RP_GET_SECURITY_FIELD_FROM_ITEMS_FAILS)
    {
        application = (uint32_t)0;
        return VGC_RP_STATUS_FAIL;
    }
    else
    {
        size = strlen(CHECK_DECRYPT_SECURITY_FIELD)+1U;
        if (size <= *security_field_size )
        {
            memset(security_field, 0, size);
            memcpy(security_field, CHECK_DECRYPT_SECURITY_FIELD, size);
            *security_field_size = size;
            return VGC_RP_STATUS_OK;
        }
        else
        {
            *security_field_size = size;
            return VGC_RP_STATUS_INSUFFICIENT_BUFFER_SIZE;
        }
    }
}

#if defined(PDL_NDS_SECURE_AUTH)
VGC_RP_STATUS VGC_RP_BackChannel_SetDigestInfo (VGC_RP_HANDLE obj_handle,  uint32_t type,  uint8_t *data, uint32_t data_size)
{
   (void)data;
   return VGC_RP_STATUS_OK;
}
#endif
